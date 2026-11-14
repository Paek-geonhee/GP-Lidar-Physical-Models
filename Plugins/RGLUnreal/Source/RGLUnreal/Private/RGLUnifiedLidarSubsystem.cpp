#include "RGLUnifiedLidarSubsystem.h"
#include "RGLDivergence/RGLDivergenceOptimization.h"

#include "Async/Async.h"
#include "HAL/PlatformTime.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "RGLCoordinateConverter.h"
#include "RGLidarSensorComponent.h"
#include "RGLUnrealModule.h"
#include "RGLSensorManagerSubsystem.h"
#include "RGLSceneSubsystem.h"
#include "Misc/ScopeLock.h"

DEFINE_LOG_CATEGORY_STATIC(LogRGLUnifiedLidar, Log, All);

namespace
{
rgl_mat3x4f MakeLocalRay(const float Azimuth, const float Elevation)
{
    const FVector3f Direction(FMath::Cos(Elevation) * FMath::Cos(Azimuth),
        -FMath::Cos(Elevation) * FMath::Sin(Azimuth), FMath::Sin(Elevation));
    FVector3f XAxis = FVector3f::CrossProduct(FVector3f::ZAxisVector, Direction).GetSafeNormal();
    if (XAxis.IsNearlyZero())
    {
        XAxis = FVector3f::XAxisVector;
    }
    const FVector3f YAxis = FVector3f::CrossProduct(Direction, XAxis).GetSafeNormal();
    return {{{XAxis.X, YAxis.X, Direction.X, 0.0f},
             {XAxis.Y, YAxis.Y, Direction.Y, 0.0f},
             {XAxis.Z, YAxis.Z, Direction.Z, 0.0f}}};
}

rgl_mat3x4f MultiplyAffine(const rgl_mat3x4f& A, const rgl_mat3x4f& B)
{
    rgl_mat3x4f Result{};
    for (int32 Row = 0; Row < 3; ++Row)
    {
        for (int32 Column = 0; Column < 3; ++Column)
        {
            for (int32 K = 0; K < 3; ++K)
            {
                Result.value[Row][Column] += A.value[Row][K] * B.value[K][Column];
            }
        }
        Result.value[Row][3] = A.value[Row][3];
        for (int32 K = 0; K < 3; ++K)
        {
            Result.value[Row][3] += A.value[Row][K] * B.value[K][3];
        }
    }
    return Result;
}

rgl_vec3f TransformPoint(const rgl_mat3x4f& Transform, const rgl_vec3f& Point)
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

void URGLUnifiedLidarSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Collection.InitializeDependency<URGLSceneSubsystem>();
    Collection.InitializeDependency<URGLSensorManagerSubsystem>();
    Super::Initialize(Collection);
    ReloadSettings();
    UE_LOG(LogRGLUnifiedLidar, Display,
        TEXT("Unified subsystem initialized mode=%s publication=%s topic=%s frame=%s scan_rate_override=%.2fHz busy_policy=drop"),
        SubsystemExecutionMode == ERGLUnifiedSubsystemExecutionMode::Asynchronous ? TEXT("Asynchronous") : TEXT("Synchronous"),
        PublicationMode == ERGLUnifiedPublicationMode::SingleTopic ? TEXT("SingleTopic") : TEXT("PerSensorTopics"),
        *UnifiedTopicName, TEXT("map"), ScanRateOverrideHz);
    UE_LOG(LogRGLUnifiedLidar, Display,
        TEXT("Unified Sim-to-Real noise=%s angular_std=[%.4f, %.4f]deg distance_std=[%.4f + %.6f/m]m divergence=[%.4f, %.4f]deg return_mode=%s intensity=%.2f reflectivity_alpha=%.3f"),
        bEnableNoise ? TEXT("enabled") : TEXT("disabled"),
        HorizontalAngularNoiseStdDevDegrees, VerticalAngularNoiseStdDevDegrees,
        DistanceNoiseStdDevBaseMeters, DistanceNoiseStdDevRisePerMeter,
        HorizontalBeamDivergenceDegrees, VerticalBeamDivergenceDegrees,
        *UEnum::GetValueAsString(ReturnMode),
        DefaultIntensity, ReflectivityAlpha);
}

bool URGLUnifiedLidarSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE ||
        WorldType == EWorldType::Editor || WorldType == EWorldType::EditorPreview;
}

void URGLUnifiedLidarSubsystem::Deinitialize()
{
    ConsumePendingScan(true);
    Registry.Reset();
    DestroyGraph();
    Super::Deinitialize();
}

void URGLUnifiedLidarSubsystem::SetDivergencePreprocessor(bool Enabled,ERGLDivergenceMethod Method,EMeshGuidedPath MeshPath)
{
    ConsumePendingScan(true);DestroyGraph();bUseDivergencePreprocessor=Enabled;DivergenceMethod=Method;MeshGuidedPath=MeshPath;
}

void URGLUnifiedLidarSubsystem::SetReturnMode(const ERGLLidarReturnMode NewMode)
{
    if (ReturnMode == NewMode)
    {
        return;
    }
    ConsumePendingScan(true);
    DestroyGraph();
    ReturnMode = NewMode;
    UE_LOG(LogRGLUnifiedLidar, Display, TEXT("Unified return mode changed to %s"),
        *UEnum::GetValueAsString(ReturnMode));
}

void URGLUnifiedLidarSubsystem::Tick(const float DeltaTime)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Tick);
    if (!ConsumePendingScan(false))
    {
        UE_LOG(LogRGLUnifiedLidar, Error, TEXT("Asynchronous Unified RGL scan failed"));
    }
    if(!bAutomaticCaptureScheduling && !bForceCapture){return;}
    Registry.RemoveAll([](const FRGLUnifiedSensorRegistration& Entry)
    {
        return !IsValid(Entry.Sensor) || !Entry.Sensor->IsSensorRunning() ||
            Entry.Sensor->ExecutionMode != ERGLSensorExecutionMode::Unified;
    });
    if (Registry.IsEmpty())
    {
        return;
    }
    TimeUntilNextScan -= DeltaTime;
    if (TimeUntilNextScan <= 0.0f)
    {
        const auto ScheduleNextCapture = [this]()
        {
            float HighestRate = ScanRateOverrideHz;
            for (const FRGLUnifiedSensorRegistration& Entry : Registry)
            {
                HighestRate = FMath::Max(HighestRate, Entry.Sensor->ScanRateHz);
            }
            TimeUntilNextScan = 1.0f / FMath::Max(HighestRate, 0.1f);
        };
        ScheduledRequests.Reset();
        auto* Manager=GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>();
        for(const auto& Entry:Registry){ScheduledRequests.Add(Manager->Request(Entry.Sensor,bUseDivergencePreprocessor?TEXT("sensor-cpu"):TEXT("native")));}
        if (PendingScan.IsValid())
        {
            // Match independent asynchronous sensors: queue depth is one and a
            // scheduled request is discarded while its RGL graph is still active.
            ++DroppedAsyncScanCount;
            for(const auto& C:ScheduledRequests){Manager->Drop(C);}
            ScheduleNextCapture();
            return;
        }
        for(const auto& C:ScheduledRequests){Manager->Accept(C);}
        FUnifiedWork Work = PrepareUnifiedWork();
        if (SubsystemExecutionMode == ERGLUnifiedSubsystemExecutionMode::Asynchronous)
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Asynchronous_Dispatch);
            PendingScan = Async(EAsyncExecution::ThreadPool, [this, Work = MoveTemp(Work)]() mutable
            {
                TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Asynchronous_Worker);
                return ExecuteUnifiedWork(MoveTemp(Work));
            });
        }
        else
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Synchronous_GameThread);
            FUnifiedResult Result = ExecuteUnifiedWork(MoveTemp(Work));
            if (!Result.bSucceeded)
            {
                UE_LOG(LogRGLUnifiedLidar, Error, TEXT("Synchronous Unified RGL scan failed"));
            }
            ApplyUnifiedResult(MoveTemp(Result));
        }
        ScheduleNextCapture();
    }
}

