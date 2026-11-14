#include "RGLidarSensorComponent.h"

#include "RGLCoordinateConverter.h"
#include "RGLSensorManagerSubsystem.h"
#include "RGLUnrealModule.h"
#include "RGLUnifiedLidarSubsystem.h"
#include "Async/Async.h"
#include "HAL/CriticalSection.h"
#include "HAL/PlatformTime.h"
#include "Misc/ScopeLock.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

DEFINE_LOG_CATEGORY_STATIC(LogRGLidarSensor, Log, All);

namespace
{
// RGL's default scene is process-global. Keep per-sensor worker jobs serialized until
// the integrated subsystem owns scene time and graph scheduling in stage two.


FString MakeRosNameToken(const FString& Source)
{
    FString Token;
    Token.Reserve(Source.Len() + 7);
    for (const TCHAR Character : Source)
    {
        const bool bAsciiLetter = (Character >= TEXT('A') && Character <= TEXT('Z')) ||
            (Character >= TEXT('a') && Character <= TEXT('z'));
        const bool bAsciiDigit = Character >= TEXT('0') && Character <= TEXT('9');
        Token.AppendChar(bAsciiLetter || bAsciiDigit || Character == TEXT('_') ? Character : TEXT('_'));
    }

    if (Token.IsEmpty())
    {
        Token = TEXT("sensor");
    }
    else if (Token[0] >= TEXT('0') && Token[0] <= TEXT('9'))
    {
        Token = TEXT("sensor_") + Token;
    }
    return Token;
}

rgl_mat3x4f MakeRayPose(const float AzimuthRadians, const float ElevationRadians)
{
    // RGL rays travel along their local +Z axis. Unreal +Y is negated when converted to RGL.
    const FVector3f Direction(
        FMath::Cos(ElevationRadians) * FMath::Cos(AzimuthRadians),
        -FMath::Cos(ElevationRadians) * FMath::Sin(AzimuthRadians),
        FMath::Sin(ElevationRadians));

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

void BuildFieldOfViewAngles(const float FieldOfViewDegrees, const float ResolutionDegrees,
    const float MaximumFieldOfViewDegrees, TArray<float>& OutAngles)
{
    OutAngles.Reset();
    const float FieldOfView = FMath::Clamp(FieldOfViewDegrees, 0.1f, MaximumFieldOfViewDegrees);
    const float Resolution = FMath::Clamp(ResolutionDegrees, 0.1f, 360.0f);
    const int32 Count = FMath::Max(1, FMath::CeilToInt(FieldOfView / Resolution));
    const float FirstAngle = -0.5f * static_cast<float>(Count - 1) * Resolution;
    OutAngles.Reserve(Count);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        OutAngles.Add(FirstAngle + Index * Resolution);
    }
}
}

URGLidarSensorComponent::URGLidarSensorComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = true;
}

void URGLidarSensorComponent::BuildHorizontalAnglesDegrees(TArray<float>& OutAngles) const
{
    BuildFieldOfViewAngles(HorizontalFieldOfViewDegrees, HorizontalResolutionDegrees,
        360.0f, OutAngles);
}

void URGLidarSensorComponent::BuildVerticalAnglesDegrees(TArray<float>& OutAngles) const
{
    BuildFieldOfViewAngles(VerticalFieldOfViewDegrees, VerticalResolutionDegrees,
        180.0f, OutAngles);
}

void URGLidarSensorComponent::BeginPlay()
{
    Super::BeginPlay();
    EnsureStableSensorId();
    ManagedSensorId=GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>()->RegisterSensor(this);
    if (bAutoStart)
    {
        StartSensor();
    }
}

void URGLidarSensorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopSensor();
    if(GetWorld()){GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>()->UnregisterSensor(this);}
    Super::EndPlay(EndPlayReason);
}

