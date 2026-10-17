#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "RGLSceneSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLSceneSubsystemRegistrationTest,
    "RGL.Scene.StaticMeshRegistration",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRGLSceneSubsystemRegistrationTest::RunTest(const FString& Parameters)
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
    TestNotNull(TEXT("Engine cube mesh is available"), CubeMesh);
    URGLSceneSubsystem* Subsystem = World->GetSubsystem<URGLSceneSubsystem>();
    TestNotNull(TEXT("RGL scene subsystem exists"), Subsystem);

    AActor* FirstActor = World->SpawnActor<AActor>();
    UStaticMeshComponent* FirstComponent = NewObject<UStaticMeshComponent>(FirstActor);
    FirstActor->SetRootComponent(FirstComponent);
    FirstComponent->SetStaticMesh(CubeMesh);
    FirstComponent->RegisterComponent();

    AActor* SecondActor = World->SpawnActor<AActor>();
    UStaticMeshComponent* SecondComponent = NewObject<UStaticMeshComponent>(SecondActor);
    SecondActor->SetRootComponent(SecondComponent);
    SecondComponent->SetStaticMesh(CubeMesh);
    SecondComponent->RegisterComponent();

    if (Subsystem != nullptr && CubeMesh != nullptr)
    {
        const FRGLSceneRegistrationStats Stats = Subsystem->RebuildScene();
        TestTrue(TEXT("World scan registers both test components"),
            Subsystem->GetEntityId(FirstComponent) > 0 && Subsystem->GetEntityId(SecondComponent) > 0);
        TestTrue(TEXT("World scan reports registered entities"), Stats.RegisteredEntities >= 2);
        TestTrue(TEXT("Identical assets reference one cached RGL mesh"),
            Subsystem->GetMeshReferenceCount(CubeMesh) >= 2);

        const int32 FirstId = Subsystem->GetEntityId(FirstComponent);
        TestTrue(TEXT("Entity ID is assigned"), FirstId > 0);
        TestEqual(TEXT("Entity ID reverse lookup resolves the component"), Subsystem->FindComponentByEntityId(FirstId), FirstComponent);

        FirstComponent->SetWorldLocation(FVector(100.0, 200.0, 300.0));
        Subsystem->SynchronizeTransforms();
        FTransform SynchronizedTransform;
        TestTrue(TEXT("Transform synchronization updates the cached RGL source transform"),
            Subsystem->GetLastSynchronizedTransform(FirstComponent, SynchronizedTransform));
        TestTrue(TEXT("Synchronized transform equals the component transform"),
            SynchronizedTransform.Equals(FirstComponent->GetComponentTransform()));

        const int32 SharedReferenceCount = Subsystem->GetMeshReferenceCount(CubeMesh);
        TestTrue(TEXT("First component unregisters"), Subsystem->UnregisterStaticMeshComponent(FirstComponent));
        TestEqual(TEXT("Shared mesh reference count decreases"),
            Subsystem->GetMeshReferenceCount(CubeMesh), SharedReferenceCount - 1);
        TestTrue(TEXT("Second component unregisters"), Subsystem->UnregisterStaticMeshComponent(SecondComponent));
        TestEqual(TEXT("Second unregister decreases the reference count again"),
            Subsystem->GetMeshReferenceCount(CubeMesh), SharedReferenceCount - 2);
    }

    if (IsValid(FirstActor))
    {
        World->DestroyActor(FirstActor);
    }
    if (IsValid(SecondActor))
    {
        World->DestroyActor(SecondActor);
    }
    if (Subsystem != nullptr)
    {
        Subsystem->RebuildScene();
    }
    return !HasAnyErrors();
}

#endif
