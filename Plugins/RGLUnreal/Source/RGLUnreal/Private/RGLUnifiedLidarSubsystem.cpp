#include "RGLUnifiedLidarSubsystem.h"

#include "Async/Async.h"
#include "HAL/PlatformTime.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "RGLCoordinateConverter.h"
#include "RGLidarSensorComponent.h"
#include "RGLUnrealModule.h"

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
    Super::Initialize(Collection);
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
    VerticalBeamDivergenceDegrees = Settings->VerticalBeamDivergenceDegrees;
    ReturnMode = Settings->ReturnMode;
    DefaultIntensity = Settings->DefaultIntensity;
    ReflectivityAlpha = Settings->ReflectivityAlpha;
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
        if (PendingScan.IsValid())
        {
            // Match independent asynchronous sensors: queue depth is one and a
            // scheduled request is discarded while its RGL graph is still active.
            ++DroppedAsyncScanCount;
            ScheduleNextCapture();
            return;
        }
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
    Entry.SensorId = NextSensorId++;
    Entry.Sensor = Sensor;
    Entry.TopicName = Sensor->GetResolvedTopicName();
    // Per-sensor Unified clouds are transformed back into their sensor-local
    // coordinates and intentionally use the same fixed frame as individual LiDAR output.
    Entry.FrameId = TEXT("lidar");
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
        DestroyPublisherGraph(*PublisherGraph);
        PublisherGraphs.Remove(SensorId);
    }
}

URGLUnifiedLidarSubsystem::FUnifiedWork URGLUnifiedLidarSubsystem::PrepareUnifiedWork()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Prepare_Work);
    check(IsInGameThread());
    FUnifiedWork Work;
    Work.SceneTime = GetWorld() != nullptr ?
        static_cast<uint64>(GetWorld()->GetTimeSeconds() * 1000000000.0) : 0;
    // A Unified graph owns world-space rays for every registered sensor. Rebuild
    // the capture snapshot every cycle so actor/component motion that occurs in
    // game is reflected exactly like the per-sensor execution path.
    for (FRGLUnifiedSensorRegistration& Entry : Registry)
    {
        URGLidarSensorComponent* Sensor = Entry.Sensor;
        Entry.FirstRayIndex = Work.Rays.Num();
        TArray<float> HorizontalAngles;
        TArray<float> Elevations;
        Sensor->BuildHorizontalAnglesDegrees(HorizontalAngles);
        Sensor->BuildVerticalAnglesDegrees(Elevations);
        const FTransform ComponentTransform = Sensor->GetComponentTransform();
        const rgl_mat3x4f SensorPose = FRGLCoordinateConverter::Transform(ComponentTransform);
        for (int32 Ring = 0; Ring < Elevations.Num(); ++Ring)
        {
            for (const float AzimuthDegrees : HorizontalAngles)
            {
                const float Azimuth = FMath::DegreesToRadians(AzimuthDegrees);
                Work.Rays.Add(MultiplyAffine(SensorPose,
                    MakeLocalRay(Azimuth, FMath::DegreesToRadians(Elevations[Ring]))));
                Work.RingIds.Add(Ring);
                Work.Ranges.Add({{FMath::Max(0.0f, Sensor->MinimumRangeMeters),
                    FMath::Max(Sensor->MinimumRangeMeters, Sensor->MaximumRangeMeters)}});
            }
        }
        Entry.RayCount = Work.Rays.Num() - Entry.FirstRayIndex;
    }

    for (const FRGLUnifiedSensorRegistration& Entry : Registry)
    {
        FSensorWork& SensorWork = Work.Sensors.AddDefaulted_GetRef();
        SensorWork.SensorId = Entry.SensorId;
        SensorWork.FirstRayIndex = Entry.FirstRayIndex;
        SensorWork.RayCount = Entry.RayCount;
        SensorWork.SensorInverse = FRGLCoordinateConverter::Transform(
            Entry.Sensor->GetComponentTransform().Inverse());
        SensorWork.TopicName = Entry.TopicName;
        SensorWork.FrameId = Entry.FrameId;
        Work.TotalRayCount += Entry.RayCount;
    }
    return Work;
}