void URGLidarSensorComponent::TickComponent(
    const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (!bSensorRunning)
    {
        return;
    }
    if(ExecutionMode!=RunningExecutionMode){const auto Next=ExecutionMode;ExecutionMode=RunningExecutionMode;StopSensor();ExecutionMode=Next;StartSensor();}
    if (ExecutionMode == ERGLSensorExecutionMode::Unified)
    {
        return;
    }

    if (!ConsumeAsyncScan(false))
    {
        UE_LOG(LogRGLidarSensor, Error, TEXT("Asynchronous LiDAR scan failed; stopping sensor %s"), *GetPathName());
        StopSensor();
        return;
    }

    if(!bAutomaticCaptureScheduling){return;}
    TimeUntilNextScan -= DeltaTime;
    if (TimeUntilNextScan <= 0.0f)
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Sensor_ScheduledScan);
        if (!RunScan())
        {
            UE_LOG(LogRGLidarSensor, Error, TEXT("LiDAR scan failed; stopping sensor %s"), *GetPathName());
            StopSensor();
            return;
        }
        TimeUntilNextScan = 1.0f / FMath::Max(ScanRateHz, 0.1f);
    }
}

bool URGLidarSensorComponent::StartSensor()
{
    if (bSensorRunning)
    {
        return true;
    }
    if (!FRGLUnrealModule::Get().EnsureNativeLibraryLoaded())
    {
        UE_LOG(LogRGLidarSensor, Error, TEXT("Cannot start %s: RGL native library is not loaded"), *GetPathName());
        return false;
    }
    UWorld* World = GetWorld();
    if (!World) return false;
    EnsureStableSensorId();
    ManagedSensorId=World->GetSubsystem<URGLSensorManagerSubsystem>()->RegisterSensor(this);
    if(ManagedSensorId==INDEX_NONE){return false;}
    RunningExecutionMode=ExecutionMode;
    BuildRuntimePattern(RuntimePattern);
    if(bCaptureDiagnostics && RGLLidarReturnMode::IsDual(ReturnMode)){return false;}
    ResolvedTopicName = ResolveTopicName();
    DroppedAsyncScanCount = 0;
    if (ExecutionMode == ERGLSensorExecutionMode::Unified)
    {
        URGLUnifiedLidarSubsystem* UnifiedSubsystem = GetWorld() != nullptr ?
            GetWorld()->GetSubsystem<URGLUnifiedLidarSubsystem>() : nullptr;
        if (UnifiedSubsystem == nullptr || !UnifiedSubsystem->RegisterSensor(this))
        {
            UE_LOG(LogRGLidarSensor, Error, TEXT("Cannot register Unified sensor %s"), *GetPathName());
            return false;
        }
        bSensorRunning = true;
        TimeUntilNextScan = 0.0f;
        UE_LOG(LogRGLidarSensor, Display, TEXT("LiDAR STARTED in Unified mode component=%s topic=%s"),
            *GetPathName(), *ResolvedTopicName);
        return true;
    }

    if (RGLLidarReturnMode::IsDual(ReturnMode) &&
        (!bEnableDivergence || (HorizontalBeamDivergenceDegrees <= 0.0f && VerticalBeamDivergenceDegrees <= 0.0f)))
    {
        UE_LOG(LogRGLidarSensor, Error,
            TEXT("Cannot start %s: dual return mode requires non-zero beam divergence"), *GetPathName());
        return false;
    }

    int32 Ros2Available = 0;
    if (!CheckRGL(rgl_get_extension_info(RGL_EXTENSION_ROS2, &Ros2Available), TEXT("rgl_get_extension_info")) ||
        Ros2Available == 0)
    {
        UE_LOG(LogRGLidarSensor, Error, TEXT("Cannot start %s: RGL ROS 2 extension is unavailable"), *GetPathName());
        return false;
    }

    if (!BuildGraph())
    {
        DestroyGraph();
        return false;
    }

    bSensorRunning = true;
    TimeUntilNextScan = 0.0f;
    TArray<float> HorizontalAngles;
    TArray<float> VerticalAngles;
    BuildHorizontalAnglesDegrees(HorizontalAngles);
    BuildVerticalAnglesDegrees(VerticalAngles);
    const int32 VerticalChannelCount = VerticalAngles.Num();
    UE_LOG(LogRGLidarSensor, Display,
        TEXT("LiDAR STARTED component=%s rays=%d hfov=%.3fdeg hres=%.3fdeg vfov=%.3fdeg vres=%.3fdeg vertical_channels=%d range=[%.2f, %.2f]m rate=%.2fHz topic=%s frame=%s noise=%s angular_std=[%.4f, %.4f]deg distance_std=[%.4f + %.6f/m]m beam_divergence=[%.4f, %.4f]deg return_mode=%s intensity=%.2f reflectivity_alpha=%.3f"),
        *GetPathName(), RayCount, HorizontalFieldOfViewDegrees, HorizontalResolutionDegrees,
        VerticalFieldOfViewDegrees, VerticalResolutionDegrees, VerticalChannelCount,
        MinimumRangeMeters, MaximumRangeMeters, ScanRateHz, *ResolvedTopicName, *FrameId,
        bEnableNoise ? TEXT("enabled") : TEXT("disabled"),
        HorizontalAngularNoiseStdDevDegrees, VerticalAngularNoiseStdDevDegrees,
        DistanceNoiseStdDevBaseMeters, DistanceNoiseStdDevRisePerMeter,
        HorizontalBeamDivergenceDegrees, VerticalBeamDivergenceDegrees,
        *UEnum::GetValueAsString(ReturnMode),
        DefaultIntensity, ReflectivityAlpha);
    return true;
}