void URGLUnifiedLidarSubsystem::SetSubsystemExecutionMode(const ERGLUnifiedSubsystemExecutionMode NewMode)
{
    if (SubsystemExecutionMode == NewMode)
    {
        return;
    }
    ConsumePendingScan(true);
    SubsystemExecutionMode = NewMode;
    UE_LOG(LogRGLUnifiedLidar, Display, TEXT("Unified subsystem execution mode changed to %s"),
        NewMode == ERGLUnifiedSubsystemExecutionMode::Asynchronous ? TEXT("Asynchronous") : TEXT("Synchronous"));
}

void URGLUnifiedLidarSubsystem::SetPublicationMode(const ERGLUnifiedPublicationMode NewMode)
{
    if (PublicationMode == NewMode)
    {
        return;
    }
    ConsumePendingScan(true);
    PublicationMode = NewMode;
    UE_LOG(LogRGLUnifiedLidar, Display, TEXT("Unified publication mode changed to %s"),
        NewMode == ERGLUnifiedPublicationMode::PerSensorTopics ? TEXT("PerSensorTopics") : TEXT("SingleTopic"));
}

TStatId URGLUnifiedLidarSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(URGLUnifiedLidarSubsystem, STATGROUP_Tickables);
}

bool URGLUnifiedLidarSubsystem::RegisterSensor(URGLidarSensorComponent* Sensor)
{
    ConsumePendingScan(true);
    if (!IsValid(Sensor) || Registry.ContainsByPredicate([Sensor](const FRGLUnifiedSensorRegistration& Entry)
        { return Entry.Sensor == Sensor; }))
    {
        return IsValid(Sensor);
    }
    FRGLUnifiedSensorRegistration& Entry = Registry.AddDefaulted_GetRef();
    Entry.SensorId = GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>()->RegisterSensor(Sensor);
    if(Entry.SensorId==INDEX_NONE){Registry.Pop();return false;}
    Entry.Sensor = Sensor;
    Entry.TopicName = Sensor->GetResolvedTopicName();
    // Per-sensor Unified clouds are transformed back into their sensor-local
    // coordinates and intentionally use the same fixed frame as individual LiDAR output.
    Entry.FrameId = Sensor->FrameId;
    TimeUntilNextScan = 0.0f;
    UE_LOG(LogRGLUnifiedLidar, Display, TEXT("Unified sensor registered id=%d component=%s"),
        Entry.SensorId, *Sensor->GetPathName());
    return true;
}

void URGLUnifiedLidarSubsystem::UnregisterSensor(URGLidarSensorComponent* Sensor)
{
    ConsumePendingScan(true);
    const FRGLUnifiedSensorRegistration* Existing = Registry.FindByPredicate(
        [Sensor](const FRGLUnifiedSensorRegistration& Entry) { return Entry.Sensor == Sensor; });
    const int32 SensorId = Existing != nullptr ? Existing->SensorId : INDEX_NONE;
    Registry.RemoveAll([Sensor](const FRGLUnifiedSensorRegistration& Entry) { return Entry.Sensor == Sensor; });
    if (FSensorPublisherGraph* PublisherGraph = PublisherGraphs.Find(SensorId))
    {
        FScopeLock NativeLock(&RGLNativeMutex());
        DestroyPublisherGraph(*PublisherGraph);
        PublisherGraphs.Remove(SensorId);
    }
}