URGLUnifiedLidarSubsystem::FUnifiedResult URGLUnifiedLidarSubsystem::ExecuteUnifiedWork(FUnifiedWork Work)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Scan_Total);
    const double StartSeconds = FPlatformTime::Seconds();
    FUnifiedResult Result;
    const float AngularNoiseMean = bEnableNoise ? FMath::DegreesToRadians(AngularNoiseMeanDegrees) : 0.0f;
    const float HorizontalAngularNoiseStdDev = bEnableNoise ?
        FMath::DegreesToRadians(FMath::Max(0.0f, HorizontalAngularNoiseStdDevDegrees)) : 0.0f;
    const float VerticalAngularNoiseStdDev = bEnableNoise ?
        FMath::DegreesToRadians(FMath::Max(0.0f, VerticalAngularNoiseStdDevDegrees)) : 0.0f;
    const float DistanceNoiseMean = bEnableNoise ? DistanceNoiseMeanMeters : 0.0f;
    const float DistanceNoiseStdDevBase = bEnableNoise ? FMath::Max(0.0f, DistanceNoiseStdDevBaseMeters) : 0.0f;
    const float DistanceNoiseStdDevRise = bEnableNoise ? FMath::Max(0.0f, DistanceNoiseStdDevRisePerMeter) : 0.0f;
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
        RGL_FIELD_XYZ_VEC3_F32, RGL_FIELD_RAY_IDX_U32, RGL_FIELD_INTENSITY_F32};
    if (RaytraceNode == nullptr)
    {
        if (RGLLidarReturnMode::IsDual(ReturnMode) &&
            HorizontalBeamDivergenceDegrees <= 0.0f && VerticalBeamDivergenceDegrees <= 0.0f)
        {
            UE_LOG(LogRGLUnifiedLidar, Error,
                TEXT("Unified dual return mode requires non-zero beam divergence"));
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
        if (!CheckRGL(rgl_node_raytrace(&RaytraceNode, nullptr), TEXT("unified raytrace")) ||
            !CheckRGL(rgl_node_raytrace_configure_beam_divergence(RaytraceNode,
                FMath::DegreesToRadians(FMath::Max(0.0f, HorizontalBeamDivergenceDegrees)),
                FMath::DegreesToRadians(FMath::Max(0.0f, VerticalBeamDivergenceDegrees))),
                TEXT("unified beam divergence")) ||
            !CheckRGL(rgl_node_raytrace_configure_default_intensity(RaytraceNode,
                FMath::Max(0.0f, DefaultIntensity)), TEXT("unified default intensity")) ||
            !CheckRGL(rgl_node_raytrace_configure_reflectivity_alpha(RaytraceNode,
                FMath::Max(0.0f, ReflectivityAlpha)), TEXT("unified reflectivity alpha")) ||
            !CheckRGL(rgl_node_raytrace_configure_return_mode(RaytraceNode,
                RGLLidarReturnMode::ToNative(ReturnMode)), TEXT("unified return mode")) ||
            !CheckRGL(rgl_node_points_compact_by_field(&CompactNode, RGL_FIELD_IS_HIT_I32), TEXT("unified compact")) ||
            !CheckRGL(rgl_node_points_yield(&YieldNode, Fields, UE_ARRAY_COUNT(Fields)), TEXT("unified yield")) ||
            !CheckRGL(rgl_graph_node_add_child(RaysNode, RingNode), TEXT("unified rays -> rings")) ||
            !CheckRGL(rgl_graph_node_add_child(RingNode, RangeNode), TEXT("unified rings -> ranges")) ||
            !CheckRGL(rgl_graph_node_add_child(RangeNode, HorizontalAngularNoiseNode), TEXT("unified ranges -> horizontal noise")) ||
            !CheckRGL(rgl_graph_node_add_child(HorizontalAngularNoiseNode, VerticalAngularNoiseNode), TEXT("unified horizontal -> vertical noise")) ||
            !CheckRGL(rgl_graph_node_add_child(VerticalAngularNoiseNode, RaytraceNode), TEXT("unified vertical noise -> raytrace")) ||
            !CheckRGL(rgl_graph_node_add_child(RaytraceNode, CompactNode), TEXT("unified raytrace -> compact")) ||
            !CheckRGL(rgl_graph_node_add_child(CompactNode, DistanceNoiseNode), TEXT("unified compact -> distance noise")) ||
            !CheckRGL(rgl_graph_node_add_child(DistanceNoiseNode, YieldNode), TEXT("unified distance noise -> yield")))
        {
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
    }
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_RGL_Run);
        if (!CheckRGL(rgl_scene_set_time(nullptr, Work.SceneTime), TEXT("unified scene time")) ||
            !CheckRGL(rgl_graph_run(RaysNode), TEXT("unified graph run")))
        {
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
    }
    int32 ResultCount = 0;
    int32 ElementSize = 0;
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Result_Wait_And_Collection);
        if (!CheckRGL(rgl_graph_get_result_size(YieldNode, RGL_FIELD_XYZ_VEC3_F32, &ResultCount, &ElementSize),
                TEXT("unified result size")))
        {
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
        ResultPositions.SetNumUninitialized(ResultCount);
        ResultRayIndices.SetNumUninitialized(ResultCount);
        ResultIntensities.SetNumUninitialized(ResultCount);
        if (ResultCount > 0 &&
            (!CheckRGL(rgl_graph_get_result_data(YieldNode, RGL_FIELD_XYZ_VEC3_F32, ResultPositions.GetData()), TEXT("unified xyz")) ||
             !CheckRGL(rgl_graph_get_result_data(YieldNode, RGL_FIELD_RAY_IDX_U32, ResultRayIndices.GetData()), TEXT("unified ray indices")) ||
             !CheckRGL(rgl_graph_get_result_data(YieldNode, RGL_FIELD_INTENSITY_F32, ResultIntensities.GetData()), TEXT("unified intensity"))))
        {
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
    }
    TArray<FUnifiedPoint> UnifiedPoints;
    if (PublicationMode == ERGLUnifiedPublicationMode::SingleTopic)
    {
        UnifiedPoints.SetNumUninitialized(ResultCount);
        for (int32 Index = 0; Index < ResultCount; ++Index)
        {
            UnifiedPoints[Index].Position = ResultPositions[Index];
            UnifiedPoints[Index].Intensity = ResultIntensities[Index];
        }
    }
    if (PublicationMode == ERGLUnifiedPublicationMode::SingleTopic &&
        !PublishUnifiedResult(UnifiedPoints))
    {
        Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
        return Result;
    }
    if (PublicationMode == ERGLUnifiedPublicationMode::SingleTopic)
    {
        Result.PublishedPointCount = ResultPositions.Num();
    }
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
                Point.Position = TransformPoint(Entry.SensorInverse, ResultPositions[ResultIndex]);
                Point.Intensity = ResultIntensities[ResultIndex];
            }
        }
        if (PublicationMode == ERGLUnifiedPublicationMode::PerSensorTopics &&
            !PublishSensorResult(Entry, SensorPoints))
        {
            Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
            return Result;
        }
        Result.HitCounts.Add(Entry.SensorId, HitCount);
        if (PublicationMode == ERGLUnifiedPublicationMode::PerSensorTopics)
        {
            Result.PublishedPointCount += SensorPoints.Num();
        }
    }
    Result.bSucceeded = true;
    Result.ExecutionMilliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
    return Result;
}