void URGLidarSensorComponent::StopSensor()
{
    if (bSensorRunning)
    {
        UE_LOG(LogRGLidarSensor, Display, TEXT("LiDAR STOPPED component=%s"), *GetPathName());
    }
    bSensorRunning = false;
    if (RunningExecutionMode == ERGLSensorExecutionMode::Unified)
    {
        if (UWorld* World = GetWorld())
        {
            if (URGLUnifiedLidarSubsystem* UnifiedSubsystem = World->GetSubsystem<URGLUnifiedLidarSubsystem>())
            {
                UnifiedSubsystem->UnregisterSensor(this);
            }
        }
        LastUnifiedPointCount = 0;
        return;
    }
    // The worker owns the native graph until it has collected the terminal Yield.
    // Waiting here prevents EndPlay from destroying handles still in use.
    ConsumeAsyncScan(true);
    DestroyGraph();
}

bool URGLidarSensorComponent::BuildGraph()
{
    DestroyGraph();
    FScopeLock NativeLock(&RGLNativeMutex());
    bGraphDiagnostics=bCaptureDiagnostics;

    ResolvedTopicName = ResolveTopicName();

    TArray<float> HorizontalAngles;
    TArray<float> Elevations;
    BuildHorizontalAnglesDegrees(HorizontalAngles);
    BuildVerticalAnglesDegrees(Elevations);

    BuildRuntimePattern(RuntimePattern);
    TArray<rgl_mat3x4f> Rays;TArray<int32> RingIds;
    for(int32 R=0;R<RuntimePattern.Num();++R){Rays.Add(FRGLRuntimeRays::Pose(RuntimePattern[R]));RingIds.Add(R/HorizontalAngles.Num());}
    NativeLocalRays=Rays;
    RayCount = Rays.Num();

    const rgl_vec2f Range = {{FMath::Max(0.0f, MinimumRangeMeters),
        FMath::Max(MinimumRangeMeters, MaximumRangeMeters)}};
    const rgl_mat3x4f Identity = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}}};
    const rgl_field_t Fields[] = {RGL_FIELD_XYZ_VEC3_F32, RGL_FIELD_INTENSITY_F32, RGL_FIELD_DISTANCE_F32, RGL_FIELD_RAY_IDX_U32};
    const rgl_field_t CompletionFields[] = {RGL_FIELD_XYZ_VEC3_F32};
    const FTCHARToUTF8 TopicUtf8(*ResolvedTopicName);
    const FTCHARToUTF8 FrameUtf8(*FrameId);

    const float AngularNoiseMean = bEnableNoise ? FMath::DegreesToRadians(AngularNoiseMeanDegrees) : 0.0f;
    const float HorizontalAngularNoiseStdDev = bEnableNoise ?
        FMath::DegreesToRadians(FMath::Max(0.0f, HorizontalAngularNoiseStdDevDegrees)) : 0.0f;
    const float VerticalAngularNoiseStdDev = bEnableNoise ?
        FMath::DegreesToRadians(FMath::Max(0.0f, VerticalAngularNoiseStdDevDegrees)) : 0.0f;
    const float DistanceNoiseMean = bEnableNoise ? DistanceNoiseMeanMeters : 0.0f;
    const float DistanceNoiseStdDevBase = bEnableNoise ? FMath::Max(0.0f, DistanceNoiseStdDevBaseMeters) : 0.0f;
    const float DistanceNoiseStdDevRise = bEnableNoise ? FMath::Max(0.0f, DistanceNoiseStdDevRisePerMeter) : 0.0f;

    const rgl_field_t DebugFields[]={RGL_FIELD_XYZ_VEC3_F32,RGL_FIELD_DISTANCE_F32,RGL_FIELD_RAY_IDX_U32,RGL_FIELD_RAY_POSE_MAT3x4_F32,RGL_FIELD_INTENSITY_F32,RGL_FIELD_IS_HIT_I32};
    if(bGraphDiagnostics && (!CheckRGL(rgl_node_points_yield(&DiagnosticYieldNode,DebugFields,6),TEXT("diagnostic hits")) ||
        !CheckRGL(rgl_node_points_yield(&AllRayYieldNode,DebugFields,6),TEXT("diagnostic full rays")))){return false;}
    return CheckRGL(rgl_node_rays_from_mat3x4f(&RaysNode, Rays.GetData(), Rays.Num()), TEXT("rgl_node_rays_from_mat3x4f")) &&
        CheckRGL(rgl_node_rays_set_ring_ids(&RingNode, RingIds.GetData(), RingIds.Num()), TEXT("rgl_node_rays_set_ring_ids")) &&
        CheckRGL(rgl_node_rays_set_range(&RangeNode, &Range, 1), TEXT("rgl_node_rays_set_range")) &&
        CheckRGL(rgl_node_gaussian_noise_angular_ray(&HorizontalAngularNoiseNode, AngularNoiseMean,
            HorizontalAngularNoiseStdDev, RGL_AXIS_Y), TEXT("rgl_node_gaussian_noise_angular_ray(horizontal)")) &&
        CheckRGL(rgl_node_gaussian_noise_angular_ray(&VerticalAngularNoiseNode, AngularNoiseMean,
            VerticalAngularNoiseStdDev, RGL_AXIS_X), TEXT("rgl_node_gaussian_noise_angular_ray(vertical)")) &&
        CheckRGL(rgl_node_rays_transform(&RayTransformNode, &Identity), TEXT("rgl_node_rays_transform")) &&
        CheckRGL(rgl_node_raytrace(&RaytraceNode, nullptr), TEXT("rgl_node_raytrace")) &&
        CheckRGL(rgl_node_raytrace_configure_beam_divergence(RaytraceNode,
            bEnableDivergence?FMath::DegreesToRadians(FMath::Max(0.0f, HorizontalBeamDivergenceDegrees)):0.f,
            bEnableDivergence?FMath::DegreesToRadians(FMath::Max(0.0f, VerticalBeamDivergenceDegrees)):0.f),
            TEXT("rgl_node_raytrace_configure_beam_divergence")) &&
        CheckRGL(rgl_node_raytrace_configure_default_intensity(RaytraceNode,
            FMath::Max(0.0f, DefaultIntensity)), TEXT("rgl_node_raytrace_configure_default_intensity")) &&
        CheckRGL(rgl_node_raytrace_configure_reflectivity_alpha(RaytraceNode,
            FMath::Max(0.0f, ReflectivityAlpha)), TEXT("rgl_node_raytrace_configure_reflectivity_alpha")) &&
        CheckRGL(rgl_node_raytrace_configure_return_mode(RaytraceNode,
            RGLLidarReturnMode::ToNative(ReturnMode)), TEXT("rgl_node_raytrace_configure_return_mode")) &&
        CheckRGL(rgl_node_points_compact_by_field(&CompactNode, RGL_FIELD_IS_HIT_I32), TEXT("rgl_node_points_compact_by_field")) &&
        CheckRGL(rgl_node_gaussian_noise_distance(&DistanceNoiseNode, DistanceNoiseMean,
            DistanceNoiseStdDevBase, DistanceNoiseStdDevRise), TEXT("rgl_node_gaussian_noise_distance")) &&
        CheckRGL(rgl_node_points_transform(&PointTransformNode, &Identity), TEXT("rgl_node_points_transform")) &&
        CheckRGL(rgl_node_points_format(&FormatNode, Fields, UE_ARRAY_COUNT(Fields)), TEXT("rgl_node_points_format")) &&
        CheckRGL(rgl_node_points_ros2_publish_with_qos(&PublisherNode, TopicUtf8.Get(), FrameUtf8.Get(),
            QOS_POLICY_RELIABILITY_BEST_EFFORT, QOS_POLICY_DURABILITY_VOLATILE,
            QOS_POLICY_HISTORY_KEEP_LAST, 5), TEXT("rgl_node_points_ros2_publish_with_qos")) &&
        CheckRGL(rgl_node_points_yield(&CompletionYieldNode, CompletionFields,
            UE_ARRAY_COUNT(CompletionFields)), TEXT("rgl_node_points_yield(completion)")) &&
        CheckRGL(rgl_graph_node_add_child(RaysNode, RingNode), TEXT("rays -> ring ids")) &&
        CheckRGL(rgl_graph_node_add_child(RingNode, RangeNode), TEXT("ring ids -> range")) &&
        CheckRGL(rgl_graph_node_add_child(RangeNode, HorizontalAngularNoiseNode), TEXT("range -> horizontal angular noise")) &&
        CheckRGL(rgl_graph_node_add_child(HorizontalAngularNoiseNode, VerticalAngularNoiseNode), TEXT("horizontal -> vertical angular noise")) &&
        CheckRGL(rgl_graph_node_add_child(VerticalAngularNoiseNode, RayTransformNode), TEXT("vertical angular noise -> ray transform")) &&
        CheckRGL(rgl_graph_node_add_child(RayTransformNode, RaytraceNode), TEXT("ray transform -> raytrace")) &&
        CheckRGL(rgl_graph_node_add_child(RaytraceNode, bGraphDiagnostics?AllRayYieldNode:CompactNode), TEXT("raytrace -> compact")) &&
        (!bGraphDiagnostics || CheckRGL(rgl_graph_node_add_child(AllRayYieldNode,CompactNode),TEXT("all rays -> compact"))) &&
        CheckRGL(rgl_graph_node_add_child(CompactNode, DistanceNoiseNode), TEXT("compact -> distance noise")) &&
        CheckRGL(rgl_graph_node_add_child(DistanceNoiseNode, bGraphDiagnostics?DiagnosticYieldNode:PointTransformNode), TEXT("distance noise -> point transform")) &&
        (!bGraphDiagnostics || CheckRGL(rgl_graph_node_add_child(DiagnosticYieldNode,PointTransformNode),TEXT("diagnostic -> local output"))) &&
        CheckRGL(rgl_graph_node_add_child(PointTransformNode, FormatNode), TEXT("point transform -> format")) &&
        CheckRGL(rgl_graph_node_add_child(FormatNode, PublisherNode), TEXT("format -> ROS 2 publisher")) &&
        CheckRGL(rgl_graph_node_add_child(PublisherNode, CompletionYieldNode), TEXT("ROS 2 publisher -> completion yield"));
}

