#include "RGLUnifiedLidarSubsystem.h"
#include "RGLGraphSubmissionAudit.h"

#include "Async/Async.h"
#include "HAL/PlatformTime.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "RGLCoordinateConverter.h"
#include "RGLidarSensorComponent.h"
#include "RGLUnrealModule.h"
#include "RGLSensorManagerSubsystem.h"
#include "RGLSceneSubsystem.h"
#include "Misc/ScopeLock.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRGLUnifiedLidar, Log, All);

namespace
{
rgl_vec3f TransformPoint(const rgl_mat3x4f &Transform, const rgl_vec3f &Point)
{
    rgl_vec3f Result{};
    for (int32 Row = 0; Row < 3; ++Row)
    {
        Result.value[Row] = Transform.value[Row][3];
        for (int32 Column = 0; Column < 3; ++Column)
        {
            Result.value[Row] += Transform.value[Row][Column] * Point.value[Column];
        }
    }
    return Result;
}
}

void URGLUnifiedLidarSubsystem::Initialize(FSubsystemCollectionBase &Collection)
{
    Collection.InitializeDependency<URGLSceneSubsystem>();
    Collection.InitializeDependency<URGLSensorManagerSubsystem>();
    Super::Initialize(Collection);
    ReloadSettings();
    UE_LOG(LogRGLUnifiedLidar, Display, TEXT("Unified asynchronous sensor topics, scan rate override %.2f Hz"),
           ScanRateOverrideHz);
}

bool URGLUnifiedLidarSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::Editor ||
           WorldType == EWorldType::EditorPreview;
}

void URGLUnifiedLidarSubsystem::Deinitialize()
{
    ConsumePendingScan(true);
    if (PublicationPool)
    {
        PublicationPool->Destroy();
        PublicationPool.Reset();
    }
    Registry.Reset();
    DestroyGraph();
    Super::Deinitialize();
}

void URGLUnifiedLidarSubsystem::Tick(const float DeltaTime)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Tick);
    if (!ConsumePendingScan(false))
    {
        UE_LOG(LogRGLUnifiedLidar, Error, TEXT("Asynchronous Unified RGL scan failed"));
    }
    if (!bAutomaticCaptureScheduling && !bForceCapture)
    {
        return;
    }
    Registry.RemoveAll([](const FRGLUnifiedSensorRegistration &Entry) {
        return !IsValid(Entry.Sensor) || !Entry.Sensor->IsSensorRunning();
    });
    if (Registry.IsEmpty())
    {
        return;
    }
    TimeUntilNextScan -= DeltaTime;
    if (TimeUntilNextScan <= 0.0f)
    {
        const auto ScheduleNextCapture = [this]() {
            float HighestRate = ScanRateOverrideHz;
            for (const FRGLUnifiedSensorRegistration &Entry : Registry)
            {
                HighestRate = FMath::Max(HighestRate, Entry.Sensor->ScanRateHz);
            }
            TimeUntilNextScan = 1.0f / FMath::Max(HighestRate, 0.1f);
        };
        ScheduledRequests.Reset();
        auto *Manager = GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>();
        for (const auto &Entry : Registry)
        {
            ScheduledRequests.Add(Manager->Request(Entry.Sensor, TEXT("sensor-cpu")));
        }
        const double AdmissionCheck = FPlatformTime::Seconds();
        if (IsUnifiedCaptureBusy())
        {
            // Match independent asynchronous sensors: queue depth is one and a
            // scheduled request is discarded while its RGL graph is still active.
            ++DroppedAsyncScanCount;
            for (const auto &C : ScheduledRequests)
            {
                Manager->Drop(C, AdmissionCheck);
            }
            ScheduleNextCapture();
            return;
        }
        for (const auto &C : ScheduledRequests)
        {
            Manager->Accept(C);
        }
        FUnifiedWork Work = PrepareUnifiedWork();
        Work.AdmissionCheckSeconds = AdmissionCheck;
        TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Asynchronous_Dispatch);
        if (!EnsurePublicationWorker())
        {
            FRGLCaptureTiming Failed;
            Failed.AdmissionCheckSeconds = AdmissionCheck;
            Failed.BusyReleasedSeconds = Failed.ReadySeconds = FPlatformTime::Seconds();
            for (const auto &Context : ScheduledRequests)
            {
                Manager->Finish(Context, false, Failed);
            }
            ScheduleNextCapture();
            return;
        }
        FPendingCapture &Pending = PendingScans.AddDefaulted_GetRef();
        Pending.Handoff = MakeShared<FPublicationHandoff, ESPMode::ThreadSafe>();
        Pending.Harvest =
            Async(EAsyncExecution::ThreadPool, [this, Work = MoveTemp(Work), Handoff = Pending.Handoff]() mutable {
                TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Asynchronous_Worker);
                FUnifiedResult Result = ExecuteUnifiedWork(MoveTemp(Work), Handoff.Get());
                if (!Handoff->Publication.IsValid())
                {
                    // A failed harvest has no packet or publication to drain.
                    Result.Timing.BusyReleasedSeconds = FPlatformTime::Seconds();
                    Handoff->ReleasedSeconds.Store(Result.Timing.BusyReleasedSeconds);
                }
                return Result;
            });
        ScheduleNextCapture();
    }
}

TStatId URGLUnifiedLidarSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(URGLUnifiedLidarSubsystem, STATGROUP_Tickables);
}

