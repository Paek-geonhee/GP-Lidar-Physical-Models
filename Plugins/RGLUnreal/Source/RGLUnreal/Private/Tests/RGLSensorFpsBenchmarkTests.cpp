#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "RGLidarSensorComponent.h"
#include "RGLSceneSubsystem.h"

namespace
{
struct FRGLFpsBenchmarkContext
{
    FAutomationTestBase* Test = nullptr;
    UWorld* World = nullptr;
    URGLSceneSubsystem* SceneSubsystem = nullptr;
    AActor* TargetActor = nullptr;
    TArray<AActor*> SensorActors;
    TArray<URGLidarSensorComponent*> Sensors;
};

class FRGLSetupFpsBenchmark final : public IAutomationLatentCommand
{
public:
    explicit FRGLSetupFpsBenchmark(TSharedRef<FRGLFpsBenchmarkContext> InContext) : Context(InContext) {}

    virtual bool Update() override
    {
        for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
        {
            if (WorldContext.WorldType == EWorldType::Editor && WorldContext.World() != nullptr)
            {
                Context->World = WorldContext.World();
                break;
            }
        }
        if (Context->World == nullptr)
        {
            Context->Test->AddError(TEXT("Editor benchmark world is unavailable"));
            return true;
        }

        UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
        Context->SceneSubsystem = Context->World->GetSubsystem<URGLSceneSubsystem>();
        if (CubeMesh == nullptr || Context->SceneSubsystem == nullptr)
        {
            Context->Test->AddError(TEXT("Benchmark mesh or RGL scene subsystem is unavailable"));
            return true;
        }

        Context->TargetActor = Context->World->SpawnActor<AActor>();
        UStaticMeshComponent* Target = NewObject<UStaticMeshComponent>(Context->TargetActor);
        Context->TargetActor->SetRootComponent(Target);
        Target->SetStaticMesh(CubeMesh);
        Target->RegisterComponent();
        Context->TargetActor->SetActorLocation(FVector(0.0, 0.0, 500.0));
        Context->TargetActor->SetActorScale3D(FVector(10.0));
        Context->SceneSubsystem->RebuildScene();
        Context->SceneSubsystem->SynchronizeTransforms();

        for (int32 Index = 0; Index < 5; ++Index)
        {
            AActor* Actor = Context->World->SpawnActor<AActor>();
            Actor->Rename(*FString::Printf(TEXT("RGLFpsSensor%d"), Index));
            URGLidarSensorComponent* Sensor = NewObject<URGLidarSensorComponent>(Actor);
            Actor->SetRootComponent(Sensor);
            Sensor->bAutoStart = false;
            Sensor->HorizontalFieldOfViewDegrees = 360.0f;
            Sensor->VerticalFieldOfViewDegrees = 180.0f;
            Sensor->HorizontalResolutionDegrees = 1.0f;
            Sensor->VerticalResolutionDegrees = 1.0f;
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
            Sensor->TopicName = FString::Printf(TEXT("/rgl/benchmark/sensor_%d/points"), Index);
            Sensor->bUseOwnerActorNameAsNamespace = false;
            Sensor->RegisterComponent();
            Sensor->ExecutionMode = ERGLSensorExecutionMode::Synchronous;
            if (!Sensor->StartSensor())
            {
                Context->Test->AddError(FString::Printf(TEXT("Failed to start benchmark sensor %d"), Index));
            }
            Context->SensorActors.Add(Actor);
            Context->Sensors.Add(Sensor);
        }
        return true;
    }

private:
    TSharedRef<FRGLFpsBenchmarkContext> Context;
};

class FRGLMeasureFps final : public IAutomationLatentCommand
{
public:
    FRGLMeasureFps(TSharedRef<FRGLFpsBenchmarkContext> InContext, ERGLSensorExecutionMode InMode,
        double InWarmupSeconds, double InMeasureSeconds)
        : Context(InContext), Mode(InMode), WarmupSeconds(InWarmupSeconds), MeasureSeconds(InMeasureSeconds) {}