bool URGLidarSensorComponent::RunScan()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Scan_Total);
    const double GameThreadStartSeconds = FPlatformTime::Seconds();
    auto* Manager=GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>();
    const auto Context=Manager->Request(this,TEXT("I-N"));

    if (ExecutionMode == ERGLSensorExecutionMode::Asynchronous)
    {
        if (PendingScan.IsValid())
        {
            // Drop the new capture while the previous graph still owns this sensor's nodes.
            ++DroppedAsyncScanCount;
            Manager->Drop(Context);
            LastGameThreadScanMilliseconds = (FPlatformTime::Seconds() - GameThreadStartSeconds) * 1000.0;
            return true;
        }
        Manager->Accept(Context);
        const FScanSnapshot Snapshot=CaptureScanSnapshot(Context);
        LastPublicationState = ERGLSensorPublicationState::InProgress;
        LastCompletedPointCount = 0;
        PendingScan = Async(EAsyncExecution::ThreadPool, [this, Snapshot]()
        {
            return ExecuteScan(Snapshot);
        });
        LastGameThreadScanMilliseconds = (FPlatformTime::Seconds() - GameThreadStartSeconds) * 1000.0;
        return true;
    }

    Manager->Accept(Context);
    const FScanSnapshot Snapshot=CaptureScanSnapshot(Context);
    ApplyScanResult(ExecuteScan(Snapshot));
    LastGameThreadScanMilliseconds = (FPlatformTime::Seconds() - GameThreadStartSeconds) * 1000.0;
    return LastPublicationState == ERGLSensorPublicationState::Confirmed;
}