URGLUnifiedLidarSubsystem::FUnifiedWork URGLUnifiedLidarSubsystem::PrepareUnifiedWork()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Prepare);
    check(IsInGameThread());const double Begin=FPlatformTime::Seconds();FUnifiedWork Work;
    auto& Config=Work.Config;Config.bEnableNoise=bEnableNoise;Config.bDiagnostics=bCaptureDiagnostics;
    Config.bDivergenceCPU=bUseDivergencePreprocessor;Config.DivergenceMethod=DivergenceMethod;Config.bCenterAxisOutput=bDivergenceNativeCenterAxisOutput;
    Config.bDetailedTiming=bDivergenceDetailedTiming;Work.SnapshotStartSeconds=Begin;
    Config.Mean=AngularNoiseMeanDegrees;Config.HStd=HorizontalAngularNoiseStdDevDegrees;Config.VStd=VerticalAngularNoiseStdDevDegrees;
    Config.DMean=DistanceNoiseMeanMeters;Config.DBase=DistanceNoiseStdDevBaseMeters;Config.DRise=DistanceNoiseStdDevRisePerMeter;
    Config.HDiv=HorizontalBeamDivergenceDegrees;Config.VDiv=VerticalBeamDivergenceDegrees;Config.Intensity=DefaultIntensity;Config.Alpha=ReflectivityAlpha;
    Config.Return=ReturnMode;Config.Publication=PublicationMode;Config.Topic=UnifiedTopicName;
    Work.SceneTime=static_cast<uint64>(GetWorld()->GetTimeSeconds()*1.e9);
    int32 SensorIndex=0;
    const bool Zero=!bEnableNoise || (AngularNoiseMeanDegrees==0 && HorizontalAngularNoiseStdDevDegrees==0 && VerticalAngularNoiseStdDevDegrees==0);
    for(auto& Entry:Registry)
    {
        URGLidarSensorComponent* Sensor=Entry.Sensor;auto& SW=Work.Sensors.AddDefaulted_GetRef();SW.SensorId=Entry.SensorId;
        SW.Context=ScheduledRequests[SensorIndex];
        ++SensorIndex;SW.TopicName=Entry.TopicName;SW.FrameId=Entry.FrameId;SW.FirstRayIndex=Work.Rays.Num();
        SW.bWorldOutput=Sensor->bPublishWorldCoordinates;
        SW.SensorInverse=FRGLCoordinateConverter::Transform(Sensor->GetComponentTransform().Inverse());
        SW.SensorBody=FRGLCoordinateConverter::Transform(Sensor->GetComponentTransform());
        SW.HitpointNoise.bEnabled=bEnableNoise && Sensor->bEnableNoise && Sensor->bEnableAngularHitpointNoise;
        SW.HitpointNoise.AngularMeanDegrees=Sensor->HitpointAngularMeanDegrees;
        SW.HitpointNoise.HorizontalAngularStdDevDegrees=Sensor->HorizontalHitpointStdDevDegrees;
        SW.HitpointNoise.VerticalAngularStdDevDegrees=Sensor->VerticalHitpointStdDevDegrees;
        const auto& Pattern = Sensor->GetCapturePattern();
        TArray<rgl_mat3x4f> Rays;
        Rays.Reserve(Pattern.Num());
        for (const auto& Local : Pattern)
        {
            Rays.Add(Zero ? FRGLRuntimeRays::Pose(Local * Sensor->GetComponentTransform()) :
                MultiplyAffine(SW.SensorBody, FRGLRuntimeRays::Pose(Local)));
        }
        TArray<float> H;Sensor->BuildHorizontalAnglesDegrees(H);
        for(int32 R=0;R<Rays.Num();++R){Work.Rays.Add(Rays[R]);Work.RingIds.Add(R/H.Num());Work.Ranges.Add({{FMath::Max(0.f,Sensor->MinimumRangeMeters),FMath::Max(Sensor->MinimumRangeMeters,Sensor->MaximumRangeMeters)}});}
        SW.RayCount=Rays.Num();Entry.FirstRayIndex=SW.FirstRayIndex;Entry.RayCount=SW.RayCount;Work.TotalRayCount+=SW.RayCount;
        if(Config.bDivergenceCPU)
        {
            for(int32 R=0;R<Rays.Num();++R)
            {
                FRGLDivergenceRay B;B.Capture=SW.Context;B.LocalRayIndex=R;B.SensorIndex=Work.Sensors.Num()-1;B.Pose=Rays[R];B.RingId=R/H.Num();B.Range=Work.Ranges[SW.FirstRayIndex+R];
                auto& D=B.Settings;D.bEnabled=Sensor->bEnableDivergence;D.Method=Config.DivergenceMethod;D.HorizontalDegrees=Sensor->HorizontalBeamDivergenceDegrees;D.VerticalDegrees=Sensor->VerticalBeamDivergenceDegrees;
                D.MeshPath=MeshGuidedPath;
                D.ReferenceRangeMeters=Sensor->DivergenceReferenceRangeMeters;D.CellDiameterMeters=Sensor->DivergenceCellDiameterMeters;D.RangeDiscontinuityMeters=Sensor->DivergenceRangeDiscontinuityMeters;
                D.MaxSupplementalSamples=Sensor->DivergenceMaxSupplementalSamples;D.MaxRefinementRounds=Sensor->DivergenceMaxRefinementRounds;D.ReturnMode=Sensor->ReturnMode;D.bNativeCenterAxisOutput=Config.bCenterAxisOutput;D.bNativeReturnCompatibility=Config.bCenterAxisOutput && D.Method==ERGLDivergenceMethod::NativeReference;
                Work.DivergenceRays.Add(B);
            }
        }
    }
    if(Config.bDivergenceCPU){Work.SceneSnapshot=GetWorld()->GetSubsystem<URGLSceneSubsystem>()->CaptureDivergenceSnapshot(Config.DivergenceMethod==ERGLDivergenceMethod::MeshGuided);}
    Work.SnapshotEndSeconds=FPlatformTime::Seconds();Work.PrepareMs=(Work.SnapshotEndSeconds-Begin)*1000;return Work;
}

