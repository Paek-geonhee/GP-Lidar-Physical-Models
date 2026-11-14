#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "RGLidarSensorComponent.h"
#include "RGLSceneSubsystem.h"
#include "RGLUnifiedLidarSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLSensorExecutionModeTest,
    "RGL.Sensor.FiveSensorExecutionModes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRGLSensorExecutionModeTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("First return maps to the RGL first-return mode"),
        RGLLidarReturnMode::ToNative(ERGLLidarReturnMode::First), RGL_RETURN_FIRST);
    TestEqual(TEXT("Strongest return maps to the RGL strongest-return mode"),
        RGLLidarReturnMode::ToNative(ERGLLidarReturnMode::Strongest), RGL_RETURN_STRONGEST);
    TestEqual(TEXT("First + Last maps to the RGL dual-return mode"),
        RGLLidarReturnMode::ToNative(ERGLLidarReturnMode::FirstLast), RGL_RETURN_FIRST_LAST);
    TestTrue(TEXT("First + Last is recognized as a dual-return mode"),
        RGLLidarReturnMode::IsDual(ERGLLidarReturnMode::FirstLast));
    TestFalse(TEXT("First is recognized as a single-return mode"),
        RGLLidarReturnMode::IsDual(ERGLLidarReturnMode::First));

    URGLidarSensorComponent* PatternSensor = NewObject<URGLidarSensorComponent>();
    const URGLUnifiedLidarSettings* UnifiedDefaults = GetDefault<URGLUnifiedLidarSettings>();
    TestEqual(TEXT("Individual and Unified horizontal angular noise match"),
        PatternSensor->HorizontalAngularNoiseStdDevDegrees, UnifiedDefaults->HorizontalAngularNoiseStdDevDegrees);
    TestEqual(TEXT("Individual and Unified vertical angular noise match"),
        PatternSensor->VerticalAngularNoiseStdDevDegrees, UnifiedDefaults->VerticalAngularNoiseStdDevDegrees);
    TestEqual(TEXT("Individual and Unified base distance noise match"),
        PatternSensor->DistanceNoiseStdDevBaseMeters, UnifiedDefaults->DistanceNoiseStdDevBaseMeters);
    TestEqual(TEXT("Individual and Unified distance noise rise match"),
        PatternSensor->DistanceNoiseStdDevRisePerMeter, UnifiedDefaults->DistanceNoiseStdDevRisePerMeter);
    TestEqual(TEXT("Individual and Unified horizontal divergence match"),
        PatternSensor->HorizontalBeamDivergenceDegrees, UnifiedDefaults->HorizontalBeamDivergenceDegrees);
    TestEqual(TEXT("Individual and Unified vertical divergence match"),
        PatternSensor->VerticalBeamDivergenceDegrees, UnifiedDefaults->VerticalBeamDivergenceDegrees);
    TestEqual(TEXT("Individual and Unified intensity match"),
        PatternSensor->DefaultIntensity, UnifiedDefaults->DefaultIntensity);
    TestEqual(TEXT("Individual and Unified return mode match"),
        PatternSensor->ReturnMode, UnifiedDefaults->ReturnMode);
    TArray<float> TestHorizontalAngles;
    TArray<float> TestVerticalAngles;
    PatternSensor->BuildHorizontalAnglesDegrees(TestHorizontalAngles);
    PatternSensor->BuildVerticalAnglesDegrees(TestVerticalAngles);
    TestEqual(TEXT("Default HFOV 360 and HRES 1 produce 360 horizontal samples"),
        TestHorizontalAngles.Num(), 360);
    TestEqual(TEXT("Default VFOV 180 and VRES 1 produce 180 vertical samples"),
        TestVerticalAngles.Num(), 180);
    TestEqual(TEXT("Default scan pattern produces 64,800 rays"),
        TestHorizontalAngles.Num() * TestVerticalAngles.Num(), 64800);

    PatternSensor->HorizontalFieldOfViewDegrees = 90.0f;
    PatternSensor->HorizontalResolutionDegrees = 15.0f;
    PatternSensor->VerticalFieldOfViewDegrees = 20.0f;
    PatternSensor->VerticalResolutionDegrees = 5.0f;
    PatternSensor->BuildHorizontalAnglesDegrees(TestHorizontalAngles);
    PatternSensor->BuildVerticalAnglesDegrees(TestVerticalAngles);
    TestEqual(TEXT("Custom horizontal field of view produces the requested samples"),
        TestHorizontalAngles.Num(), 6);
    TestEqual(TEXT("Custom vertical field of view produces the requested samples"),
        TestVerticalAngles.Num(), 4);
    TestEqual(TEXT("Horizontal scan is centered around the sensor forward axis"),
        TestHorizontalAngles[0] + TestHorizontalAngles.Last(), 0.0f);

    UWorld* World = nullptr;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType == EWorldType::Editor && Context.World() != nullptr)
        {
            World = Context.World();
            break;
        }
    }
    TestNotNull(TEXT("Editor test world is available"), World);
    if (World == nullptr)
    {
        return false;
    }

    UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    TestNotNull(TEXT("Engine cube mesh is available"), CubeMesh);
    URGLSceneSubsystem* SceneSubsystem = World->GetSubsystem<URGLSceneSubsystem>();
    TestNotNull(TEXT("RGL scene subsystem exists"), SceneSubsystem);
    if (CubeMesh == nullptr || SceneSubsystem == nullptr)
    {
        return false;
    }

    AActor* TargetActor = World->SpawnActor<AActor>();
    UStaticMeshComponent* TargetComponent = NewObject<UStaticMeshComponent>(TargetActor);
    TargetActor->SetRootComponent(TargetComponent);
    TargetComponent->SetStaticMesh(CubeMesh);
    TargetComponent->RegisterComponent();
    TargetActor->SetActorLocation(FVector(0.0, 0.0, 500.0));
    TargetActor->SetActorScale3D(FVector(10.0));
    SceneSubsystem->RebuildScene();
    SceneSubsystem->SynchronizeTransforms();

    TArray<AActor*> SensorActors;
    TArray<URGLidarSensorComponent*> Sensors;
    for (int32 SensorIndex = 0; SensorIndex < 5; ++SensorIndex)
    {
        AActor* SensorActor = World->SpawnActor<AActor>();
        SensorActor->Rename(*FString::Printf(TEXT("RGLExecutionModeSensor%d"), SensorIndex));
        URGLidarSensorComponent* Sensor = NewObject<URGLidarSensorComponent>(SensorActor);
        SensorActor->SetRootComponent(Sensor);
        Sensor->bAutoStart = false;
        // A sparse full-sphere pattern makes the integration test independent of triangle
        // winding while keeping the workload small (12 x 6 = 72 rays per sensor).
        Sensor->VerticalFieldOfViewDegrees = 180.0f;
        Sensor->VerticalResolutionDegrees = 30.0f;
        Sensor->HorizontalResolutionDegrees = 30.0f;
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
        Sensor->TopicName = FString::Printf(TEXT("/rgl/test/sensor_%d/points"), SensorIndex);
        Sensor->FrameId = FString::Printf(TEXT("lidar_%d"), SensorIndex);
        Sensor->bUseOwnerActorNameAsNamespace = false;
        Sensor->RegisterComponent();
        SensorActors.Add(SensorActor);
        Sensors.Add(Sensor);
    }

    double SynchronousGameThreadMilliseconds = 0.0;
    bool bAllSynchronousScansSucceeded = true;
    for (URGLidarSensorComponent* Sensor : Sensors)
    {
        Sensor->ExecutionMode = ERGLSensorExecutionMode::Synchronous;
        bAllSynchronousScansSucceeded &= Sensor->StartSensor() && Sensor->RunSingleScanForAutomationTest();
        SynchronousGameThreadMilliseconds += Sensor->GetLastGameThreadScanMilliseconds();
        TestEqual(TEXT("Synchronous publication is confirmed"), Sensor->GetLastPublicationState(),
            ERGLSensorPublicationState::Confirmed);
        TestTrue(TEXT("Synchronous scan returns a point from the target"), Sensor->GetLastCompletedPointCount() > 0);
    }
    TestTrue(TEXT("All five synchronous sensor computations succeed"), bAllSynchronousScansSucceeded);

    double AsynchronousGameThreadMilliseconds = 0.0;
    bool bAllAsynchronousSubmissionsSucceeded = true;
    for (URGLidarSensorComponent* Sensor : Sensors)
    {
        Sensor->ExecutionMode = ERGLSensorExecutionMode::Asynchronous;
        bAllAsynchronousSubmissionsSucceeded &= Sensor->RunSingleScanForAutomationTest();
        AsynchronousGameThreadMilliseconds += Sensor->GetLastGameThreadScanMilliseconds();
        TestEqual(TEXT("Asynchronous scan is running off the Game Thread"), Sensor->GetLastPublicationState(),
            ERGLSensorPublicationState::InProgress);
    }
    TestTrue(TEXT("All five asynchronous worker jobs are submitted"), bAllAsynchronousSubmissionsSucceeded);
    const int32 DroppedBeforeBusyRequest = Sensors[0]->GetDroppedAsyncScanCount();
    TestTrue(TEXT("A busy independent asynchronous sensor safely discards another request"),
        Sensors[0]->RunSingleScanForAutomationTest());
    TestEqual(TEXT("Independent asynchronous busy-drop counter increments once"),
        Sensors[0]->GetDroppedAsyncScanCount(), DroppedBeforeBusyRequest + 1);
    TestTrue(TEXT("Asynchronous mode occupies less Game Thread time than synchronous mode"),
        AsynchronousGameThreadMilliseconds < SynchronousGameThreadMilliseconds);

    bool bAllAsynchronousScansSucceeded = true;
    double AsynchronousWorkerMilliseconds = 0.0;
    for (URGLidarSensorComponent* Sensor : Sensors)
    {
        bAllAsynchronousScansSucceeded &= Sensor->WaitForAsyncScanForAutomationTest();
        AsynchronousWorkerMilliseconds += Sensor->GetLastWorkerScanMilliseconds();
        TestEqual(TEXT("Worker confirms asynchronous publication"), Sensor->GetLastPublicationState(),
            ERGLSensorPublicationState::Confirmed);
        TestTrue(TEXT("Worker collects a valid asynchronous result"), Sensor->GetLastCompletedPointCount() > 0);
    }
    TestTrue(TEXT("All five worker-thread computations and publications succeed"), bAllAsynchronousScansSucceeded);

    URGLUnifiedLidarSubsystem* UnifiedSubsystem = World->GetSubsystem<URGLUnifiedLidarSubsystem>();
    TestNotNull(TEXT("Unified LiDAR world subsystem exists"), UnifiedSubsystem);
    bool bAllUnifiedSensorsStarted = UnifiedSubsystem != nullptr;
    for (URGLidarSensorComponent* Sensor : Sensors)
    {
        Sensor->StopSensor();
        Sensor->ExecutionMode = ERGLSensorExecutionMode::Unified;
        bAllUnifiedSensorsStarted &= Sensor->StartSensor();
    }
    TestTrue(TEXT("All five sensors register in Unified mode"), bAllUnifiedSensorsStarted);
    if (UnifiedSubsystem != nullptr)
    {
        TestEqual(TEXT("Unified subsystem loads Asynchronous mode from project settings"),
            UnifiedSubsystem->GetSubsystemExecutionMode(), ERGLUnifiedSubsystemExecutionMode::Asynchronous);
        TestEqual(TEXT("Unified subsystem loads SingleTopic publication from project settings"),
            UnifiedSubsystem->GetPublicationMode(), ERGLUnifiedPublicationMode::SingleTopic);
        TestEqual(TEXT("Unified subsystem loads First + Last return mode from project settings"),
            UnifiedSubsystem->GetReturnMode(), ERGLLidarReturnMode::FirstLast);
        TestEqual(TEXT("Single-topic Unified output uses map as its fixed frame"),
            UnifiedSubsystem->GetUnifiedFixedFrameId(), FString(TEXT("map")));
        UnifiedSubsystem->SetSubsystemExecutionMode(ERGLUnifiedSubsystemExecutionMode::Synchronous);
        UnifiedSubsystem->SetReturnMode(ERGLLidarReturnMode::First);
        UnifiedSubsystem->SetReturnMode(ERGLLidarReturnMode::FirstLast);
        TestEqual(TEXT("Unified graph accepts a dual-return mode"),
            UnifiedSubsystem->GetReturnMode(), ERGLLidarReturnMode::FirstLast);
        TestEqual(TEXT("Unified registry contains five sensors"), UnifiedSubsystem->GetRegisteredSensorCount(), 5);
        for (int32 SensorIndex = 0; SensorIndex < UnifiedSubsystem->GetRegistry().Num(); ++SensorIndex)
        {
            TestEqual(TEXT("Per-sensor Unified output preserves the configured sensor frame"),
                UnifiedSubsystem->GetRegistry()[SensorIndex].FrameId,
                UnifiedSubsystem->GetRegistry()[SensorIndex].Sensor->FrameId);
        }
        // First capture creates the unified graph and the single combined publisher graph.
        UnifiedSubsystem->Tick(1.0f);
        TestEqual(TEXT("Unified graph combines all sensor rays"), UnifiedSubsystem->GetLastTotalRayCount(), 360);
        TestTrue(TEXT("Synchronous Unified mode publishes one combined point cloud"),
            UnifiedSubsystem->GetLastPublishedPointCount() > 0);
        // Compare steady-state captures after one-time graph construction has completed.
        UnifiedSubsystem->Tick(1.0f);
        TestTrue(TEXT("One Unified graph is faster than five synchronous graphs"),
            UnifiedSubsystem->GetLastExecutionMilliseconds() < SynchronousGameThreadMilliseconds);
        TestTrue(TEXT("One Unified graph is faster than five asynchronous worker graphs"),
            UnifiedSubsystem->GetLastExecutionMilliseconds() < AsynchronousWorkerMilliseconds);
        for (URGLidarSensorComponent* Sensor : Sensors)
        {
            TestTrue(TEXT("Unified result is distributed to each sensor"), Sensor->GetLastUnifiedPointCount() > 0);
        }
        AddInfo(FString::Printf(TEXT("Unified graph %.3f ms for %d rays versus five synchronous graphs %.3f ms and five asynchronous worker graphs %.3f ms"),
            UnifiedSubsystem->GetLastExecutionMilliseconds(), UnifiedSubsystem->GetLastTotalRayCount(),
            SynchronousGameThreadMilliseconds, AsynchronousWorkerMilliseconds));

        UnifiedSubsystem->SetSubsystemExecutionMode(ERGLUnifiedSubsystemExecutionMode::Asynchronous);
        UnifiedSubsystem->Tick(1.0f);
        TestTrue(TEXT("Asynchronous Unified mode dispatches a worker scan"),
            UnifiedSubsystem->IsUnifiedScanInProgress());
        TestTrue(TEXT("Asynchronous Unified worker completes successfully"),
            UnifiedSubsystem->WaitForPendingScan());
        TestTrue(TEXT("Asynchronous Unified mode publishes one combined point cloud"),
            UnifiedSubsystem->GetLastPublishedPointCount() > 0);
        TestTrue(TEXT("Asynchronous Unified result is applied on the Game Thread"),
            Sensors[0]->GetLastUnifiedPointCount() > 0);

        UnifiedSubsystem->SetPublicationMode(ERGLUnifiedPublicationMode::PerSensorTopics);
        UnifiedSubsystem->SetSubsystemExecutionMode(ERGLUnifiedSubsystemExecutionMode::Synchronous);
        UnifiedSubsystem->Tick(1.0f);
        TestEqual(TEXT("Unified publication switches to per-sensor topics"),
            UnifiedSubsystem->GetPublicationMode(), ERGLUnifiedPublicationMode::PerSensorTopics);
        TestEqual(TEXT("One persistent publisher graph is created for every sensor"),
            UnifiedSubsystem->GetPerSensorPublisherCount(), Sensors.Num());
        TestTrue(TEXT("Per-sensor Unified publication emits points"),
            UnifiedSubsystem->GetLastPublishedPointCount() > 0);
        for (URGLidarSensorComponent* Sensor : Sensors)
        {
            TestTrue(TEXT("Per-sensor topic receives its demultiplexed result"),
                Sensor->GetLastUnifiedPointCount() > 0);
        }

        // Regression: Unified used to retain the initial world-space ray poses.
        // Use one directional ray beside the target so rotating the component
        // must change the actual RGL hit result.
        for (URGLidarSensorComponent* Sensor : Sensors)
        {
            Sensor->StopSensor();
        }
        URGLidarSensorComponent* RotatingSensor = Sensors[0];
        RotatingSensor->VerticalFieldOfViewDegrees = 1.0f;
        RotatingSensor->VerticalResolutionDegrees = 1.0f;
        RotatingSensor->HorizontalFieldOfViewDegrees = 1.0f;
        RotatingSensor->HorizontalResolutionDegrees = 360.0f;
        RotatingSensor->SetWorldLocationAndRotation(
            FVector(1000.0, 0.0, 500.0), FRotator(0.0, 180.0, 0.0));
        TestTrue(TEXT("Directional Unified sensor restarts"), RotatingSensor->StartSensor());

        UnifiedSubsystem->SetSubsystemExecutionMode(ERGLUnifiedSubsystemExecutionMode::Synchronous);
        UnifiedSubsystem->Tick(1.0f);
        TestTrue(TEXT("Unified ray hits the target before sensor rotation"),
            RotatingSensor->GetLastUnifiedPointCount() > 0);

        RotatingSensor->SetWorldRotation(FRotator::ZeroRotator);
        UnifiedSubsystem->SetSubsystemExecutionMode(ERGLUnifiedSubsystemExecutionMode::Asynchronous);
        UnifiedSubsystem->Tick(1.0f);
        TestTrue(TEXT("Rotated Unified ray is submitted asynchronously"),
            UnifiedSubsystem->IsUnifiedScanInProgress());
        TestTrue(TEXT("Rotated Unified ray completes asynchronously"),
            UnifiedSubsystem->WaitForPendingScan());
        TestEqual(TEXT("Unified RGL result reflects the current sensor rotation"),
            RotatingSensor->GetLastUnifiedPointCount(), 0);
    }

    AddInfo(FString::Printf(TEXT("Five sensors: synchronous Game Thread %.3f ms, asynchronous submit %.3f ms"),
        SynchronousGameThreadMilliseconds, AsynchronousGameThreadMilliseconds));

    for (URGLidarSensorComponent* Sensor : Sensors)
    {
        Sensor->StopSensor();
    }
    for (AActor* SensorActor : SensorActors)
    {
        World->DestroyActor(SensorActor);
    }
    World->DestroyActor(TargetActor);
    SceneSubsystem->RebuildScene();
    return !HasAnyErrors();
}

#endif