bool URGLUnifiedLidarSubsystem::RegisterSensor(URGLidarSensorComponent *Sensor)
{
    ConsumePendingScan(true);
    if (!IsValid(Sensor) || Registry.ContainsByPredicate([Sensor](const FRGLUnifiedSensorRegistration &Entry) {
            return Entry.Sensor == Sensor;
        }))
    {
        return IsValid(Sensor);
    }
    FRGLUnifiedSensorRegistration &Entry = Registry.AddDefaulted_GetRef();
    Entry.SensorId = GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>()->RegisterSensor(Sensor);
    if (Entry.SensorId == INDEX_NONE)
    {
        Registry.Pop();
        return false;
    }
    Entry.Sensor = Sensor;
    Entry.TopicName = Sensor->GetResolvedTopicName();
    // Per-sensor Unified clouds are transformed back into their sensor-local
    // coordinates and intentionally use the same fixed frame as individual LiDAR output.
    Entry.FrameId = Sensor->FrameId;
    TimeUntilNextScan = 0.0f;
    UE_LOG(LogRGLUnifiedLidar, Display, TEXT("Unified sensor registered id=%d component=%s"), Entry.SensorId,
           *Sensor->GetPathName());
    return true;
}

void URGLUnifiedLidarSubsystem::UnregisterSensor(URGLidarSensorComponent *Sensor)
{
    ConsumePendingScan(true);
    const FRGLUnifiedSensorRegistration *Existing = Registry.FindByPredicate(
        [Sensor](const FRGLUnifiedSensorRegistration &Entry) { return Entry.Sensor == Sensor; });
    const int32 SensorId = Existing != nullptr ? Existing->SensorId : INDEX_NONE;
    Registry.RemoveAll([Sensor](const FRGLUnifiedSensorRegistration &Entry) { return Entry.Sensor == Sensor; });
    if (FSensorPublisherGraph *PublisherGraph = PublisherGraphs.Find(SensorId))
    {
        FScopeLock NativeLock(&RGLNativeMutex());
        if (AttachedSensorPublishers.Contains(SensorId))
        {
            if (!CheckRGL(rgl_graph_node_remove_child(PublisherGraph->PublisherNode, SensorPublisherCompletion),
                          TEXT("detach unregistered sensor from publication batch")))
            {
                DestroySensorPublisherBatch();
                return;
            }
            AttachedSensorPublishers.RemoveSingle(SensorId);
        }
        DestroyPublisherGraph(*PublisherGraph);
        PublisherGraphs.Remove(SensorId);
    }
}

URGLUnifiedLidarSubsystem::FUnifiedWork URGLUnifiedLidarSubsystem::PrepareUnifiedWork()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Prepare);
    check(IsInGameThread());
    const double Begin = FPlatformTime::Seconds();
    FUnifiedWork Work;
    auto &Config = Work.Config;
    Config.bDiagnostics = bCaptureDiagnostics;
    Config.bDetailedTiming = bDivergenceDetailedTiming;
    Work.SnapshotStartSeconds = Begin;
    Config.Intensity = DefaultIntensity;
    Config.Alpha = ReflectivityAlpha;
    Work.SceneTime = static_cast<uint64>(GetWorld()->GetTimeSeconds() * 1.e9);
    int32 SensorIndex = 0;
    for (auto &Entry : Registry)
    {
        URGLidarSensorComponent *Sensor = Entry.Sensor;
        auto &SW = Work.Sensors.AddDefaulted_GetRef();
        SW.SensorId = Entry.SensorId;
        SW.Context = ScheduledRequests[SensorIndex];
        ++SensorIndex;
        SW.TopicName = Entry.TopicName;
        SW.FrameId = Entry.FrameId;
        SW.FirstRayIndex = Work.TotalRayCount;
        SW.bWorldOutput = Sensor->bPublishWorldCoordinates;
        SW.SensorInverse = FRGLCoordinateConverter::Transform(Sensor->GetComponentTransform().Inverse());
        SW.SensorBody = FRGLCoordinateConverter::Transform(Sensor->GetComponentTransform());
        SW.HitpointNoise.bEnabled = bEnableNoise && Sensor->bEnableNoise && Sensor->bEnableAngularHitpointNoise;
        SW.HitpointNoise.AngularMeanDegrees = Sensor->HitpointAngularMeanDegrees;
        SW.HitpointNoise.HorizontalAngularStdDevDegrees = Sensor->HorizontalHitpointStdDevDegrees;
        SW.HitpointNoise.VerticalAngularStdDevDegrees = Sensor->VerticalHitpointStdDevDegrees;
        SW.DistanceNoise.bEnabled = bEnableNoise && Sensor->bEnableNoise;
        SW.DistanceNoise.DistanceMeanMeters = Sensor->DistanceNoiseMeanMeters;
        SW.DistanceNoise.DistanceStdDevBaseMeters = Sensor->DistanceNoiseStdDevBaseMeters;
        SW.DistanceNoise.DistanceStdDevRisePerMeter = Sensor->DistanceNoiseStdDevRisePerMeter;
        const auto &Pattern = Sensor->GetCapturePattern();
        TArray<rgl_mat3x4f> Rays;
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(RGL_AngularRay_Prepare);
            auto Noise = Sensor->GetAngularRaySettings();
            if (!bEnableNoise)
            {
                Noise.bEnabled = false;
            }
            const double AngularStart = FPlatformTime::Seconds();
            Work.bValid &= FRGLRuntimeRays::Build(Pattern, Sensor->GetComponentTransform(), Noise, SW.Context, Rays,
                                                  bCaptureDiagnostics ? &SW.Injected : nullptr);
            Work.AngularPrepareMs += (FPlatformTime::Seconds() - AngularStart) * 1000;
        }
        {
            SW.NoiseCache = FRGLNoisePreprocessor::MakeCaptureCache(SW.Context.ExperimentSeed,
                                                                    SW.Context.StableSensorId, SW.Context.Sequence);
            for (const auto &Local : Pattern)
            {
                SW.RayOrigins.Add(Local.GetTranslation());
            }
        }
        TArray<float> H;
        Sensor->BuildHorizontalAnglesDegrees(H);
        const rgl_vec2f SensorRange{{Sensor->MinimumRangeMeters, Sensor->MaximumRangeMeters}};
        SW.RayCount = Rays.Num();
        Entry.FirstRayIndex = SW.FirstRayIndex;
        Entry.RayCount = SW.RayCount;
        Work.TotalRayCount += SW.RayCount;
        {
            for (int32 R = 0; R < Rays.Num(); ++R)
            {
                Work.RayOwners.Add(Work.Sensors.Num() - 1);
                auto &B = Work.DivergenceRays.AddDefaulted_GetRef();
                B.Capture.SensorId = SW.Context.SensorId;
                B.Capture.StableSensorId = SW.Context.StableSensorId;
                B.Capture.WorldId = SW.Context.WorldId;
                B.Capture.Sequence = SW.Context.Sequence;
                B.Capture.ExperimentSeed = SW.Context.ExperimentSeed;
                B.Capture.RequestedSeconds = SW.Context.RequestedSeconds;
                B.LocalRayIndex = R;
                B.SensorIndex = Work.Sensors.Num() - 1;
                B.Pose = Rays[R];
                B.RingId = R / H.Num();
                B.Range = SensorRange;
                auto &D = B.Settings;
                D.bEnabled = Sensor->bEnableDivergence;
                D.HorizontalDegrees = Sensor->HorizontalBeamDivergenceDegrees;
                D.VerticalDegrees = Sensor->VerticalBeamDivergenceDegrees;
                D.MaxSupplementalSamples = Sensor->DivergenceMaxSupplementalSamples;
                D.ReturnMode = Sensor->ReturnMode;
            }
        }
    }
    Work.SceneSnapshot = GetWorld()->GetSubsystem<URGLSceneSubsystem>()->CaptureDivergenceSnapshot();
    Work.SnapshotEndSeconds = FPlatformTime::Seconds();
    Work.PrepareMs = (Work.SnapshotEndSeconds - Begin) * 1000;
    return Work;
}