URGLUnifiedLidarSubsystem::FUnifiedResult URGLUnifiedLidarSubsystem::ExecuteUnifiedWork(FUnifiedWork Work)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Scan_Total);
    const double StartSeconds = FPlatformTime::Seconds();
    FUnifiedResult Result;
    for(const auto& S:Work.Sensors){Result.Contexts.Add(S.Context);}
    FScopeLock NativeLock(&RGLNativeMutex());const double Acquired=FPlatformTime::Seconds();
    Result.Timing.PrepareMs=Work.PrepareMs;
    Result.Timing.SnapshotStartSeconds=Work.SnapshotStartSeconds;Result.Timing.SnapshotEndSeconds=Work.SnapshotEndSeconds;
    Result.Timing.WorkerStartSeconds=StartSeconds;Result.Timing.NativeAcquiredSeconds=Acquired;
    if(!Result.Contexts.IsEmpty()){Result.Timing.QueueMs=FMath::Max(0.,(Acquired-Result.Contexts[0].RequestedSeconds)*1000-Work.PrepareMs);}
    const auto& C=Work.Config;
    Result.Timing.NativeWaitMs=(Acquired-StartSeconds)*1000;
    const float AngularNoiseMean = C.bEnableNoise ? FMath::DegreesToRadians(C.Mean) : 0.0f;
    const float HorizontalAngularNoiseStdDev = C.bEnableNoise ?
        FMath::DegreesToRadians(FMath::Max(0.0f, C.HStd)) : 0.0f;
    const float VerticalAngularNoiseStdDev = C.bEnableNoise ?
        FMath::DegreesToRadians(FMath::Max(0.0f, C.VStd)) : 0.0f;
    const float DistanceNoiseMean = C.bEnableNoise ? C.DMean : 0.0f;
    const float DistanceNoiseStdDevBase = C.bEnableNoise ? FMath::Max(0.0f, C.DBase) : 0.0f;
    const float DistanceNoiseStdDevRise = C.bEnableNoise ? FMath::Max(0.0f, C.DRise) : 0.0f;
    double Submitted=FPlatformTime::Seconds();int32 ResultCount=0;
    if(C.bDivergenceCPU)
    {
        FRGLDivergenceNativeNoise Native;Native.bAngular=(AngularNoiseMean!=0 || HorizontalAngularNoiseStdDev!=0 || VerticalAngularNoiseStdDev!=0);
        Native.MeanRadians=AngularNoiseMean;Native.HorizontalStdRadians=HorizontalAngularNoiseStdDev;Native.VerticalStdRadians=VerticalAngularNoiseStdDev;Native.DefaultIntensity=C.Intensity;Native.ReflectivityAlpha=C.Alpha;
        Native.bDetailedTiming=C.bDetailedTiming;
        const double SceneClockStart = C.bDetailedTiming ? FPlatformTime::Seconds() : 0;
        if (!CheckRGL(rgl_scene_set_time(nullptr,Work.SceneTime),TEXT("divergence capture time"))) return Result;
        if (C.bDetailedTiming) Result.Timing.DivergenceSceneClockMs = (FPlatformTime::Seconds() - SceneClockStart) * 1000;
        if(!FRGLDivergenceRuntime::Execute(Work.DivergenceRays,Work.SceneSnapshot,Native,Result.Divergence))
        {UE_LOG(LogRGLUnifiedLidar,Error,TEXT("Divergence capture failed: %s"),*Result.Divergence.Error);return Result;}
        const double PackStart = C.bDetailedTiming ? FPlatformTime::Seconds() : 0;
        ResultPositions.Reset();ResultDistances.Reset();ResultRayIndices.Reset();ResultIntensities.Reset();
        for(const auto& Return:Result.Divergence.Returns)
        {ResultPositions.Add(Return.OutputWorldMeters);ResultDistances.Add(Return.Candidate.DistanceMeters);ResultIntensities.Add(Return.Candidate.Intensity);ResultRayIndices.Add(Return.Candidate.Key.OriginalGlobalIndex);}
        if (C.bDetailedTiming) Result.Timing.DivergenceResultPackMs = (FPlatformTime::Seconds() - PackStart) * 1000;
        ResultCount=ResultPositions.Num();Result.TotalRayCount=Work.TotalRayCount;Result.Timing.ReadbackMs=Result.Divergence.TraceReadbackMs;
        const auto& D=Result.Divergence;auto& T=Result.Timing;
        T.DivergenceValidateMs=D.ValidateMs;T.DivergenceProbePrepareMs=D.ProbePrepareMs;T.DivergenceProbeIndexMs=D.ProbeIndexMs;
        T.QueryBatches=D.QueryCount;T.SubmittedRays=D.EmittedRays;T.DivergenceBuildMs=D.SampleBuildMs;T.DivergenceSelectMs=D.SelectionMs;
        T.QueryInputMs=D.QueryInputMs;T.GraphPrepareMs=D.GraphPrepareMs;T.QuerySubmitMs=D.SubmitMs;T.QueryWaitMs=D.WaitMs;
        T.QueryReadbackMs=D.FieldReadbackMs;T.QueryMapMs=D.MappingMs;T.QueryDestroyMs=D.GraphDestroyMs;
        T.QueryGpuSpanMs=D.QueryGpuSpanMs;T.QueryCpuMs=D.QueryCpuMs;T.ProbeGpuSpanMs=D.ProbeGpuSpanMs;T.SupplementalGpuSpanMs=D.SupplementalGpuSpanMs;
        const auto& M=D.MeshProfile;T.MeshValidateMs=M.ValidateMs;T.MeshBoundsMs=M.BoundsMs;T.MeshTraverseMs=M.TraverseMs;T.MeshSortMs=M.SortMs;T.MeshClipMs=M.ClipMs;T.MeshEmitMs=M.CentroidEmitMs;
        T.MeshVisitedNodes=M.VisitedNodes;T.MeshVisitedTriangles=M.VisitedTriangles;T.MeshClippedTriangles=M.ClippedTriangles;T.MeshNonemptyClips=M.NonemptyClips;T.MeshProposals=M.Proposals;
    }
    else
    {
    const double NativeGraphStart=FPlatformTime::Seconds();
    if (!Work.Rays.IsEmpty())
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Graph_Update);
        if (!CheckRGL(rgl_node_rays_from_mat3x4f(&RaysNode, Work.Rays.GetData(), Work.Rays.Num()), TEXT("unified rays")) ||
            !CheckRGL(rgl_node_rays_set_ring_ids(&RingNode, Work.RingIds.GetData(), Work.RingIds.Num()), TEXT("unified ring ids")) ||
            !CheckRGL(rgl_node_rays_set_range(&RangeNode, Work.Ranges.GetData(), Work.Ranges.Num()), TEXT("unified ranges")) ||
            !CheckRGL(rgl_node_gaussian_noise_angular_ray(&HorizontalAngularNoiseNode,
                AngularNoiseMean, HorizontalAngularNoiseStdDev, RGL_AXIS_Y), TEXT("unified horizontal angular noise")) ||
            !CheckRGL(rgl_node_gaussian_noise_angular_ray(&VerticalAngularNoiseNode,
                AngularNoiseMean, VerticalAngularNoiseStdDev, RGL_AXIS_X), TEXT("unified vertical angular noise")) ||
            !CheckRGL(rgl_node_gaussian_noise_distance(&DistanceNoiseNode, DistanceNoiseMean,
                DistanceNoiseStdDevBase, DistanceNoiseStdDevRise), TEXT("unified distance noise")))
        {
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
        Result.TotalRayCount = Work.TotalRayCount;
    }
    else
    {
        Result.TotalRayCount = Work.TotalRayCount;
    }
    const rgl_field_t Fields[] = {
        RGL_FIELD_XYZ_VEC3_F32, RGL_FIELD_RAY_IDX_U32, RGL_FIELD_INTENSITY_F32, RGL_FIELD_DISTANCE_F32};
    if (RaytraceNode == nullptr)
    {
        if(C.bDiagnostics)
        {
            if(RGLLidarReturnMode::IsDual(C.Return)){UE_LOG(LogRGLUnifiedLidar,Error,TEXT("Full-ray diagnostics require single return"));return Result;}
            const rgl_field_t DebugFields[]={RGL_FIELD_RAY_POSE_MAT3x4_F32,RGL_FIELD_RAY_IDX_U32,RGL_FIELD_XYZ_VEC3_F32,RGL_FIELD_DISTANCE_F32,RGL_FIELD_INTENSITY_F32,RGL_FIELD_IS_HIT_I32};
            if(!CheckRGL(rgl_node_points_yield(&AllRayYieldNode,DebugFields,6),TEXT("unified full ray diagnostic"))){return Result;}
        }

        if (RGLLidarReturnMode::IsDual(C.Return) &&
            C.HDiv <= 0.0f && C.VDiv <= 0.0f)
        {
            UE_LOG(LogRGLUnifiedLidar, Error,
                TEXT("Unified dual return mode requires non-zero beam divergence"));
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
        if (!CheckRGL(rgl_node_raytrace(&RaytraceNode, nullptr), TEXT("unified raytrace")) ||
            !CheckRGL(rgl_node_raytrace_configure_beam_divergence(RaytraceNode,
                FMath::DegreesToRadians(FMath::Max(0.0f, C.HDiv)),
                FMath::DegreesToRadians(FMath::Max(0.0f, C.VDiv))),
                TEXT("unified beam divergence")) ||
            !CheckRGL(rgl_node_raytrace_configure_default_intensity(RaytraceNode,
                FMath::Max(0.0f, C.Intensity)), TEXT("unified default intensity")) ||
            !CheckRGL(rgl_node_raytrace_configure_reflectivity_alpha(RaytraceNode,
                FMath::Max(0.0f, C.Alpha)), TEXT("unified reflectivity alpha")) ||
            !CheckRGL(rgl_node_raytrace_configure_return_mode(RaytraceNode,
                RGLLidarReturnMode::ToNative(C.Return)), TEXT("unified return mode")) ||
            !CheckRGL(rgl_node_points_compact_by_field(&CompactNode, RGL_FIELD_IS_HIT_I32), TEXT("unified compact")) ||
            !CheckRGL(rgl_node_points_yield(&YieldNode, Fields, UE_ARRAY_COUNT(Fields)), TEXT("unified yield")) ||
            !CheckRGL(rgl_graph_node_add_child(RaysNode, RingNode), TEXT("unified rays -> rings")) ||
            !CheckRGL(rgl_graph_node_add_child(RingNode, RangeNode), TEXT("unified rings -> ranges")) ||
            !CheckRGL(rgl_graph_node_add_child(RangeNode,HorizontalAngularNoiseNode), TEXT("unified ranges -> horizontal noise")) ||
            !CheckRGL(rgl_graph_node_add_child(HorizontalAngularNoiseNode, VerticalAngularNoiseNode), TEXT("unified horizontal -> vertical noise")) ||
            !CheckRGL(rgl_graph_node_add_child(VerticalAngularNoiseNode, RaytraceNode), TEXT("unified vertical noise -> raytrace")) ||
            !CheckRGL(rgl_graph_node_add_child(RaytraceNode,C.bDiagnostics?AllRayYieldNode:CompactNode), TEXT("unified raytrace -> compact")) ||
            (C.bDiagnostics && !CheckRGL(rgl_graph_node_add_child(AllRayYieldNode,CompactNode),TEXT("unified debug -> compact"))) ||
            !CheckRGL(rgl_graph_node_add_child(CompactNode, DistanceNoiseNode), TEXT("unified compact -> distance noise")) ||
            !CheckRGL(rgl_graph_node_add_child(DistanceNoiseNode, YieldNode), TEXT("unified distance noise -> yield")))
        {
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
    }
    const double SubmitStart=FPlatformTime::Seconds();
    Result.Timing.GraphPrepareMs=(SubmitStart-NativeGraphStart)*1000;
    double NativeGpuBegin=0;
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_RGL_Run);
        if (!CheckRGL(rgl_scene_set_time(nullptr, Work.SceneTime), TEXT("unified scene time")))
        {return Result;}
        NativeGpuBegin=FPlatformTime::Seconds();
        if (!CheckRGL(rgl_graph_run(RaysNode), TEXT("unified graph run")))
        {
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
    }
    Submitted=FPlatformTime::Seconds();Result.Timing.SubmitMs=(Submitted-SubmitStart)*1000;
    Result.Timing.QuerySubmitMs=Result.Timing.SubmitMs;Result.Timing.QueryBatches=1;Result.Timing.SubmittedRays=Work.TotalRayCount;
    const double ReadbackStart=FPlatformTime::Seconds();
    double FieldReadbackStart=ReadbackStart;
    int32 ElementSize = 0;
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Result_Wait_And_Collection);
        if (!CheckRGL(rgl_graph_get_result_size(YieldNode, RGL_FIELD_XYZ_VEC3_F32, &ResultCount, &ElementSize),
                TEXT("unified result size")))
        {
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
        FieldReadbackStart=FPlatformTime::Seconds();Result.Timing.QueryWaitMs=(FieldReadbackStart-ReadbackStart)*1000;
        ResultPositions.SetNumUninitialized(ResultCount);
        ResultRayIndices.SetNumUninitialized(ResultCount);
        ResultIntensities.SetNumUninitialized(ResultCount);ResultDistances.SetNumUninitialized(ResultCount);
        if (ResultCount > 0 &&
            (!CheckRGL(rgl_graph_get_result_data(YieldNode, RGL_FIELD_XYZ_VEC3_F32, ResultPositions.GetData()), TEXT("unified xyz")) ||
             !CheckRGL(rgl_graph_get_result_data(YieldNode, RGL_FIELD_RAY_IDX_U32, ResultRayIndices.GetData()), TEXT("unified ray indices")) ||
             !CheckRGL(rgl_graph_get_result_data(YieldNode, RGL_FIELD_INTENSITY_F32, ResultIntensities.GetData()), TEXT("unified intensity")) ||
             !CheckRGL(rgl_graph_get_result_data(YieldNode,RGL_FIELD_DISTANCE_F32,ResultDistances.GetData()),TEXT("unified distance"))))
        {
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
    }
    Result.Timing.ReadbackMs=(FPlatformTime::Seconds()-ReadbackStart)*1000;
    Result.Timing.QueryReadbackMs=(FPlatformTime::Seconds()-FieldReadbackStart)*1000;
    if(C.bDetailedTiming)
    {
        const double End=FPlatformTime::Seconds();Result.Timing.QueryGpuSpanMs=(End-NativeGpuBegin)*1000;
        Result.Timing.QueryCpuMs=(End-NativeGraphStart)*1000-Result.Timing.QueryGpuSpanMs;
    }
    }
    TArray<rgl_vec3f> NativeSnapshot,HitpointSnapshot;TArray<float> NativeDistances;
    if(C.bDiagnostics){NativeSnapshot=ResultPositions;HitpointSnapshot=ResultPositions;NativeDistances=ResultDistances;}
    if(C.bDivergenceCPU)
    {
        const double NativePostStart=FPlatformTime::Seconds();
        for(const auto& S:Work.Sensors)
        {
            auto HP=S.HitpointNoise;HP.bEnabled=HP.bEnabled &&
                (HP.AngularMeanDegrees!=0 || HP.HorizontalAngularStdDevDegrees!=0 || HP.VerticalAngularStdDevDegrees!=0);
            FRGLNoisePreprocessSettings D;D.bEnabled=C.bEnableNoise && (C.DMean!=0 || C.DBase!=0 || C.DRise!=0);
            D.DistanceMeanMeters=C.DMean;D.DistanceStdDevBaseMeters=C.DBase;D.DistanceStdDevRisePerMeter=C.DRise;
            if(!HP.bEnabled && !D.bEnabled){continue;}
            TArray<int32> Indices;TArray<rgl_vec3f> Local,Origins;TArray<float> Distances;
            for(int32 J=0;J<ResultCount;++J)
            {
                const int32 Original=ResultRayIndices[J];if(Original<S.FirstRayIndex || Original>=S.FirstRayIndex+S.RayCount){continue;}
                if(!Result.Divergence.CenterPoses.IsValidIndex(Original)){return Result;}
                const auto& Pose=Result.Divergence.CenterPoses[Original];const rgl_vec3f WorldOrigin{{Pose.value[0][3],Pose.value[1][3],Pose.value[2][3]}};
                const auto Origin=TransformPoint(S.SensorInverse,WorldOrigin);const auto P=TransformPoint(S.SensorInverse,ResultPositions[J]);
                Indices.Add(J);Origins.Add(Origin);Local.Add({{P.value[0]-Origin.value[0],P.value[1]-Origin.value[1],P.value[2]-Origin.value[2]}});Distances.Add(ResultDistances[J]);
            }
            FString Error;if(!FRGLDivergenceRuntime::NativePostNoise(Local,Distances,HP,D,Error)){UE_LOG(LogRGLUnifiedLidar,Error,TEXT("Divergence native postprocess: %s"),*Error);return Result;}
            for(int32 K=0;K<Indices.Num();++K){const rgl_vec3f P{{Local[K].value[0]+Origins[K].value[0],Local[K].value[1]+Origins[K].value[1],Local[K].value[2]+Origins[K].value[2]}};ResultPositions[Indices[K]]=TransformPoint(S.SensorBody,P);ResultDistances[Indices[K]]=Distances[K];}
        }
        Result.Timing.NativePostNoiseMs=(FPlatformTime::Seconds()-NativePostStart)*1000;
    }
    const double PublishStart=FPlatformTime::Seconds();
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Publication);
    if(!CheckRGL(rgl_scene_set_time(nullptr,Work.SceneTime),TEXT("unified publish capture time"))){return Result;}
    TArray<FUnifiedPoint> UnifiedPoints;
    if (C.Publication == ERGLUnifiedPublicationMode::SingleTopic)
    {
        UnifiedPoints.SetNumUninitialized(ResultCount);
        for (int32 Index = 0; Index < ResultCount; ++Index)
        {
            UnifiedPoints[Index].Position = ResultPositions[Index];
            UnifiedPoints[Index].Intensity = ResultIntensities[Index];
            UnifiedPoints[Index].Distance=ResultDistances[Index];UnifiedPoints[Index].RayIndex=ResultRayIndices[Index];
        }
    }
    if (C.Publication == ERGLUnifiedPublicationMode::SingleTopic &&
        !PublishUnifiedResult(UnifiedPoints,C.Topic,C.bDetailedTiming?&Result.Timing.PublishGpuSpanMs:nullptr))
    {
        Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
        return Result;
    }
    if (C.Publication == ERGLUnifiedPublicationMode::SingleTopic)
    {
        Result.PublishedPointCount = ResultPositions.Num();
    }
    const bool bBatchSensorPublish = C.Publication == ERGLUnifiedPublicationMode::PerSensorTopics && C.bDivergenceCPU &&
        C.DivergenceMethod == ERGLDivergenceMethod::MeshGuided && Work.Sensors.Num() > 1 &&
        RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EPass::BatchPublisherWait);
    const rgl_field_t CompletionField = bBatchSensorPublish && !Work.DivergenceRays.IsEmpty() &&
        Work.DivergenceRays[0].Settings.MeshPath == EMeshGuidedPath::FrustumMask &&
        RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EPass::IntensityPublisherCompletion)
        ? RGL_FIELD_INTENSITY_F32 : RGL_FIELD_XYZ_VEC3_F32;
    struct FPendingPublication
    {
        TArray<FUnifiedPoint> Points;
        rgl_node_t Input = nullptr;
        rgl_node_t Completion = nullptr;
    };
    TArray<FPendingPublication, TInlineAllocator<10>> Publications;
    for (const FSensorWork& Entry : Work.Sensors)
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Result_Demultiplex);
        int32 HitCount = 0;
        TArray<FUnifiedPoint> SensorPoints;
        const uint32 First = static_cast<uint32>(Entry.FirstRayIndex);
        const uint32 End = static_cast<uint32>(Entry.FirstRayIndex + Entry.RayCount);
        for (int32 ResultIndex = 0; ResultIndex < ResultRayIndices.Num(); ++ResultIndex)
        {
            const uint32 RayIndex = ResultRayIndices[ResultIndex];
            if (RayIndex >= First && RayIndex < End)
            {
                ++HitCount;
                FUnifiedPoint& Point = SensorPoints.AddDefaulted_GetRef();
                Point.Position = Entry.bWorldOutput?ResultPositions[ResultIndex]:TransformPoint(Entry.SensorInverse, ResultPositions[ResultIndex]);
                Point.Intensity = ResultIntensities[ResultIndex];
                Point.Distance=ResultDistances[ResultIndex];Point.RayIndex=RayIndex-First;
                if(C.bDiagnostics && C.bDivergenceCPU)
                {auto& Cloud=Result.Clouds.FindOrAdd(Entry.SensorId);const auto& Return=Result.Divergence.Returns[ResultIndex];Cloud.DivergenceSampleIndices.Add(Return.Candidate.Key.SampleIndex);Cloud.ReturnOccurrences.Add(Return.ReturnOccurrence);Cloud.ReturnTypes.Add(Return.ReturnType);}
                if(C.bDiagnostics){auto& Cloud=Result.Clouds.FindOrAdd(Entry.SensorId);Cloud.WorldPoints.Add(ResultPositions[ResultIndex]);Cloud.Distances.Add(ResultDistances[ResultIndex]);Cloud.LocalRayIndices.Add(RayIndex-First);Cloud.Intensities.Add(ResultIntensities[ResultIndex]);Cloud.NativeWorldPoints.Add(NativeSnapshot[ResultIndex]);Cloud.HitpointWorldPoints.Add(HitpointSnapshot[ResultIndex]);Cloud.NativeDistances.Add(NativeDistances[ResultIndex]);}
            }
        }
        if (bBatchSensorPublish && !SensorPoints.IsEmpty())
        {
            auto& Pending = Publications.AddDefaulted_GetRef();
            Pending.Points = MoveTemp(SensorPoints);
            auto& Graph = PublisherGraphs.FindOrAdd(Entry.SensorId);
            if (!PrepareSensorPublisher(Entry, Pending.Points, Graph, CompletionField)) return Result;
            Pending.Input = Graph.InputNode;
            Pending.Completion = Graph.CompletionNode;
        }
        else if (!bBatchSensorPublish && C.Publication == ERGLUnifiedPublicationMode::PerSensorTopics &&
            !PublishSensorResult(Entry, SensorPoints,C.bDetailedTiming?&Result.Timing.PublishGpuSpanMs:nullptr))
        {
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
        Result.HitCounts.Add(Entry.SensorId, HitCount);
        if (C.Publication == ERGLUnifiedPublicationMode::PerSensorTopics)
        {
            Result.PublishedPointCount += HitCount;
        }
    }
    if (!Publications.IsEmpty())
    {
        const double ServiceStart = C.bDetailedTiming ? FPlatformTime::Seconds() : 0;
        int32 SubmittedCount = 0;
        for (const auto& Pending : Publications)
        {
            if (!CheckRGL(rgl_graph_run(Pending.Input), TEXT("unified batched publisher submit"))) break;
            ++SubmittedCount;
        }
        bool bPublishSucceeded = SubmittedCount == Publications.Num();
        // Drain each submitted graph before releasing the scene lock or any point buffers.
        for (int32 Index = 0; Index < SubmittedCount; ++Index)
        {
            int32 Count = 0, ElementSize = 0;
            bPublishSucceeded &= CheckRGL(rgl_graph_get_result_size(Publications[Index].Completion, CompletionField,
                &Count, &ElementSize), TEXT("unified batched publisher completion wait"));
        }
        if (C.bDetailedTiming) Result.Timing.PublishGpuSpanMs += (FPlatformTime::Seconds() - ServiceStart) * 1000;
        if (!bPublishSucceeded) return Result;
    }
    if(C.bDiagnostics && !C.bDivergenceCPU)
    {
        int32 N=0,Bytes=0;if(!CheckRGL(rgl_graph_get_result_size(AllRayYieldNode,RGL_FIELD_RAY_POSE_MAT3x4_F32,&N,&Bytes),TEXT("debug all ray size")) || N!=Work.TotalRayCount){return Result;}
        TArray<rgl_mat3x4f> Poses;Poses.SetNum(N);TArray<uint32> Indices;Indices.SetNum(N);
        if(!CheckRGL(rgl_graph_get_result_data(AllRayYieldNode,RGL_FIELD_RAY_POSE_MAT3x4_F32,Poses.GetData()),TEXT("debug poses")) || !CheckRGL(rgl_graph_get_result_data(AllRayYieldNode,RGL_FIELD_RAY_IDX_U32,Indices.GetData()),TEXT("debug indices"))){return Result;}
        for(const auto& S:Work.Sensors)
        {
            auto& Cloud=Result.Clouds.FindOrAdd(S.SensorId);Cloud.Context=S.Context;Cloud.RayPoses.SetNum(S.RayCount);
            for(int32 J=0;J<N;++J){if(Indices[J]>=(uint32)S.FirstRayIndex && Indices[J]<(uint32)(S.FirstRayIndex+S.RayCount)){Cloud.RayPoses[Indices[J]-S.FirstRayIndex]=Poses[J];}}
        }
    }
    Result.Timing.PublishMs=(FPlatformTime::Seconds()-PublishStart)*1000;
    if(C.bDetailedTiming){Result.Timing.PublishCpuMs=Result.Timing.PublishMs-Result.Timing.PublishGpuSpanMs;}
    if(C.bDiagnostics && C.bDivergenceCPU)
    {for(const auto& S:Work.Sensors){auto& Cloud=Result.Clouds.FindOrAdd(S.SensorId);Cloud.Context=S.Context;Cloud.RayPoses.Append(Result.Divergence.CenterPoses.GetData()+S.FirstRayIndex,S.RayCount);}}
    Result.Timing.ReadySeconds=FPlatformTime::Seconds();Result.Timing.ExecuteMs=(Result.Timing.ReadySeconds-Acquired)*1000;
    Result.Timing.CompletionMs=(Result.Timing.ReadySeconds-Submitted)*1000;Result.Timing.Points=Result.PublishedPointCount;
    Result.bSucceeded = true;
    Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
    return Result;
}