    virtual bool Update() override
    {
        const double Now = FPlatformTime::Seconds();
        if (StartSeconds == 0.0)
        {
            StartSeconds = Now;
            for (URGLidarSensorComponent* Sensor : Context->Sensors)
            {
                Sensor->ExecutionMode = Mode;
            }
        }

        if (Now >= NextScanSeconds)
        {
            bool bSubmitted = true;
            for (URGLidarSensorComponent* Sensor : Context->Sensors)
            {
                bSubmitted &= Sensor->RunSingleScanForAutomationTest();
            }
            if (!bSubmitted)
            {
                Context->Test->AddError(TEXT("A benchmark sensor scan failed"));
                return true;
            }
            // Match the component's 10 Hz policy: schedule the next scan 100 ms after
            // this scan/dispatch returns instead of trying to catch up missed captures.
            NextScanSeconds = FPlatformTime::Seconds() + 0.1;
        }

        const double Elapsed = Now - StartSeconds;
        if (Elapsed < WarmupSeconds)
        {
            return false;
        }
        if (MeasureStartSeconds == 0.0)
        {
            MeasureStartSeconds = Now;
            FrameCount = 0;
        }
        ++FrameCount;
        const double MeasureElapsed = Now - MeasureStartSeconds;
        if (MeasureElapsed < MeasureSeconds)
        {
            return false;
        }

        const double AverageFps = static_cast<double>(FrameCount) / MeasureElapsed;
        Context->Test->AddInfo(FString::Printf(TEXT("RGL_FPS_RESULT mode=%s frames=%llu seconds=%.3f average_fps=%.3f average_frame_ms=%.3f"),
            Mode == ERGLSensorExecutionMode::Synchronous ? TEXT("Synchronous") : TEXT("Asynchronous"),
            FrameCount, MeasureElapsed, AverageFps, 1000.0 / AverageFps));
        return true;
    }

private:
    TSharedRef<FRGLFpsBenchmarkContext> Context;
    ERGLSensorExecutionMode Mode;
    double WarmupSeconds;
    double MeasureSeconds;
    double StartSeconds = 0.0;
    double MeasureStartSeconds = 0.0;
    double NextScanSeconds = 0.0;
    uint64 FrameCount = 0;
};

class FRGLFinishFpsBenchmark final : public IAutomationLatentCommand
{
public:
    explicit FRGLFinishFpsBenchmark(TSharedRef<FRGLFpsBenchmarkContext> InContext) : Context(InContext) {}

    virtual bool Update() override
    {
        for (URGLidarSensorComponent* Sensor : Context->Sensors)
        {
            if (!Sensor->WaitForAsyncScanForAutomationTest() ||
                Sensor->GetLastPublicationState() != ERGLSensorPublicationState::Confirmed ||
                Sensor->GetLastCompletedPointCount() <= 0)
            {
                Context->Test->AddError(TEXT("Asynchronous benchmark did not finish with a valid published result"));
            }
            Sensor->StopSensor();
        }
        for (AActor* Actor : Context->SensorActors)
        {
            Context->World->DestroyActor(Actor);
        }
        Context->World->DestroyActor(Context->TargetActor);
        Context->SceneSubsystem->RebuildScene();
        return true;
    }

private:
    TSharedRef<FRGLFpsBenchmarkContext> Context;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLFiveSensorFpsBenchmark,
    "RGL.Performance.FiveSensorFPS",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRGLFiveSensorFpsBenchmark::RunTest(const FString& Parameters)
{
    const TSharedRef<FRGLFpsBenchmarkContext> Context = MakeShared<FRGLFpsBenchmarkContext>();
    Context->Test = this;
    ADD_LATENT_AUTOMATION_COMMAND(FRGLSetupFpsBenchmark(Context));
    ADD_LATENT_AUTOMATION_COMMAND(FRGLMeasureFps(Context, ERGLSensorExecutionMode::Synchronous, 2.0, 8.0));
    ADD_LATENT_AUTOMATION_COMMAND(FRGLMeasureFps(Context, ERGLSensorExecutionMode::Asynchronous, 2.0, 8.0));
    ADD_LATENT_AUTOMATION_COMMAND(FRGLFinishFpsBenchmark(Context));
    return true;
}

#endif