URGLUnifiedLidarSubsystem::FUnifiedResult URGLUnifiedLidarSubsystem::ExecuteUnifiedWork(FUnifiedWork Work,
                                                                                        FPublicationHandoff *Handoff)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Scan_Total);
    const double StartSeconds = FPlatformTime::Seconds();
    FUnifiedResult Result;
    Result.Timing.CaptureWorkerId = FPlatformTLS::GetCurrentThreadId();
    Result.Timing.AdmissionCheckSeconds = Work.AdmissionCheckSeconds;
    auto &ResultPositions = CaptureFields.Positions;
    auto &ResultRayIndices = CaptureFields.RayIndices;
    auto &ResultDistances = CaptureFields.Distances;
    auto &ResultIntensities = CaptureFields.Intensities;
    for (const auto &S : Work.Sensors)
    {
        Result.Contexts.Add(S.Context);
    }
    FScopeLock NativeLock(&RGLNativeMutex());
    const double Acquired = FPlatformTime::Seconds();
    Result.Timing.PrepareMs = Work.PrepareMs;
    Result.Timing.AngularPrepareMs = Work.AngularPrepareMs;
    Result.Timing.SnapshotStartSeconds = Work.SnapshotStartSeconds;
    Result.Timing.SnapshotEndSeconds = Work.SnapshotEndSeconds;
    Result.Timing.WorkerStartSeconds = StartSeconds;
    Result.Timing.NativeAcquiredSeconds = Acquired;
    if (!Result.Contexts.IsEmpty())
    {
        Result.Timing.QueueMs =
            FMath::Max(0., (Acquired - Result.Contexts[0].RequestedSeconds) * 1000 - Work.PrepareMs);
    }
    if (!Work.bValid)
    {
        return Result;
    }
    const auto &C = Work.Config;
    Result.Timing.NativeWaitMs = (Acquired - StartSeconds) * 1000;
    double Submitted = FPlatformTime::Seconds();
    int32 ResultCount = 0;
    {
        FRGLBeamQueryOptions Native;
        Native.DefaultIntensity = C.Intensity;
        Native.ReflectivityAlpha = C.Alpha;
        Native.bDetailedTiming = C.bDetailedTiming;
        Native.SubmitSceneStampNs = Work.SceneTime;
        const double SceneClockStart = C.bDetailedTiming ? FPlatformTime::Seconds() : 0;
        if (!CheckRGL(rgl_scene_set_time(nullptr, Work.SceneTime), TEXT("divergence capture time")))
            return Result;
        if (C.bDetailedTiming)
            Result.Timing.DivergenceSceneClockMs = (FPlatformTime::Seconds() - SceneClockStart) * 1000;
        if (!FRGLDivergenceRuntime::Execute(Work.DivergenceRays, Work.SceneSnapshot, Native, Result.Divergence))
        {
            UE_LOG(LogRGLUnifiedLidar, Error, TEXT("Divergence capture failed: %s"), *Result.Divergence.Error);
            return Result;
        }
        const double PackStart = C.bDetailedTiming ? FPlatformTime::Seconds() : 0;
        ResultPositions.Reset();
        ResultDistances.Reset();
        ResultRayIndices.Reset();
        ResultIntensities.Reset();
        for (const auto &Return : Result.Divergence.Returns)
        {
            ResultPositions.Add(Return.OutputWorldMeters);
            ResultDistances.Add(Return.Candidate.DistanceMeters);
            ResultIntensities.Add(Return.Candidate.Intensity);
            ResultRayIndices.Add(Return.Candidate.Key.OriginalGlobalIndex);
        }
        if (C.bDetailedTiming)
            Result.Timing.DivergenceResultPackMs = (FPlatformTime::Seconds() - PackStart) * 1000;
        ResultCount = ResultPositions.Num();
        Result.TotalRayCount = Work.TotalRayCount;
        Result.Timing.ReadbackMs = Result.Divergence.TraceReadbackMs;
        const auto &D = Result.Divergence;
        auto &T = Result.Timing;
        T.QueryBatches = D.QueryCount;
        T.SubmittedRays = D.EmittedRays;
        T.DivergenceBuildMs = D.SampleBuildMs;
        T.DivergenceSelectMs = D.SelectionMs;
        T.QueryInputMs = D.QueryInputMs;
        T.GraphPrepareMs = D.GraphPrepareMs;
        T.QuerySubmitMs = D.SubmitMs;
        T.QueryWaitMs = D.WaitMs;
        T.QueryReadbackMs = D.FieldReadbackMs;
        T.QueryMapMs = D.MappingMs;
        T.QueryDestroyMs = D.GraphDestroyMs;
        T.QueryGpuSpanMs = D.QueryGpuSpanMs;
        T.QueryCpuMs = D.QueryCpuMs;
        const auto &M = D.MeshProfile;
        T.MeshValidateMs = M.ValidateMs;
        T.MeshBoundsMs = M.BoundsMs;
        T.MeshTraverseMs = M.TraverseMs;
        T.MeshSortMs = M.SortMs;
        T.MeshClipMs = M.ClipMs;
        T.MeshEmitMs = M.CentroidEmitMs;
        T.MeshVisitedNodes = M.VisitedNodes;
        T.MeshVisitedTriangles = M.VisitedTriangles;
        T.MeshClippedTriangles = M.ClippedTriangles;
        T.MeshNonemptyClips = M.NonemptyClips;
        T.MeshProposals = M.Proposals;
    }
    TArray<rgl_vec3f> NativeSnapshot, HitpointSnapshot;
    TArray<float> NativeDistances;
    if (C.bDiagnostics)
    {
        NativeSnapshot = ResultPositions;
        HitpointSnapshot = ResultPositions;
        NativeDistances = ResultDistances;
    }
    NativeLock.Unlock();
    const double PostStart = FPlatformTime::Seconds();
    {
        for (int32 J = 0; J < ResultCount; ++J)
        {
            const uint32 GlobalRay = ResultRayIndices[J];
            if (GlobalRay >= (uint32)Work.RayOwners.Num())
            {
                return Result;
            }
            const auto &S = Work.Sensors[Work.RayOwners[GlobalRay]];
            const int32 LocalRay = (int32)GlobalRay - S.FirstRayIndex;
            if (!S.RayOrigins.IsValidIndex(LocalRay))
            {
                return Result;
            }
            const bool Angular = S.HitpointNoise.bEnabled && (S.HitpointNoise.AngularMeanDegrees != 0 ||
                                                              S.HitpointNoise.HorizontalAngularStdDevDegrees != 0 ||
                                                              S.HitpointNoise.VerticalAngularStdDevDegrees != 0);
            const bool Distance = S.DistanceNoise.bEnabled && (S.DistanceNoise.DistanceMeanMeters != 0 ||
                                                               S.DistanceNoise.DistanceStdDevBaseMeters != 0 ||
                                                               S.DistanceNoise.DistanceStdDevRisePerMeter != 0);
            if (!Angular && !Distance)
            {
                continue;
            } // no coordinate round-trip for disabled/zero sensors
            const auto Local = TransformPoint(S.SensorInverse, ResultPositions[J]);
            FRGLPhysicalHit Hit;
            Hit.bIsHit = true;
            Hit.OriginSensorLocal = S.RayOrigins[LocalRay];
            if (!Work.DivergenceRays.IsValidIndex(GlobalRay))
            {
                return Result;
            }
            const auto &Pose = Work.DivergenceRays[GlobalRay].Pose;
            const rgl_vec3f WorldOrigin{{Pose.value[0][3], Pose.value[1][3], Pose.value[2][3]}};
            const auto Origin = TransformPoint(S.SensorInverse, WorldOrigin);
            Hit.OriginSensorLocal = FVector(Origin.value[0] * 100., -Origin.value[1] * 100., Origin.value[2] * 100.);
            Hit.PositionSensorLocal = FVector(Local.value[0] * 100., -Local.value[1] * 100., Local.value[2] * 100.);
            Hit.DistanceMeters = ResultDistances[J];
            Hit.Intensity = ResultIntensities[J];
            Hit.SensorId = S.SensorId;
            Hit.CaptureSequence = S.Context.Sequence;
            Hit.LocalRayIndex = LocalRay;
            const int32 Sample = Result.Divergence.Returns[J].Candidate.Key.SampleIndex;
            const int32 Slot = Result.Divergence.Returns[J].ReturnOccurrence;
            const FRGLHitNoiseKey Key{
                S.Context.ExperimentSeed, S.Context.StableSensorId, S.Context.Sequence, LocalRay, Sample, Slot};
            const auto *Cached = &S.NoiseCache;
            if (Angular && !FRGLNoisePreprocessor::ApplyAngularHitpoint(Hit, S.HitpointNoise, Key, nullptr, Cached))
            {
                return Result;
            }
            if (C.bDiagnostics && Angular)
            {
                const rgl_vec3f HP{{(float)(Hit.PositionSensorLocal.X * .01), (float)(-Hit.PositionSensorLocal.Y * .01),
                                    (float)(Hit.PositionSensorLocal.Z * .01)}};
                HitpointSnapshot[J] = TransformPoint(S.SensorBody, HP);
            }
            if (Distance && !FRGLNoisePreprocessor::ApplyDistance(Hit, S.DistanceNoise, Key, nullptr, Cached))
            {
                return Result;
            }
            const rgl_vec3f Point{{(float)(Hit.PositionSensorLocal.X * .01), (float)(-Hit.PositionSensorLocal.Y * .01),
                                   (float)(Hit.PositionSensorLocal.Z * .01)}};
            ResultPositions[J] = TransformPoint(S.SensorBody, Point);
            ResultDistances[J] = Hit.DistanceMeters;
        }
    }
    Result.Timing.PostprocessMs = (FPlatformTime::Seconds() - PostStart) * 1000;
    if (C.bDiagnostics)
    {
        for (const auto &S : Work.Sensors)
        {
            auto &Cloud = Result.Clouds.FindOrAdd(S.SensorId);
            Cloud.Context = S.Context;
            Cloud.Injected = S.Injected;
            Cloud.RayPoses.Reserve(S.RayCount);
            for (int32 Ray = 0; Ray < S.RayCount; ++Ray)
            {
                Cloud.RayPoses.Add(Work.DivergenceRays[S.FirstRayIndex + Ray].Pose);
            }
        }
    }
    FPublicationWork Packet;
    Packet.Config = MoveTemp(Work.Config);
    Packet.Sensors = MoveTemp(Work.Sensors);
    Packet.RayOwners = MoveTemp(Work.RayOwners);
    Packet.NativeSnapshot = MoveTemp(NativeSnapshot);
    Packet.HitpointSnapshot = MoveTemp(HitpointSnapshot);
    Packet.NativeDistances = MoveTemp(NativeDistances);
    Packet.SceneTime = Work.SceneTime;
    Packet.SubmittedSeconds = Submitted;
    Result.Timing.HarvestEndSeconds = FPlatformTime::Seconds();

    // Only one packet owns the publisher and its scratch buffers. Wait outside the native lock.
    PublicationSlot->Wait();
    FScopeLock Transfer(&PublicationTransfer);
    Swap(CaptureFields, PublicationFields);
    Handoff->Publication =
        AsyncPool(*PublicationPool, [this, Handoff, Packet = MoveTemp(Packet), Result = MoveTemp(Result)]() mutable {
            {
                FScopeLock Committed(&PublicationTransfer);
                Result.Timing.BusyReleasedSeconds = Handoff->ReleasedSeconds.Load();
            }
            FUnifiedResult Published = PublishHarvested(Packet, MoveTemp(Result), PublicationFields);
            PublicationSlot->Trigger();
            return Published;
        });
    Handoff->ReleasedSeconds.Store(FPlatformTime::Seconds());
    return {};
}