URGLidarSensorComponent::FScanSnapshot URGLidarSensorComponent::CaptureScanSnapshot(const FRGLCaptureContext& Context) const
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Scan_Snapshot);
    const double PrepareStart=FPlatformTime::Seconds();
    const FTransform SensorTransform = GetComponentTransform();
    FScanSnapshot Snapshot; Snapshot.Context=Context;
    Snapshot.SensorTransform = FRGLCoordinateConverter::Transform(SensorTransform);
    Snapshot.SensorInverse = FRGLCoordinateConverter::Transform(bPublishWorldCoordinates?FTransform::Identity:SensorTransform.Inverse());
    Snapshot.SceneTimeNanoseconds = GetWorld() != nullptr ?
        static_cast<uint64>(GetWorld()->GetTimeSeconds() * 1000000000.0) : 0;
    const bool bZeroAngularNoise = !bEnableNoise ||
        (AngularNoiseMeanDegrees == 0 && HorizontalAngularNoiseStdDevDegrees == 0 && VerticalAngularNoiseStdDevDegrees == 0);
    if (bZeroAngularNoise)
    {
        // Compose the same world pose as the zero-noise unified route before converting to RGL floats.
        Snapshot.Rays.Reserve(RuntimePattern.Num());
        for (const FTransform& Local : RuntimePattern)
        {
            Snapshot.Rays.Add(FRGLRuntimeRays::Pose(Local * SensorTransform));
        }
        Snapshot.SensorTransform = FRGLCoordinateConverter::Transform(FTransform::Identity);
    }
    else
    {
        Snapshot.Rays = NativeLocalRays;
    }
    Snapshot.PrepareMs=(FPlatformTime::Seconds()-PrepareStart)*1000;
    return Snapshot;
}