void URGLUnifiedLidarSubsystem::ApplyUnifiedResult(FUnifiedResult&& Result)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Apply_Result);
    check(IsInGameThread());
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
    const FSensorWork& Entry, const TArray<FUnifiedPoint>& Points)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Publish_Per_Sensor);
    if (Points.IsEmpty())
    {
        return true;
    }
    FSensorPublisherGraph& Graph = PublisherGraphs.FindOrAdd(Entry.SensorId);
    const rgl_field_t Fields[] = {RGL_FIELD_XYZ_VEC3_F32, RGL_FIELD_INTENSITY_F32};
    if (!CheckRGL(rgl_node_points_from_array(&Graph.InputNode, Points.GetData(), Points.Num(),
            Fields, UE_ARRAY_COUNT(Fields)), TEXT("unified publisher input")))
    {
        return false;
    }
    if (Graph.PublisherNode == nullptr)
    {
        const FTCHARToUTF8 TopicUtf8(*Entry.TopicName);
        const FTCHARToUTF8 FrameUtf8(*Entry.FrameId);
        if (!CheckRGL(rgl_node_points_format(&Graph.FormatNode, Fields, UE_ARRAY_COUNT(Fields)),
                TEXT("unified publisher format")) ||
            !CheckRGL(rgl_node_points_ros2_publish_with_qos(&Graph.PublisherNode,
                TopicUtf8.Get(), FrameUtf8.Get(), QOS_POLICY_RELIABILITY_BEST_EFFORT,
                QOS_POLICY_DURABILITY_VOLATILE, QOS_POLICY_HISTORY_KEEP_LAST, 5),
                TEXT("unified ROS2 publisher")) ||
            !CheckRGL(rgl_node_points_yield(&Graph.CompletionNode, Fields, UE_ARRAY_COUNT(Fields)),
                TEXT("unified publisher completion")) ||
            !CheckRGL(rgl_graph_node_add_child(Graph.InputNode, Graph.FormatNode),
                TEXT("unified input -> format")) ||
            !CheckRGL(rgl_graph_node_add_child(Graph.FormatNode, Graph.PublisherNode),
                TEXT("unified format -> publisher")) ||
            !CheckRGL(rgl_graph_node_add_child(Graph.PublisherNode, Graph.CompletionNode),
                TEXT("unified publisher -> completion")))
        {
            return false;
        }
    }
    if (!CheckRGL(rgl_graph_run(Graph.InputNode), TEXT("unified publisher graph run")))
    {
        return false;
    }
    int32 Count = 0;
    int32 ElementSize = 0;
    return CheckRGL(rgl_graph_get_result_size(Graph.CompletionNode, RGL_FIELD_XYZ_VEC3_F32,
        &Count, &ElementSize), TEXT("unified publisher completion wait"));
}