URGLUnifiedLidarSubsystem::FUnifiedResult URGLUnifiedLidarSubsystem::PublishHarvested(const FPublicationWork &Work,
                                                                                      FUnifiedResult Result,
                                                                                      const FHarvestedFields &Fields)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Publication_Worker);
    const double PublishStart = FPlatformTime::Seconds();
    Result.Timing.PublicationWorkerId = FPlatformTLS::GetCurrentThreadId();
    Result.Timing.PublicationWorkerStartSeconds = PublishStart;
    Result.Timing.AngularPublishStartSeconds = PublishStart;
    Result.Timing.SceneStampNanoseconds = Work.SceneTime;
    const auto &C = Work.Config;
    const int32 ResultCount = Fields.Positions.Num();
    auto &PointsBySensor = PublishScratch;
    TArray<int32> HitCounts;
    HitCounts.SetNumZeroed(Work.Sensors.Num());

    PointsBySensor.SetNum(Work.Sensors.Num());
    for (auto &Points : PointsBySensor)
    {
        Points.Reset();
    }
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Result_Demultiplex);
        for (int32 ResultIndex = 0; ResultIndex < ResultCount; ++ResultIndex)
        {
            const uint32 GlobalRayIndex = Fields.RayIndices[ResultIndex];
            if (GlobalRayIndex >= static_cast<uint32>(Work.RayOwners.Num()))
            {
                UE_LOG(LogRGLUnifiedLidar, Error, TEXT("Unified result ray index %u has no sensor owner"),
                       GlobalRayIndex);
                return Result;
            }
            const int32 SensorIndex = Work.RayOwners[GlobalRayIndex];
            const FSensorWork &Sensor = Work.Sensors[SensorIndex];
            const uint32 LocalRayIndex = GlobalRayIndex - Sensor.FirstRayIndex;
            const rgl_vec3f &WorldPoint = Fields.Positions[ResultIndex];
            const float Intensity = Fields.Intensities[ResultIndex];
            const float Distance = Fields.Distances[ResultIndex];
            ++HitCounts[SensorIndex];

            const rgl_vec3f Point = Sensor.bWorldOutput ? WorldPoint : TransformPoint(Sensor.SensorInverse, WorldPoint);
            PointsBySensor[SensorIndex].Add({Point, Intensity, Distance, LocalRayIndex});

            if (C.bDiagnostics)
            {
                auto &Cloud = Result.Clouds.FindOrAdd(Sensor.SensorId);
                Cloud.WorldPoints.Add(WorldPoint);
                Cloud.Distances.Add(Distance);
                Cloud.LocalRayIndices.Add(LocalRayIndex);
                Cloud.Intensities.Add(Intensity);
                Cloud.NativeWorldPoints.Add(Work.NativeSnapshot[ResultIndex]);
                Cloud.HitpointWorldPoints.Add(Work.HitpointSnapshot[ResultIndex]);
                Cloud.NativeDistances.Add(Work.NativeDistances[ResultIndex]);
                {
                    const auto &Return = Result.Divergence.Returns[ResultIndex];
                    Cloud.DivergenceSampleIndices.Add(Return.Candidate.Key.SampleIndex);
                    Cloud.ReturnOccurrences.Add(Return.ReturnOccurrence);
                    Cloud.ReturnTypes.Add(Return.ReturnType);
                }
            }
        }
    }
    for (int32 SensorIndex = 0; SensorIndex < Work.Sensors.Num(); ++SensorIndex)
    {
        Result.HitCounts.Add(Work.Sensors[SensorIndex].SensorId, HitCounts[SensorIndex]);
    }

    const double LockStart = FPlatformTime::Seconds();
    FScopeLock PublishLock(&RGLNativeMutex());
    auto &Timing = Result.Timing;
    Timing.PublicationNativeAcquiredSeconds = FPlatformTime::Seconds();
    Timing.PublishLockWaitMs = (Timing.PublicationNativeAcquiredSeconds - LockStart) * 1000;
    Timing.NativeWaitMs += Timing.PublishLockWaitMs;
    const bool bClockSet = CheckRGL(rgl_scene_set_time(nullptr, Work.SceneTime), TEXT("unified publish capture time"));
    double *PublishServiceMs = C.bDetailedTiming ? &Timing.PublishGpuSpanMs : nullptr;
    Result.bSucceeded = bClockSet && PublishSensorBatch(Work.Sensors, PointsBySensor, PublishServiceMs,
                                                        Timing.PublicationSubmissions, Work.SceneTime);
    Timing.AngularPublishEndSeconds = FPlatformTime::Seconds();
    Timing.PublishMs = (Timing.AngularPublishEndSeconds - PublishStart) * 1000;
    if (C.bDetailedTiming)
    {
        Timing.PublishCpuMs = Timing.PublishMs - Timing.PublishGpuSpanMs;
    }
    if (Result.bSucceeded)
    {
        Result.PublishedPointCount = ResultCount;
    }
    Timing.ReadySeconds = FPlatformTime::Seconds();
    Timing.ExecuteMs = (Timing.ReadySeconds - Timing.NativeAcquiredSeconds) * 1000;
    Timing.CompletionMs = (Timing.ReadySeconds - Work.SubmittedSeconds) * 1000;
    Timing.Points = Result.PublishedPointCount;
    Result.ExecutionMilliseconds = (Timing.ReadySeconds - Timing.WorkerStartSeconds) * 1000;
    return Result;
}

