#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "RGLAPI.h"
#include "RGLCoordinateConverter.h"
#include "RGLSceneSubsystem.h"

namespace
{
rgl_mat3x4f MakeForwardRay()
{
    // RGL rays travel along local +Z; this basis points +Z along Unreal +X.
    return {{{0.0f, 0.0f, 1.0f, 0.0f},
             {1.0f, 0.0f, 0.0f, 0.0f},
             {0.0f, 1.0f, 0.0f, 0.0f}}};
}

struct FReturnSample
{
    TArray<float> Distances;
    TArray<uint8> Types;
};

bool CheckRGL(FAutomationTestBase& Test, const rgl_status_t Status, const TCHAR* Operation)
{
    if (Status == RGL_SUCCESS)
    {
        return true;
    }
    const char* Error = nullptr;
    rgl_get_last_error_string(&Error);
    Test.AddError(FString::Printf(TEXT("%s failed: %s"), Operation,
        Error != nullptr ? UTF8_TO_TCHAR(Error) : TEXT("unknown RGL error")));
    return false;
}

bool CaptureReturns(FAutomationTestBase& Test, rgl_node_t RaytraceNode, rgl_node_t RaysNode,
    rgl_node_t YieldNode, const rgl_return_mode_t Mode, FReturnSample& OutSample)
{
    OutSample.Distances.Reset();
    OutSample.Types.Reset();
    if (!CheckRGL(Test, rgl_node_raytrace_configure_return_mode(RaytraceNode, Mode),
            TEXT("configure return mode")) ||
        !CheckRGL(Test, rgl_graph_run(RaysNode), TEXT("run return-mode graph")))
    {
        return false;
    }

    int32 Count = 0;
    int32 ElementSize = 0;
    if (!CheckRGL(Test, rgl_graph_get_result_size(YieldNode, RGL_FIELD_DISTANCE_F32,
            &Count, &ElementSize), TEXT("get return count")))
    {
        return false;
    }
    OutSample.Distances.SetNumUninitialized(Count);
    OutSample.Types.SetNumUninitialized(Count);
    return Count == 0 ||
        (CheckRGL(Test, rgl_graph_get_result_data(YieldNode, RGL_FIELD_DISTANCE_F32,
            OutSample.Distances.GetData()), TEXT("get return distances")) &&
         CheckRGL(Test, rgl_graph_get_result_data(YieldNode, RGL_FIELD_RETURN_TYPE_U8,
            OutSample.Types.GetData()), TEXT("get return types")));
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLReturnModeSelectionTest,
    "RGL.Sensor.ReturnModeCandidateSelection",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRGLReturnModeSelectionTest::RunTest(const FString& Parameters)
{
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
    URGLSceneSubsystem* SceneSubsystem = World->GetSubsystem<URGLSceneSubsystem>();
    TestNotNull(TEXT("Engine cube mesh is available"), CubeMesh);
    TestNotNull(TEXT("RGL scene subsystem exists"), SceneSubsystem);
    if (CubeMesh == nullptr || SceneSubsystem == nullptr)
    {
        return false;
    }

    // Keep this fixture away from benchmark geometry. A narrow foreground target
    // only covers the beam centre; the large rear wall covers the remaining footprint.
    const FVector SensorLocation(0.0, 100000.0, 5000.0);
    auto SpawnTarget = [&](const TCHAR* Name, const FVector& Location, const FVector& Scale)
    {
        AActor* Actor = World->SpawnActor<AActor>();
        Actor->Rename(Name);
        UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(Actor);
        Actor->SetRootComponent(Component);
        Component->SetStaticMesh(CubeMesh);
        Component->RegisterComponent();
        Actor->SetActorLocation(Location);
        Actor->SetActorScale3D(Scale);
        return Actor;
    };

    AActor* Foreground = SpawnTarget(TEXT("RGLReturnForeground"),
        SensorLocation + FVector(500.0, 0.0, 0.0), FVector(0.05, 0.03, 0.03));
    AActor* Background = SpawnTarget(TEXT("RGLReturnBackground"),
        SensorLocation + FVector(1000.0, 0.0, 0.0), FVector(0.05, 5.0, 5.0));
    SceneSubsystem->RebuildScene();
    SceneSubsystem->SynchronizeTransforms();

    rgl_node_t RaysNode = nullptr;
    rgl_node_t TransformNode = nullptr;
    rgl_node_t RangeNode = nullptr;
    rgl_node_t RaytraceNode = nullptr;
    rgl_node_t CompactNode = nullptr;
    rgl_node_t YieldNode = nullptr;
    const rgl_mat3x4f Ray = MakeForwardRay();
    const rgl_mat3x4f SensorTransform = FRGLCoordinateConverter::Transform(
        FTransform(FRotator::ZeroRotator, SensorLocation));
    const rgl_vec2f Range = {{0.1f, 100.0f}};
    const rgl_field_t Fields[] = {RGL_FIELD_DISTANCE_F32, RGL_FIELD_RETURN_TYPE_U8};

    const bool bGraphBuilt =
        CheckRGL(*this, rgl_node_rays_from_mat3x4f(&RaysNode, &Ray, 1), TEXT("create test ray")) &&
        CheckRGL(*this, rgl_node_rays_transform(&TransformNode, &SensorTransform), TEXT("transform test ray")) &&
        CheckRGL(*this, rgl_node_rays_set_range(&RangeNode, &Range, 1), TEXT("set test range")) &&
        CheckRGL(*this, rgl_node_raytrace(&RaytraceNode, nullptr), TEXT("create test raytrace")) &&
        CheckRGL(*this, rgl_node_raytrace_configure_beam_divergence(RaytraceNode,
            FMath::DegreesToRadians(1.0f), FMath::DegreesToRadians(1.0f)), TEXT("set test divergence")) &&
        CheckRGL(*this, rgl_node_raytrace_configure_default_intensity(RaytraceNode, 100.0f),
            TEXT("set test intensity")) &&
        CheckRGL(*this, rgl_node_points_compact_by_field(&CompactNode, RGL_FIELD_IS_HIT_I32),
            TEXT("compact test hits")) &&
        CheckRGL(*this, rgl_node_points_yield(&YieldNode, Fields, UE_ARRAY_COUNT(Fields)),
            TEXT("create return yield")) &&
        CheckRGL(*this, rgl_graph_node_add_child(RaysNode, TransformNode), TEXT("link rays to transform")) &&
        CheckRGL(*this, rgl_graph_node_add_child(TransformNode, RangeNode), TEXT("link transform to range")) &&
        CheckRGL(*this, rgl_graph_node_add_child(RangeNode, RaytraceNode), TEXT("link range to raytrace")) &&
        CheckRGL(*this, rgl_graph_node_add_child(RaytraceNode, CompactNode), TEXT("link raytrace to compact")) &&
        CheckRGL(*this, rgl_graph_node_add_child(CompactNode, YieldNode), TEXT("link compact to yield"));

    FReturnSample First;
    FReturnSample Last;
    FReturnSample Dual;
    if (bGraphBuilt)
    {
        CaptureReturns(*this, RaytraceNode, RaysNode, YieldNode, RGL_RETURN_FIRST, First);
        CaptureReturns(*this, RaytraceNode, RaysNode, YieldNode, RGL_RETURN_LAST, Last);
        CaptureReturns(*this, RaytraceNode, RaysNode, YieldNode, RGL_RETURN_FIRST_LAST, Dual);

        AddInfo(FString::Printf(
            TEXT("Candidate selection: divergence=1.0deg First=%s Last=%s DualCount=%d DualTypes=%s"),
            First.Distances.Num() == 1 ? *FString::Printf(TEXT("%.4fm"), First.Distances[0]) : TEXT("missing"),
            Last.Distances.Num() == 1 ? *FString::Printf(TEXT("%.4fm"), Last.Distances[0]) : TEXT("missing"),
            Dual.Distances.Num(),
            Dual.Types.Num() == 2 ?
                *FString::Printf(TEXT("[%u,%u]"), Dual.Types[0], Dual.Types[1]) : TEXT("unexpected")));

        TestEqual(TEXT("First mode selects one candidate"), First.Distances.Num(), 1);
        TestEqual(TEXT("Last mode selects one candidate"), Last.Distances.Num(), 1);
        TestEqual(TEXT("First + Last mode selects two candidates"), Dual.Distances.Num(), 2);
        if (First.Distances.Num() == 1 && Last.Distances.Num() == 1)
        {
            TestTrue(TEXT("First candidate is nearer than the Last candidate"),
                First.Distances[0] < Last.Distances[0]);
            TestTrue(TEXT("First candidate comes from the approximately 5 m foreground target"),
                FMath::IsNearlyEqual(First.Distances[0], 4.975f, 0.15f));
            TestTrue(TEXT("Last candidate comes from the approximately 10 m background target"),
                FMath::IsNearlyEqual(Last.Distances[0], 9.975f, 0.15f));
        }
        if (First.Types.Num() == 1)
        {
            TestEqual(TEXT("First mode labels its result as FIRST"), First.Types[0],
                static_cast<uint8>(RGL_RETURN_TYPE_FIRST));
        }
        if (Last.Types.Num() == 1)
        {
            TestEqual(TEXT("Last mode labels its result as LAST"), Last.Types[0],
                static_cast<uint8>(RGL_RETURN_TYPE_LAST));
        }
        if (Dual.Types.Num() == 2)
        {
            TestTrue(TEXT("Dual output contains a FIRST return"),
                Dual.Types.Contains(static_cast<uint8>(RGL_RETURN_TYPE_FIRST)));
            TestTrue(TEXT("Dual output contains a LAST return"),
                Dual.Types.Contains(static_cast<uint8>(RGL_RETURN_TYPE_LAST)));
        }
    }

    if (RaysNode != nullptr)
    {
        rgl_graph_destroy(RaysNode);
    }
    World->DestroyActor(Foreground);
    World->DestroyActor(Background);
    SceneSubsystem->RebuildScene();
    return bGraphBuilt && !HasAnyErrors();
}

#endif