URGLidarSensorComponent::FScanResult URGLidarSensorComponent::ExecuteScan(const FScanSnapshot& Snapshot)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Scan_Worker_Total);
    const double WorkerStartSeconds = FPlatformTime::Seconds();
    FScanResult Result;
    Result.Context=Snapshot.Context;Result.Timing.PrepareMs=Snapshot.PrepareMs;
    FScopeLock ScanLock(&RGLNativeMutex());
    const double Acquired=FPlatformTime::Seconds();
    Result.Timing.QueueMs=FMath::Max(0.,(Acquired-Snapshot.Context.RequestedSeconds)*1000-Snapshot.PrepareMs);
    if(!CheckRGL(rgl_node_rays_from_mat3x4f(&RaysNode,Snapshot.Rays.GetData(),Snapshot.Rays.Num()),TEXT("capture rays"))){return Result;}


    if (!CheckRGL(rgl_node_rays_transform(&RayTransformNode, &Snapshot.SensorTransform), TEXT("update sensor ray transform")) ||
        !CheckRGL(rgl_node_points_transform(&PointTransformNode, &Snapshot.SensorInverse), TEXT("update sensor point transform")) ||
        !CheckRGL(rgl_scene_set_time(nullptr, Snapshot.SceneTimeNanoseconds), TEXT("rgl_scene_set_time")))
    {
        Result.WorkerMilliseconds = (FPlatformTime::Seconds() - WorkerStartSeconds) * 1000.0;
        return Result;
    }

    const double SubmitStart=FPlatformTime::Seconds();
    if(!CheckRGL(rgl_graph_run(RaysNode),TEXT("rgl_graph_run"))){return Result;}
    const double Submitted=FPlatformTime::Seconds();Result.Timing.SubmitMs=(Submitted-SubmitStart)*1000;
    // Reading the terminal Yield blocks this worker until raytrace, post-processing,
    // native ROS 2 publishing, and result production have all completed.
    int32 ResultCount = 0;
    int32 ResultElementSize = 0;
    if (!CheckRGL(rgl_graph_get_result_size(CompletionYieldNode, RGL_FIELD_XYZ_VEC3_F32,
            &ResultCount, &ResultElementSize), TEXT("rgl_graph_get_result_size(completion)")))
    {
        Result.WorkerMilliseconds = (FPlatformTime::Seconds() - WorkerStartSeconds) * 1000.0;
        return Result;
    }
    Result.PointCount = ResultCount;

    const int64 ResultBytes = static_cast<int64>(ResultCount) * ResultElementSize;
    if (ResultBytes > MAX_int32)
    {
        UE_LOG(LogRGLidarSensor, Error, TEXT("Profiling result is too large: %lld bytes"), ResultBytes);
        Result.WorkerMilliseconds = (FPlatformTime::Seconds() - WorkerStartSeconds) * 1000.0;
        return Result;
    }
    if (ResultBytes > 0)
    {
        Result.ResultBuffer.SetNumUninitialized(static_cast<int32>(ResultBytes));
        if (!CheckRGL(rgl_graph_get_result_data(CompletionYieldNode, RGL_FIELD_XYZ_VEC3_F32,
                Result.ResultBuffer.GetData()), TEXT("rgl_graph_get_result_data(completion)")))
        {
            Result.WorkerMilliseconds = (FPlatformTime::Seconds() - WorkerStartSeconds) * 1000.0;
            return Result;
        }
    }
    if(bGraphDiagnostics)
    {
        Result.Cloud.Context=Snapshot.Context;
        Result.Cloud.WorldPoints.SetNum(ResultCount);Result.Cloud.Distances.SetNum(ResultCount);Result.Cloud.LocalRayIndices.SetNum(ResultCount);
        Result.Cloud.Intensities.SetNum(ResultCount);
        if(ResultCount>0 && (!CheckRGL(rgl_graph_get_result_data(DiagnosticYieldNode,RGL_FIELD_XYZ_VEC3_F32,Result.Cloud.WorldPoints.GetData()),TEXT("debug XYZ")) ||
            !CheckRGL(rgl_graph_get_result_data(DiagnosticYieldNode,RGL_FIELD_DISTANCE_F32,Result.Cloud.Distances.GetData()),TEXT("debug distance")) ||
            !CheckRGL(rgl_graph_get_result_data(DiagnosticYieldNode,RGL_FIELD_RAY_IDX_U32,Result.Cloud.LocalRayIndices.GetData()),TEXT("debug index")) ||
            !CheckRGL(rgl_graph_get_result_data(DiagnosticYieldNode,RGL_FIELD_INTENSITY_F32,Result.Cloud.Intensities.GetData()),TEXT("debug intensity")))){return Result;}
        Result.Cloud.RayPoses.SetNum(Snapshot.Rays.Num());
        if(!CheckRGL(rgl_graph_get_result_data(AllRayYieldNode,RGL_FIELD_RAY_POSE_MAT3x4_F32,Result.Cloud.RayPoses.GetData()),TEXT("debug all poses"))){return Result;}
    }
    Result.Timing.ReadySeconds=FPlatformTime::Seconds();Result.Timing.CompletionMs=(Result.Timing.ReadySeconds-Submitted)*1000;
    Result.Timing.ExecuteMs=(Result.Timing.ReadySeconds-Acquired)*1000;Result.Timing.Points=ResultCount;
    Result.bSucceeded = true;
    Result.WorkerMilliseconds = (FPlatformTime::Seconds() - WorkerStartSeconds) * 1000.0;
    return Result;
}