void URGLUnifiedLidarSubsystem::ApplyUnifiedResult(FUnifiedResult &&Result)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Apply_Result);
    check(IsInGameThread());
    Result.Timing.ResultCollectedSeconds = FPlatformTime::Seconds();
    for (const auto &Context : Result.Contexts)
    {
        auto Timing = Result.Timing;
        Timing.Points = Result.HitCounts.FindRef(Context.SensorId);
        if (Timing.ReadySeconds == 0)
        {
            Timing.ReadySeconds = FPlatformTime::Seconds();
        }
        GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>()->Finish(Context, Result.bSucceeded, Timing);
    }
    if (bCaptureDiagnostics)
    {
        LastClouds = MoveTemp(Result.Clouds);
    }
    if (bCaptureDiagnostics)
        LastDivergence = MoveTemp(Result.Divergence);
    LastExecutionMilliseconds = Result.ExecutionMilliseconds;
    LastTotalRayCount = Result.TotalRayCount;
    LastPublishedPointCount = Result.PublishedPointCount;
    for (const FRGLUnifiedSensorRegistration &Entry : Registry)
    {
        if (const int32 *HitCount = Result.HitCounts.Find(Entry.SensorId))
        {
            Entry.Sensor->HandleUnifiedScanResult(*HitCount);
        }
    }
}