bool URGLUnifiedLidarSubsystem::PublishUnifiedResult(const TArray<FUnifiedPoint>& Points)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Unified_Publish_Single_Topic);
    if (Points.IsEmpty())
    {
        return true;
    }
    const rgl_field_t Fields[] = {RGL_FIELD_XYZ_VEC3_F32, RGL_FIELD_INTENSITY_F32};
    if (!CheckRGL(rgl_node_points_from_array(&UnifiedPublisherGraph.InputNode, Points.GetData(), Points.Num(),
            Fields, UE_ARRAY_COUNT(Fields)), TEXT("unified single-topic publisher input")))
    {
        return false;
    }
    if (UnifiedPublisherGraph.PublisherNode == nullptr)
    {
        const FTCHARToUTF8 TopicUtf8(*UnifiedTopicName);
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
    if (!CheckRGL(rgl_graph_run(UnifiedPublisherGraph.InputNode), TEXT("unified single-topic publisher graph run")))
    {
        return false;
    }
    int32 Count = 0;
    int32 ElementSize = 0;
    return CheckRGL(rgl_graph_get_result_size(UnifiedPublisherGraph.CompletionNode, RGL_FIELD_XYZ_VEC3_F32,
        &Count, &ElementSize), TEXT("unified single-topic publisher completion wait"));
}

void URGLUnifiedLidarSubsystem::DestroyPublisherGraph(FSensorPublisherGraph& Graph)
{
    if (Graph.InputNode != nullptr)
    {
        rgl_graph_destroy(Graph.InputNode);
    }
    Graph.InputNode = Graph.FormatNode = Graph.PublisherNode = Graph.CompletionNode = nullptr;
}

void URGLUnifiedLidarSubsystem::DestroyGraph()
{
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