bool URGLidarSensorComponent::ConsumeAsyncScan(const bool bWait)
{
    if (!PendingScan.IsValid() || (!bWait && !PendingScan.IsReady()))
    {
        return true;
    }
    FScanResult Result = PendingScan.Get();
    PendingScan = TFuture<FScanResult>();
    const bool bSucceeded = Result.bSucceeded;
    ApplyScanResult(MoveTemp(Result));
    return bSucceeded;
}

void URGLidarSensorComponent::ApplyScanResult(FScanResult&& Result)
{
    if(Result.Timing.ReadySeconds==0){Result.Timing.ReadySeconds=FPlatformTime::Seconds();}
    GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>()->Finish(Result.Context,Result.bSucceeded,Result.Timing);
    if(bGraphDiagnostics){LastCloud=MoveTemp(Result.Cloud);}
    LastCompletedPointCount = Result.PointCount;
    LastWorkerScanMilliseconds = Result.WorkerMilliseconds;
    ProfilingResultBuffer = MoveTemp(Result.ResultBuffer);
    LastPublicationState = Result.bSucceeded ? ERGLSensorPublicationState::Confirmed : ERGLSensorPublicationState::NotRun;
}

bool URGLidarSensorComponent::WaitForPendingScan()
{
    return ConsumeAsyncScan(true);
}