bool URGLUnifiedLidarSubsystem::EnsurePublicationWorker()
{
    check(IsInGameThread());
    if (PublicationPool)
    {
        return true;
    }
    PublicationPool.Reset(FQueuedThreadPool::Allocate());
    if (!PublicationPool || !PublicationPool->Create(1, 256 * 1024, TPri_Normal, TEXT("RGLPublication")))
    {
        UE_LOG(LogRGLUnifiedLidar, Error, TEXT("Could not start the unified publication worker"));
        PublicationPool.Reset();
        return false;
    }
    PublicationSlot->Trigger();
    return true;
}

int32 URGLUnifiedLidarSubsystem::GetPerSensorPublisherCount() const
{
    FScopeLock Lock(&RGLNativeMutex());
    return PublisherGraphs.Num();
}

bool URGLUnifiedLidarSubsystem::IsUnifiedCaptureBusy() const
{
    check(IsInGameThread());
    return !PendingScans.IsEmpty() && PendingScans.Last().Handoff->ReleasedSeconds.Load() == 0;
}

bool URGLUnifiedLidarSubsystem::ConsumePendingScan(const bool bWait)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Consume_Async_Result);
    bool bSucceeded = true;
    while (!PendingScans.IsEmpty())
    {
        FPendingCapture &Pending = PendingScans[0];
        if (!bWait && !Pending.Harvest.IsReady())
        {
            break;
        }
        Pending.Harvest.Wait();
        // The harvest future fences the producer's write to Publication, including failure.
        auto &Publication = Pending.Handoff->Publication;
        if (Publication.IsValid() && !bWait && !Publication.IsReady())
        {
            break;
        }
        FUnifiedResult Result = Publication.IsValid() ? Publication.Consume() : Pending.Harvest.Consume();
        bSucceeded &= Result.bSucceeded;
        PendingScans.RemoveAt(0, 1, EAllowShrinking::No);
        ApplyUnifiedResult(MoveTemp(Result));
    }
    return bSucceeded;
}

