#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"
#include "RGLAPI.h"
#include "RGLidarSensorActor.h"
#include "RGLidarSensorComponent.h"
#include "RGLSceneSubsystem.h"
#include "RGLUnifiedLidarSubsystem.h"
#include "RGLUnrealModule.h"

DEFINE_LOG_CATEGORY_STATIC(LogRGLROS2Test, Log, All);

namespace
{
bool CheckRGL(const rgl_status_t Status, const TCHAR* Operation)
{
    if (Status == RGL_SUCCESS)
    {
        return true;
    }

    const char* Error = nullptr;
    rgl_get_last_error_string(&Error);
    UE_LOG(LogRGLROS2Test, Error, TEXT("%s failed: %s"), Operation,
        Error != nullptr ? UTF8_TO_TCHAR(Error) : TEXT("unknown RGL error"));
    return false;
}
}

class FRGLROS2TestModule final : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        if (FParse::Param(FCommandLine::Get(), TEXT("RGLStandaloneFpsBenchmark")))
        {
            TickerHandle = FTSTicker::GetCoreTicker().AddTicker(
                FTickerDelegate::CreateRaw(this, &FRGLROS2TestModule::TickStandaloneFpsBenchmark));
            UE_LOG(LogRGLROS2Test, Display, TEXT("Waiting for the standalone game world to start the RGL FPS benchmark."));
            return;
        }

        if (!FParse::Param(FCommandLine::Get(), TEXT("RGLRos2SmokeTest")))
        {
            return;
        }

        FString Topic = TEXT("/rgl/smoke_test/points");
        FString FrameId = TEXT("rgl_smoke_test");
        FParse::Value(FCommandLine::Get(), TEXT("RGLRos2Topic="), Topic);
        FParse::Value(FCommandLine::Get(), TEXT("RGLRos2Frame="), FrameId);

        if (!FRGLUnrealModule::Get().EnsureNativeLibraryLoaded())
        {
            UE_LOG(LogRGLROS2Test, Error, TEXT("RGL native library is not loaded."));
            return;
        }

        int32 Available = 0;
        if (!CheckRGL(rgl_get_extension_info(RGL_EXTENSION_ROS2, &Available), TEXT("rgl_get_extension_info")) || Available == 0)
        {
            UE_LOG(LogRGLROS2Test, Error, TEXT("The loaded RGL library does not contain the ROS 2 extension."));
            return;
        }

        UE_LOG(LogRGLROS2Test, Display, TEXT("ROS_DOMAIN_ID=%s, RMW_IMPLEMENTATION=%s"),
            *FPlatformMisc::GetEnvironmentVariable(TEXT("ROS_DOMAIN_ID")),
            *FPlatformMisc::GetEnvironmentVariable(TEXT("RMW_IMPLEMENTATION")));

        if (!BuildTestScene() || !BuildGraph(TCHAR_TO_UTF8(*Topic), TCHAR_TO_UTF8(*FrameId)))
        {
            DestroyTest();
            return;
        }

        TickerHandle = FTSTicker::GetCoreTicker().AddTicker(
            FTickerDelegate::CreateRaw(this, &FRGLROS2TestModule::Tick), 0.1f);
        UE_LOG(LogRGLROS2Test, Display,
            TEXT("RGL ROS 2 smoke test publishing one GPU-raytraced point to %s (frame %s) at 10 Hz."),
            *Topic, *FrameId);
    }

    virtual void ShutdownModule() override
    {
        if (TickerHandle.IsValid())
        {
            FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
            TickerHandle.Reset();
        }
        DestroyTest();
    }