void URGLUnifiedLidarSubsystem::ApplyUnifiedResult(FUnifiedResult&& Result)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Apply_Result);
    check(IsInGameThread());
    for(const auto& Context:Result.Contexts){auto Timing=Result.Timing;Timing.Points=Result.HitCounts.FindRef(Context.SensorId);if(Timing.ReadySeconds==0){Timing.ReadySeconds=FPlatformTime::Seconds();}GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>()->Finish(Context,Result.bSucceeded,Timing);}
    if(bCaptureDiagnostics){LastClouds=MoveTemp(Result.Clouds);}
    if(bUseDivergencePreprocessor){LastDivergence=MoveTemp(Result.Divergence);}
    LastExecutionMilliseconds = Result.ExecutionMilliseconds;
    LastTotalRayCount = Result.TotalRayCount;
    LastPublishedPointCount = Result.PublishedPointCount;
    for (const FRGLUnifiedSensorRegistration& Entry : Registry)
    {
        if (const int32* HitCount = Result.HitCounts.Find(Entry.SensorId))
        {
            Entry.Sensor->HandleUnifiedScanResult(*HitCount);
        }
    }
}

bool URGLUnifiedLidarSubsystem::ConsumePendingScan(const bool bWait)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Consume_Async_Result);
    if (!PendingScan.IsValid() || (!bWait && !PendingScan.IsReady()))
    {
        return true;
    }
    FUnifiedResult Result = PendingScan.Get();
    PendingScan = TFuture<FUnifiedResult>();
    const bool bSucceeded = Result.bSucceeded;
    ApplyUnifiedResult(MoveTemp(Result));
    return bSucceeded;
}