bool URGLUnifiedLidarSubsystem::PublishSensorBatch(const TArray<FSensorWork> &Sensors,
                                                   const TArray<TArray<FUnifiedPoint>> &PointsBySensor,
                                                   double *PublishServiceMs, int32 &PublicationSubmissions,
                                                   uint64 SceneStampNs)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Publish_Sensor_Batch);
    TArray<int32> ActiveSensorIds;
    ActiveSensorIds.Reserve(Sensors.Num());
    for (int32 Index = 0; Index < Sensors.Num(); ++Index)
    {
        if (PointsBySensor[Index].IsEmpty())
        {
            continue;
        }
        const FSensorWork &Sensor = Sensors[Index];
        FSensorPublisherGraph &Graph = PublisherGraphs.FindOrAdd(Sensor.SensorId);
        if (!PrepareSensorPublisher(Sensor, PointsBySensor[Index], Graph))
        {
            return false;
        }
        ActiveSensorIds.Add(Sensor.SensorId);
    }
    if (ActiveSensorIds.IsEmpty())
    {
        return true;
    }

    if (!UpdateSensorPublisherBatch(ActiveSensorIds))
    {
        DestroySensorPublisherBatch();
        return false;
    }

    const bool bMultiplePublishers = ActiveSensorIds.Num() > 1;
    const rgl_node_t Completion =
        bMultiplePublishers ? SensorPublisherCompletion : PublisherGraphs.FindChecked(ActiveSensorIds[0]).PublisherNode;
    const rgl_field_t CompletionField = bMultiplePublishers ? RGL_FIELD_PADDING_8 : RGL_FIELD_XYZ_VEC3_F32;
    const double ServiceStart = PublishServiceMs ? FPlatformTime::Seconds() : 0.0;
    if (!CheckRGL(RGLGraphSubmissionAudit::Run(Completion, TEXT("batch-publish"), SceneStampNs, 0, TEXT(""),
                                               &Sensors[0].Context.WorldId),
                  TEXT("submit unified sensor publication batch")))
    {
        DestroySensorPublisherBatch();
        return false;
    }

    ++PublicationSubmissions;
    const bool bCompleted = CheckRGL(rgl_graph_get_result_size(Completion, CompletionField, nullptr, nullptr),
                                     TEXT("wait for unified sensor publication batch"));
    if (PublishServiceMs)
    {
        *PublishServiceMs += (FPlatformTime::Seconds() - ServiceStart) * 1000.0;
    }
    if (!bCompleted)
    {
        // RGL can store the failure on every remaining node. Read their statuses before destroying the graph.
        for (const int32 SensorId : ActiveSensorIds)
        {
            const FSensorPublisherGraph &Graph = PublisherGraphs.FindChecked(SensorId);
            for (const rgl_node_t Node : {Graph.InputNode, Graph.FormatNode, Graph.PublisherNode})
            {
                rgl_graph_get_result_size(Node, RGL_FIELD_RAY_IDX_U32, nullptr, nullptr);
            }
        }
        DestroySensorPublisherBatch();
    }
    return bCompleted;
}

bool URGLUnifiedLidarSubsystem::PrepareSensorPublisher(const FSensorWork &Entry, const TArray<FUnifiedPoint> &Points,
                                                       FSensorPublisherGraph &Graph)
{
    const rgl_field_t Fields[] = {RGL_FIELD_XYZ_VEC3_F32, RGL_FIELD_INTENSITY_F32, RGL_FIELD_DISTANCE_F32,
                                  RGL_FIELD_RAY_IDX_U32};
    if (!CheckRGL(rgl_node_points_from_array(&Graph.InputNode, Points.GetData(), Points.Num(), Fields,
                                             UE_ARRAY_COUNT(Fields)),
                  TEXT("unified publisher input")))
    {
        return false;
    }
    if (Graph.PublisherNode == nullptr)
    {
        const FTCHARToUTF8 TopicUtf8(*Entry.TopicName);
        const FTCHARToUTF8 FrameUtf8(*Entry.FrameId);
        if (!CheckRGL(rgl_node_points_format(&Graph.FormatNode, Fields, UE_ARRAY_COUNT(Fields)),
                      TEXT("unified publisher format")) ||
            !CheckRGL(rgl_node_points_ros2_publish_with_qos(
                          &Graph.PublisherNode, TopicUtf8.Get(), FrameUtf8.Get(), QOS_POLICY_RELIABILITY_BEST_EFFORT,
                          QOS_POLICY_DURABILITY_VOLATILE, QOS_POLICY_HISTORY_KEEP_LAST, 5),
                      TEXT("unified ROS2 publisher")) ||
            !CheckRGL(rgl_graph_node_add_child(Graph.InputNode, Graph.FormatNode), TEXT("unified input -> format")) ||
            !CheckRGL(rgl_graph_node_add_child(Graph.FormatNode, Graph.PublisherNode),
                      TEXT("unified format -> publisher")))
        {
            DestroyPublisherGraph(Graph);
            return false;
        }
    }
    return true;
}