void URGLidarSensorComponent::DestroyGraph()
{
    FScopeLock NativeLock(&RGLNativeMutex());
    if (RaysNode != nullptr)
    {
        rgl_graph_destroy(RaysNode);
    }
    RaysNode = RingNode = RangeNode = HorizontalAngularNoiseNode = VerticalAngularNoiseNode = RayTransformNode =
        RaytraceNode = CompactNode = DistanceNoiseNode = PointTransformNode = FormatNode = PublisherNode =
        CompletionYieldNode = nullptr;
    DiagnosticYieldNode=AllRayYieldNode=nullptr;
    ProfilingResultBuffer.Reset();
    RayCount = 0;
    LastPublicationState = ERGLSensorPublicationState::NotRun;
    LastCompletedPointCount = 0;
}

FString URGLidarSensorComponent::ResolveTopicName() const
{
    FString TopicSuffix = TopicName;
    TopicSuffix.TrimStartAndEndInline();
    while (TopicSuffix.RemoveFromStart(TEXT("/")))
    {
    }
    if (TopicSuffix.IsEmpty())
    {
        TopicSuffix = TEXT("rgl/lidar/points");
    }

    if (!bUseOwnerActorNameAsNamespace)
    {
        return TEXT("/") + TopicSuffix;
    }

    const FString OwnerNamespace = MakeRosNameToken(GetNameSafe(GetOwner()));
    return FString::Printf(TEXT("/%s/%s"), *OwnerNamespace, *TopicSuffix);
}

bool URGLidarSensorComponent::CheckRGL(const rgl_status_t Status, const TCHAR* Operation)
{
    if (Status == RGL_SUCCESS)
    {
        return true;
    }
    const char* Error = nullptr;
    rgl_get_last_error_string(&Error);
    UE_LOG(LogRGLidarSensor, Error, TEXT("%s failed: %s"), Operation,
        Error != nullptr ? UTF8_TO_TCHAR(Error) : TEXT("unknown RGL error"));
    return false;
}

void URGLidarSensorComponent::EnsureStableSensorId(){if(!IsTemplate() && !StableSensorId.IsValid()){StableSensorId=FGuid::NewGuid();}}
void URGLidarSensorComponent::OnComponentCreated(){Super::OnComponentCreated();EnsureStableSensorId();}
void URGLidarSensorComponent::PostLoad(){Super::PostLoad();EnsureStableSensorId();}
void URGLidarSensorComponent::PostDuplicate(EDuplicateMode::Type Mode){Super::PostDuplicate(Mode);if(Mode!=EDuplicateMode::PIE && !IsTemplate()){StableSensorId=FGuid::NewGuid();}}
void URGLidarSensorComponent::BuildRuntimePattern(TArray<FTransform>& Pattern) const
{TArray<float> H,V;BuildHorizontalAnglesDegrees(H);BuildVerticalAnglesDegrees(V);Pattern.Reset(H.Num()*V.Num());for(float Elevation:V){for(float Azimuth:H){Pattern.Emplace(FRotator(Elevation,Azimuth,0));}}}
void URGLidarSensorComponent::SetExecutionMode(ERGLSensorExecutionMode Mode){if(ExecutionMode==Mode){return;}const bool Running=bSensorRunning;StopSensor();ExecutionMode=Mode;if(Running){StartSensor();}}