bool URGLUnifiedLidarSubsystem::PublishSensorResult(
    const FSensorWork& Entry, const TArray<FUnifiedPoint>& Points,double* GpuSpanMs)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Publish_Per_Sensor);
    if (Points.IsEmpty())
    {
        return true;
    }
    FSensorPublisherGraph& Graph = PublisherGraphs.FindOrAdd(Entry.SensorId);
    if (!PrepareSensorPublisher(Entry, Points, Graph)) return false;
    const double GpuBegin=GpuSpanMs?FPlatformTime::Seconds():0;
    if (!CheckRGL(rgl_graph_run(Graph.InputNode), TEXT("unified publisher graph run")))
    {
        return false;
    }
    int32 Count = 0;
    int32 ElementSize = 0;
    const bool Ok=CheckRGL(rgl_graph_get_result_size(Graph.CompletionNode, RGL_FIELD_XYZ_VEC3_F32,
        &Count, &ElementSize), TEXT("unified publisher completion wait"));
    if(GpuSpanMs){*GpuSpanMs+=(FPlatformTime::Seconds()-GpuBegin)*1000;}return Ok;
}

bool URGLUnifiedLidarSubsystem::PrepareSensorPublisher(
    const FSensorWork& Entry, const TArray<FUnifiedPoint>& Points, FSensorPublisherGraph& Graph, rgl_field_t CompletionField)
{
    const rgl_field_t Fields[] = {RGL_FIELD_XYZ_VEC3_F32, RGL_FIELD_INTENSITY_F32,RGL_FIELD_DISTANCE_F32,RGL_FIELD_RAY_IDX_U32};
    if (!CheckRGL(rgl_node_points_from_array(&Graph.InputNode, Points.GetData(), Points.Num(),
            Fields, UE_ARRAY_COUNT(Fields)), TEXT("unified publisher input")))
    {
        return false;
    }
    if (Graph.PublisherNode == nullptr)
    {
        // Completion only needs a fence. An intensity-only Yield avoids RGL's XYZ host prefetch.
        const bool bIntensityOnly = CompletionField == RGL_FIELD_INTENSITY_F32;
        const FTCHARToUTF8 TopicUtf8(*Entry.TopicName);
        const FTCHARToUTF8 FrameUtf8(*Entry.FrameId);
        if (!CheckRGL(rgl_node_points_format(&Graph.FormatNode, Fields, UE_ARRAY_COUNT(Fields)),
                TEXT("unified publisher format")) ||
            !CheckRGL(rgl_node_points_ros2_publish_with_qos(&Graph.PublisherNode,
                TopicUtf8.Get(), FrameUtf8.Get(), QOS_POLICY_RELIABILITY_BEST_EFFORT,
                QOS_POLICY_DURABILITY_VOLATILE, QOS_POLICY_HISTORY_KEEP_LAST, 5),
                TEXT("unified ROS2 publisher")) ||
            !CheckRGL(rgl_node_points_yield(&Graph.CompletionNode, bIntensityOnly ? &CompletionField : Fields,
                bIntensityOnly ? 1 : UE_ARRAY_COUNT(Fields)),
                TEXT("unified publisher completion")) ||
            !CheckRGL(rgl_graph_node_add_child(Graph.InputNode, Graph.FormatNode),
                TEXT("unified input -> format")) ||
            !CheckRGL(rgl_graph_node_add_child(Graph.FormatNode, Graph.PublisherNode),
                TEXT("unified format -> publisher")) ||
            !CheckRGL(rgl_graph_node_add_child(Graph.PublisherNode, Graph.CompletionNode),
                TEXT("unified publisher -> completion")))
        {
            DestroyPublisherGraph(Graph);
            return false;
        }
    }
    return true;
}