bool URGLUnifiedLidarSubsystem::UpdateSensorPublisherBatch(const TArray<int32> &ActiveSensorIds)
{
    // SpatialMerge requires at least two inputs. A single publisher can signal its own completion.
    const TArray<int32> NoAttachments;
    const TArray<int32> &SensorIds = ActiveSensorIds.Num() > 1 ? ActiveSensorIds : NoAttachments;
    if (SensorIds == AttachedSensorPublishers)
    {
        return true;
    }

    // A padding-only merge joins the branches and counts their points without copying point fields.
    constexpr rgl_field_t Padding = RGL_FIELD_PADDING_8;
    if (SensorPublisherCompletion == nullptr &&
        !CheckRGL(rgl_node_points_spatial_merge(&SensorPublisherCompletion, &Padding, 1),
                  TEXT("create unified sensor publication completion")))
    {
        return false;
    }
    for (const int32 SensorId : AttachedSensorPublishers)
    {
        if (!SensorIds.Contains(SensorId) &&
            !CheckRGL(rgl_graph_node_remove_child(PublisherGraphs.FindChecked(SensorId).PublisherNode,
                                                  SensorPublisherCompletion),
                      TEXT("detach inactive sensor from publication batch")))
        {
            return false;
        }
    }
    for (const int32 SensorId : SensorIds)
    {
        if (!AttachedSensorPublishers.Contains(SensorId) &&
            !CheckRGL(rgl_graph_node_add_child(PublisherGraphs.FindChecked(SensorId).PublisherNode,
                                               SensorPublisherCompletion),
                      TEXT("attach sensor to publication batch")))
        {
            return false;
        }
    }
    AttachedSensorPublishers = SensorIds;
    return true;
}

void URGLUnifiedLidarSubsystem::DestroyPublisherGraph(FSensorPublisherGraph &Graph)
{
    for (const auto Node : {Graph.InputNode, Graph.FormatNode, Graph.PublisherNode, Graph.CompletionNode})
    {
        bool bAlive = false;
        if (Node && rgl_node_is_alive(Node, &bAlive) == RGL_SUCCESS && bAlive)
            rgl_graph_destroy(Node);
    }
    Graph.InputNode = Graph.FormatNode = Graph.PublisherNode = Graph.CompletionNode = nullptr;
}

void URGLUnifiedLidarSubsystem::DestroySensorPublisherBatch()
{
    for (TPair<int32, FSensorPublisherGraph> &Pair : PublisherGraphs)
    {
        DestroyPublisherGraph(Pair.Value);
    }
    PublishScratch.Empty();
    PublisherGraphs.Reset();
    AttachedSensorPublishers.Reset();
    bool bAlive = false;
    if (SensorPublisherCompletion && rgl_node_is_alive(SensorPublisherCompletion, &bAlive) == RGL_SUCCESS && bAlive)
    {
        rgl_graph_destroy(SensorPublisherCompletion);
    }
    SensorPublisherCompletion = nullptr;
}

void URGLUnifiedLidarSubsystem::DestroyGraph()
{
    FScopeLock NativeLock(&RGLNativeMutex());
    DestroySensorPublisherBatch();
    CaptureFields = {};
    PublicationFields = {};
}

bool URGLUnifiedLidarSubsystem::CheckRGL(const rgl_status_t Status, const TCHAR *Operation)
{
    if (Status == RGL_SUCCESS)
    {
        return true;
    }
    const char *Error = nullptr;
    rgl_get_last_error_string(&Error);
    UE_LOG(LogRGLUnifiedLidar, Error, TEXT("%s failed: %s"), Operation,
           Error != nullptr ? UTF8_TO_TCHAR(Error) : TEXT("unknown RGL error"));
    return false;
}

void URGLUnifiedLidarSubsystem::SetCaptureDiagnostics(bool Enabled)
{
    check(IsInGameThread());
    ConsumePendingScan(true);
    DestroyGraph();
    bCaptureDiagnostics = Enabled;
}
void URGLUnifiedLidarSubsystem::CaptureNowForTest()
{
    bForceCapture = true;
    TimeUntilNextScan = 0;
    Tick(0);
    bForceCapture = false;
}

void URGLUnifiedLidarSubsystem::ReloadSettings()
{
    check(IsInGameThread());
    ConsumePendingScan(true);
    DestroyGraph();
    const URGLUnifiedLidarSettings *Settings = GetDefault<URGLUnifiedLidarSettings>();
    ScanRateOverrideHz = Settings->ScanRateOverrideHz;
    bEnableNoise = Settings->bEnableNoise;
    DefaultIntensity = Settings->DefaultIntensity;
    ReflectivityAlpha = Settings->ReflectivityAlpha;
}