private:
    enum class EStandaloneBenchmarkPhase : uint8
    {
        WaitingForWorld,
        SynchronousWarmup,
        SynchronousMeasure,
        AsynchronousWarmup,
        AsynchronousMeasure,
        UnifiedWarmup,
        UnifiedMeasure
    };

    bool TickStandaloneFpsBenchmark(float)
    {
        if (BenchmarkPhase == EStandaloneBenchmarkPhase::WaitingForWorld)
        {
            for (const FWorldContext& Context : GEngine->GetWorldContexts())
            {
                if (Context.WorldType == EWorldType::Game && Context.World() != nullptr && Context.World()->HasBegunPlay())
                {
                    BenchmarkWorld = Context.World();
                    break;
                }
            }
            if (BenchmarkWorld == nullptr)
            {
                return true;
            }
            if (!SetupStandaloneFpsSensors())
            {
                UE_LOG(LogRGLROS2Test, Error, TEXT("Failed to set up standalone FPS benchmark sensors."));
                FPlatformMisc::RequestExitWithStatus(true, 1);
                return false;
            }
            SetBenchmarkPhase(EStandaloneBenchmarkPhase::SynchronousWarmup);
            return true;
        }

        const double Now = FPlatformTime::Seconds();
        const double Elapsed = Now - BenchmarkPhaseStartSeconds;
        switch (BenchmarkPhase)
        {
        case EStandaloneBenchmarkPhase::SynchronousWarmup:
            if (Elapsed >= 2.0)
            {
                SetBenchmarkPhase(EStandaloneBenchmarkPhase::SynchronousMeasure);
            }
            break;
        case EStandaloneBenchmarkPhase::SynchronousMeasure:
            ++BenchmarkFrameCount;
            if (Elapsed >= 8.0)
            {
                LogStandaloneFpsResult(TEXT("Synchronous"), Elapsed);
                LogIndependentRglTime(TEXT("Synchronous"));
                for (ARGLidarSensorActor* Actor : BenchmarkSensors)
                {
                    Actor->LidarSensor->ExecutionMode = ERGLSensorExecutionMode::Asynchronous;
                }
                SetBenchmarkPhase(EStandaloneBenchmarkPhase::AsynchronousWarmup);
            }
            break;
        case EStandaloneBenchmarkPhase::AsynchronousWarmup:
            if (Elapsed >= 2.0)
            {
                SetBenchmarkPhase(EStandaloneBenchmarkPhase::AsynchronousMeasure);
            }
            break;
        case EStandaloneBenchmarkPhase::AsynchronousMeasure:
            ++BenchmarkFrameCount;
            if (Elapsed >= 8.0)
            {
                LogStandaloneFpsResult(TEXT("Asynchronous"), Elapsed);
                for (ARGLidarSensorActor* Actor : BenchmarkSensors)
                {
                    Actor->LidarSensor->WaitForPendingScan();
                }
                LogIndependentRglTime(TEXT("Asynchronous"));
                for (ARGLidarSensorActor* Actor : BenchmarkSensors)
                {
                    Actor->LidarSensor->StopSensor();
                    Actor->LidarSensor->ExecutionMode = ERGLSensorExecutionMode::Unified;
                    if (!Actor->LidarSensor->StartSensor())
                    {
                        UE_LOG(LogRGLROS2Test, Error, TEXT("Failed to switch sensor to Unified mode"));
                        FPlatformMisc::RequestExitWithStatus(true, 1);
                        return false;
                    }
                }
                SetBenchmarkPhase(EStandaloneBenchmarkPhase::UnifiedWarmup);
            }
            break;
        case EStandaloneBenchmarkPhase::UnifiedWarmup:
            if (Elapsed >= 2.0)
            {
                SetBenchmarkPhase(EStandaloneBenchmarkPhase::UnifiedMeasure);
            }
            break;
        case EStandaloneBenchmarkPhase::UnifiedMeasure:
            ++BenchmarkFrameCount;
            if (Elapsed >= 8.0)
            {
                LogStandaloneFpsResult(TEXT("Unified"), Elapsed);
                if (URGLUnifiedLidarSubsystem* Unified = BenchmarkWorld->GetSubsystem<URGLUnifiedLidarSubsystem>())
                {
                    UE_LOG(LogRGLROS2Test, Display,
                        TEXT("RGL_STANDALONE_UNIFIED_RESULT sensors=%d rays=%d last_execution_ms=%.3f"),
                        Unified->GetRegisteredSensorCount(), Unified->GetLastTotalRayCount(),
                        Unified->GetLastExecutionMilliseconds());
                }
                FinishStandaloneFpsBenchmark();
                return false;
            }
            break;
        default:
            break;
        }
        return true;
    }

    bool SetupStandaloneFpsSensors()
    {
        if (!FRGLUnrealModule::Get().EnsureNativeLibraryLoaded())
        {
            return false;
        }

        UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
        URGLSceneSubsystem* SceneSubsystem = BenchmarkWorld->GetSubsystem<URGLSceneSubsystem>();
        if (CubeMesh == nullptr || SceneSubsystem == nullptr)
        {
            return false;
        }
        BenchmarkTarget = BenchmarkWorld->SpawnActor<AActor>();
        UStaticMeshComponent* TargetComponent = NewObject<UStaticMeshComponent>(BenchmarkTarget);
        BenchmarkTarget->SetRootComponent(TargetComponent);
        TargetComponent->SetStaticMesh(CubeMesh);
        TargetComponent->RegisterComponent();
        BenchmarkTarget->SetActorLocation(FVector(0.0, 0.0, 500.0));
        BenchmarkTarget->SetActorScale3D(FVector(10.0));
        SceneSubsystem->RebuildScene();
        SceneSubsystem->SynchronizeTransforms();

        for (int32 Index = 0; Index < 5; ++Index)
        {
            const FTransform Transform(FRotator::ZeroRotator, FVector(0.0, 0.0, 200.0));
            ARGLidarSensorActor* Actor = BenchmarkWorld->SpawnActorDeferred<ARGLidarSensorActor>(
                ARGLidarSensorActor::StaticClass(), Transform, nullptr, nullptr,
                ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
            if (Actor == nullptr || Actor->LidarSensor == nullptr)
            {
                return false;
            }
            URGLidarSensorComponent* Sensor = Actor->LidarSensor;
            Sensor->bAutoStart = false;
            Sensor->HorizontalFieldOfViewDegrees = 360.0f;
            Sensor->VerticalFieldOfViewDegrees = 180.0f;
            Sensor->HorizontalResolutionDegrees = 1.0f;
            Sensor->VerticalResolutionDegrees = 1.0f;
            Sensor->ScanRateHz = 10.0f;
            Sensor->bEnableNoise = true;
            Sensor->AngularNoiseMeanDegrees = 0.0f;
            Sensor->HorizontalAngularNoiseStdDevDegrees = 0.10f;
            Sensor->VerticalAngularNoiseStdDevDegrees = 0.10f;
            Sensor->DistanceNoiseMeanMeters = 0.0f;
            Sensor->DistanceNoiseStdDevBaseMeters = 0.03f;
            Sensor->DistanceNoiseStdDevRisePerMeter = 0.002f;
            Sensor->HorizontalBeamDivergenceDegrees = 0.5f;
            Sensor->VerticalBeamDivergenceDegrees = 0.5f;
            Sensor->ReturnMode = ERGLLidarReturnMode::FirstLast;
            Sensor->DefaultIntensity = 100.0f;
            Sensor->ReflectivityAlpha = 0.1f;
            Sensor->TopicName = FString::Printf(TEXT("/rgl/standalone_benchmark/sensor_%d/points"), Index);
            Sensor->bUseOwnerActorNameAsNamespace = false;
            Sensor->ExecutionMode = ERGLSensorExecutionMode::Synchronous;
            UGameplayStatics::FinishSpawningActor(Actor, Transform);
            if (!Sensor->StartSensor())
            {
                return false;
            }
            BenchmarkSensors.Add(Actor);
        }
        return true;
    }

    void SetBenchmarkPhase(const EStandaloneBenchmarkPhase NewPhase)
    {
        BenchmarkPhase = NewPhase;
        BenchmarkPhaseStartSeconds = FPlatformTime::Seconds();
        BenchmarkFrameCount = 0;
    }

    void LogStandaloneFpsResult(const TCHAR* Mode, const double Elapsed) const
    {
        const double AverageFps = static_cast<double>(BenchmarkFrameCount) / Elapsed;
        UE_LOG(LogRGLROS2Test, Display,
            TEXT("RGL_STANDALONE_FPS_RESULT mode=%s frames=%llu seconds=%.3f average_fps=%.3f average_frame_ms=%.3f"),
            Mode, BenchmarkFrameCount, Elapsed, AverageFps, 1000.0 / AverageFps);
    }

    void LogIndependentRglTime(const TCHAR* Mode) const
    {
        double TotalMilliseconds = 0.0;
        for (const ARGLidarSensorActor* Actor : BenchmarkSensors)
        {
            TotalMilliseconds += Actor->LidarSensor->GetLastWorkerScanMilliseconds();
        }
        UE_LOG(LogRGLROS2Test, Display,
            TEXT("RGL_STANDALONE_INDEPENDENT_RESULT mode=%s sensors=%d total_execution_ms=%.3f"),
            Mode, BenchmarkSensors.Num(), TotalMilliseconds);
    }

    void FinishStandaloneFpsBenchmark()
    {
        bool bAllResultsValid = true;
        for (ARGLidarSensorActor* Actor : BenchmarkSensors)
        {
            URGLidarSensorComponent* Sensor = Actor->LidarSensor;
            if (Sensor->ExecutionMode == ERGLSensorExecutionMode::Unified)
            {
                bAllResultsValid &= Sensor->GetLastUnifiedPointCount() > 0;
            }
            else
            {
                bAllResultsValid &= Sensor->WaitForPendingScan();
                bAllResultsValid &= Sensor->GetLastPublicationState() == ERGLSensorPublicationState::Confirmed;
                bAllResultsValid &= Sensor->GetLastCompletedPointCount() > 0;
            }
            Sensor->StopSensor();
            BenchmarkWorld->DestroyActor(Actor);
        }
        BenchmarkSensors.Reset();
        if (BenchmarkTarget != nullptr)
        {
            BenchmarkWorld->DestroyActor(BenchmarkTarget);
            BenchmarkTarget = nullptr;
        }
        UE_LOG(LogRGLROS2Test, Display, TEXT("RGL_STANDALONE_FPS_COMPLETE results_valid=%s"),
            bAllResultsValid ? TEXT("true") : TEXT("false"));
        FPlatformMisc::RequestExitWithStatus(false, bAllResultsValid ? 0 : 1);
    }

    bool BuildTestScene()
    {
        // A two-triangle square centered at Z=5 m, facing the origin.
        const rgl_vec3f Vertices[] = {
            {{-1.0f, -1.0f, 0.0f}}, {{1.0f, -1.0f, 0.0f}},
            {{1.0f, 1.0f, 0.0f}}, {{-1.0f, 1.0f, 0.0f}}
        };
        const rgl_vec3i Indices[] = {{{0, 1, 2}}, {{0, 2, 3}}};

        if (!CheckRGL(rgl_mesh_create(&Mesh, Vertices, UE_ARRAY_COUNT(Vertices), Indices, UE_ARRAY_COUNT(Indices)),
            TEXT("rgl_mesh_create")) ||
            !CheckRGL(rgl_entity_create(&Entity, nullptr, Mesh), TEXT("rgl_entity_create")))
        {
            return false;
        }

        const rgl_mat3x4f EntityTransform = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 5}}};
        return CheckRGL(rgl_entity_set_transform(Entity, &EntityTransform), TEXT("rgl_entity_set_transform"));
    }

    bool BuildGraph(const char* Topic, const char* FrameId)
    {
        const rgl_mat3x4f Ray = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}}};
        const rgl_field_t Fields[] = {RGL_FIELD_XYZ_VEC3_F32, RGL_FIELD_DISTANCE_F32};

        return CheckRGL(rgl_node_rays_from_mat3x4f(&Rays, &Ray, 1), TEXT("rgl_node_rays_from_mat3x4f")) &&
            CheckRGL(rgl_node_raytrace(&Raytrace, nullptr), TEXT("rgl_node_raytrace")) &&
            CheckRGL(rgl_node_points_compact_by_field(&Compact, RGL_FIELD_IS_HIT_I32), TEXT("rgl_node_points_compact_by_field")) &&
            CheckRGL(rgl_node_points_format(&Format, Fields, UE_ARRAY_COUNT(Fields)), TEXT("rgl_node_points_format")) &&
            CheckRGL(rgl_node_points_ros2_publish_with_qos(&Publisher, Topic, FrameId,
                QOS_POLICY_RELIABILITY_BEST_EFFORT, QOS_POLICY_DURABILITY_VOLATILE,
                QOS_POLICY_HISTORY_KEEP_LAST, 5), TEXT("rgl_node_points_ros2_publish_with_qos")) &&
            CheckRGL(rgl_graph_node_add_child(Rays, Raytrace), TEXT("rays -> raytrace")) &&
            CheckRGL(rgl_graph_node_add_child(Raytrace, Compact), TEXT("raytrace -> compact")) &&
            CheckRGL(rgl_graph_node_add_child(Compact, Format), TEXT("compact -> format")) &&
            CheckRGL(rgl_graph_node_add_child(Format, Publisher), TEXT("format -> ROS 2 publisher"));
    }

    bool Tick(float)
    {
        SceneTimeNanoseconds += 100000000ULL;
        if (!CheckRGL(rgl_scene_set_time(nullptr, SceneTimeNanoseconds), TEXT("rgl_scene_set_time")) ||
            !CheckRGL(rgl_graph_run(Rays), TEXT("rgl_graph_run")))
        {
            UE_LOG(LogRGLROS2Test, Error, TEXT("Stopping RGL ROS 2 smoke test after a runtime failure."));
            return false;
        }
        return true;
    }

    void DestroyTest()
    {
        if (Rays != nullptr)
        {
            rgl_graph_destroy(Rays);
            Rays = Raytrace = Compact = Format = Publisher = nullptr;
        }
        if (Entity != nullptr)
        {
            rgl_entity_destroy(Entity);
            Entity = nullptr;
        }
        if (Mesh != nullptr)
        {
            rgl_mesh_destroy(Mesh);
            Mesh = nullptr;
        }
    }

    FTSTicker::FDelegateHandle TickerHandle;
    rgl_mesh_t Mesh = nullptr;
    rgl_entity_t Entity = nullptr;
    rgl_node_t Rays = nullptr;
    rgl_node_t Raytrace = nullptr;
    rgl_node_t Compact = nullptr;
    rgl_node_t Format = nullptr;
    rgl_node_t Publisher = nullptr;
    uint64 SceneTimeNanoseconds = 0;
    UWorld* BenchmarkWorld = nullptr;
    TArray<ARGLidarSensorActor*> BenchmarkSensors;
    AActor* BenchmarkTarget = nullptr;
    EStandaloneBenchmarkPhase BenchmarkPhase = EStandaloneBenchmarkPhase::WaitingForWorld;
    double BenchmarkPhaseStartSeconds = 0.0;
    uint64 BenchmarkFrameCount = 0;
};

IMPLEMENT_MODULE(FRGLROS2TestModule, RGLROS2Test)