bool URGLUnifiedLidarSubsystem::PublishUnifiedResult(const TArray<FUnifiedPoint>& Points,const FString& Topic,double* GpuSpanMs)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Publish_Single_Topic);
    if (Points.IsEmpty())
    {
        return true;
    }
    const rgl_field_t Fields[] = {RGL_FIELD_XYZ_VEC3_F32, RGL_FIELD_INTENSITY_F32,RGL_FIELD_DISTANCE_F32,RGL_FIELD_RAY_IDX_U32};
    if (!CheckRGL(rgl_node_points_from_array(&UnifiedPublisherGraph.InputNode, Points.GetData(), Points.Num(),
            Fields, UE_ARRAY_COUNT(Fields)), TEXT("unified single-topic publisher input")))
    {
        return false;
    }
    if (UnifiedPublisherGraph.PublisherNode == nullptr)
    {
        const FTCHARToUTF8 TopicUtf8(*Topic);
        // Combined rays are traced in the RGL world coordinate system. Keep the
        // published cloud in that coordinate system and identify it as map.
        const FTCHARToUTF8 FrameUtf8(TEXT("map"));
        if (!CheckRGL(rgl_node_points_format(&UnifiedPublisherGraph.FormatNode, Fields, UE_ARRAY_COUNT(Fields)),
                TEXT("unified single-topic publisher format")) ||
            !CheckRGL(rgl_node_points_ros2_publish_with_qos(&UnifiedPublisherGraph.PublisherNode,
                TopicUtf8.Get(), FrameUtf8.Get(), QOS_POLICY_RELIABILITY_BEST_EFFORT,
                QOS_POLICY_DURABILITY_VOLATILE, QOS_POLICY_HISTORY_KEEP_LAST, 5),
                TEXT("unified single-topic ROS2 publisher")) ||
            !CheckRGL(rgl_node_points_yield(&UnifiedPublisherGraph.CompletionNode, Fields, UE_ARRAY_COUNT(Fields)),
                TEXT("unified single-topic publisher completion")) ||
            !CheckRGL(rgl_graph_node_add_child(UnifiedPublisherGraph.InputNode, UnifiedPublisherGraph.FormatNode),
                TEXT("unified single-topic input -> format")) ||
            !CheckRGL(rgl_graph_node_add_child(UnifiedPublisherGraph.FormatNode, UnifiedPublisherGraph.PublisherNode),
                TEXT("unified single-topic format -> publisher")) ||
            !CheckRGL(rgl_graph_node_add_child(UnifiedPublisherGraph.PublisherNode, UnifiedPublisherGraph.CompletionNode),
                TEXT("unified single-topic publisher -> completion")))
        {
            return false;
        }
    }
    const double GpuBegin=GpuSpanMs?FPlatformTime::Seconds():0;
    if (!CheckRGL(rgl_graph_run(UnifiedPublisherGraph.InputNode), TEXT("unified single-topic publisher graph run")))
    {
        return false;
    }
    int32 Count = 0;
    int32 ElementSize = 0;
    const bool Ok=CheckRGL(rgl_graph_get_result_size(UnifiedPublisherGraph.CompletionNode, RGL_FIELD_XYZ_VEC3_F32,
        &Count, &ElementSize), TEXT("unified single-topic publisher completion wait"));
    if(GpuSpanMs){*GpuSpanMs+=(FPlatformTime::Seconds()-GpuBegin)*1000;}return Ok;
}

void URGLUnifiedLidarSubsystem::DestroyPublisherGraph(FSensorPublisherGraph& Graph)
{
    for (const auto Node : {Graph.InputNode, Graph.FormatNode, Graph.PublisherNode, Graph.CompletionNode})
    {
        bool bAlive = false;
        if (Node && rgl_node_is_alive(Node, &bAlive) == RGL_SUCCESS && bAlive) rgl_graph_destroy(Node);
    }
    Graph.InputNode = Graph.FormatNode = Graph.PublisherNode = Graph.CompletionNode = nullptr;
}

void URGLUnifiedLidarSubsystem::DestroyGraph()
{
    FScopeLock NativeLock(&RGLNativeMutex());
    for (TPair<int32, FSensorPublisherGraph>& Pair : PublisherGraphs)
    {
        DestroyPublisherGraph(Pair.Value);
    }
    PublisherGraphs.Reset();
    DestroyPublisherGraph(UnifiedPublisherGraph);
    if (RaysNode != nullptr)
    {
        rgl_graph_destroy(RaysNode);
    }
    RaysNode = RingNode = RangeNode = HorizontalAngularNoiseNode = VerticalAngularNoiseNode = nullptr;
    RaytraceNode = CompactNode = DistanceNoiseNode = YieldNode = nullptr;
    AllRayYieldNode=nullptr;ResultDistances.Reset();
    ResultPositions.Reset();
    ResultRayIndices.Reset();
    ResultIntensities.Reset();
}

bool URGLUnifiedLidarSubsystem::CheckRGL(const rgl_status_t Status, const TCHAR* Operation)
{
    if (Status == RGL_SUCCESS)
    {
        return true;
    }
    const char* Error = nullptr;
    rgl_get_last_error_string(&Error);
    UE_LOG(LogRGLUnifiedLidar, Error, TEXT("%s failed: %s"), Operation,
        Error != nullptr ? UTF8_TO_TCHAR(Error) : TEXT("unknown RGL error"));
    return false;
}

void URGLUnifiedLidarSubsystem::SetCaptureDiagnostics(bool Enabled)
{check(IsInGameThread());ConsumePendingScan(true);DestroyGraph();bCaptureDiagnostics=Enabled;}
void URGLUnifiedLidarSubsystem::CaptureNowForTest()
{bForceCapture=true;TimeUntilNextScan=0;Tick(0);bForceCapture=false;}
void URGLUnifiedLidarSubsystem::ReloadSettings()
{
    check(IsInGameThread());ConsumePendingScan(true);DestroyGraph();
    const URGLUnifiedLidarSettings* Settings = GetDefault<URGLUnifiedLidarSettings>();
    SubsystemExecutionMode = Settings->ExecutionMode;
    PublicationMode = Settings->bPublishPerSensorTopics ?
        ERGLUnifiedPublicationMode::PerSensorTopics : ERGLUnifiedPublicationMode::SingleTopic;
    UnifiedTopicName = Settings->UnifiedTopicName;
    ScanRateOverrideHz = Settings->ScanRateOverrideHz;
    bEnableNoise = Settings->bEnableNoise;
    AngularNoiseMeanDegrees = Settings->AngularNoiseMeanDegrees;
    HorizontalAngularNoiseStdDevDegrees = Settings->HorizontalAngularNoiseStdDevDegrees;
    VerticalAngularNoiseStdDevDegrees = Settings->VerticalAngularNoiseStdDevDegrees;
    DistanceNoiseMeanMeters = Settings->DistanceNoiseMeanMeters;
    DistanceNoiseStdDevBaseMeters = Settings->DistanceNoiseStdDevBaseMeters;
    DistanceNoiseStdDevRisePerMeter = Settings->DistanceNoiseStdDevRisePerMeter;
    HorizontalBeamDivergenceDegrees = Settings->HorizontalBeamDivergenceDegrees;
    bUseDivergencePreprocessor=Settings->bUseDivergencePreprocessor;
    DivergenceMethod=static_cast<ERGLDivergenceMethod>(FMath::Clamp(Settings->DivergenceMethod,0,3));
    bDivergenceNativeCenterAxisOutput=Settings->bDivergenceNativeCenterAxisOutput;
    VerticalBeamDivergenceDegrees = Settings->VerticalBeamDivergenceDegrees;
    ReturnMode = Settings->ReturnMode;
    DefaultIntensity = Settings->DefaultIntensity;
    ReflectivityAlpha = Settings->ReflectivityAlpha;
}
