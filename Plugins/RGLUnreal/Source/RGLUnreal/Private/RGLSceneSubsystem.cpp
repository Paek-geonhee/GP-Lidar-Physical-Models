#include "RGLSceneSubsystem.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "RGLCoordinateConverter.h"
#include "RGLUnrealModule.h"
#include "StaticMeshResources.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

DEFINE_LOG_CATEGORY_STATIC(LogRGLScene, Log, All);

namespace
{
bool IsMergedMesh(const UStaticMesh* StaticMesh)
{
    return StaticMesh != nullptr && StaticMesh->GetPathName().StartsWith(TEXT("/Game/Merged/"));
}

void GetMeshGeometryCounts(const UStaticMesh* StaticMesh, uint32& OutVertexCount, int32& OutTriangleCount)
{
    OutVertexCount = 0;
    OutTriangleCount = 0;
    const FStaticMeshRenderData* RenderData = StaticMesh != nullptr ? StaticMesh->GetRenderData() : nullptr;
    if (RenderData != nullptr && !RenderData->LODResources.IsEmpty())
    {
        const FStaticMeshLODResources& LOD = RenderData->LODResources[0];
        OutVertexCount = LOD.VertexBuffers.PositionVertexBuffer.GetNumVertices();
        OutTriangleCount = LOD.IndexBuffer.GetNumIndices() / 3;
    }
}
}

bool URGLSceneSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE ||
        WorldType == EWorldType::Editor || WorldType == EWorldType::EditorPreview;
}

void URGLSceneSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    const FRGLSceneRegistrationStats Stats = RebuildScene();
    UE_LOG(LogRGLScene, Log, TEXT("RGL scene initialized: %d entities, %d shared meshes, %d skipped, %d failed"),
        Stats.RegisteredEntities, Stats.CachedMeshes, Stats.SkippedComponents, Stats.FailedComponents);
}

void URGLSceneSubsystem::Deinitialize()
{
    ClearScene();
    Super::Deinitialize();
}

void URGLSceneSubsystem::Tick(const float DeltaTime)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Scene_SynchronizeTransforms);
    SynchronizeTransforms();
}

TStatId URGLSceneSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(URGLSceneSubsystem, STATGROUP_Tickables);
}

FRGLSceneRegistrationStats URGLSceneSubsystem::RebuildScene()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Scene_Rebuild);
    ClearScene();
    FRGLSceneRegistrationStats Stats;

    if (!FRGLUnrealModule::Get().EnsureNativeLibraryLoaded())
    {
        UE_LOG(LogRGLScene, Error,
            TEXT("RGL scene registration skipped because the native runtime is unavailable. "
                 "Check LogRGLUnreal for runtime bootstrap diagnostics."));
        return Stats;
    }

    UWorld* World = GetWorld();
    if (World == nullptr)
    {
        return Stats;
    }

    for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
    {
        TInlineComponentArray<UStaticMeshComponent*> Components(*ActorIt);
        for (UStaticMeshComponent* Component : Components)
        {
            UStaticMesh* StaticMesh = Component != nullptr ? Component->GetStaticMesh() : nullptr;
            if (Component == nullptr || Component->IsA<UInstancedStaticMeshComponent>() ||
                StaticMesh == nullptr || !Component->IsRegistered())
            {
                if (IsMergedMesh(StaticMesh))
                {
                    const TCHAR* Reason = Component->IsA<UInstancedStaticMeshComponent>() ? TEXT("instanced components are unsupported") :
                        !Component->IsRegistered() ? TEXT("component is not registered") : TEXT("invalid component or mesh");
                    UE_LOG(LogRGLScene, Warning,
                        TEXT("[MergedMesh] SKIPPED actor=%s component=%s mesh=%s reason=%s"),
                        *GetNameSafe(Component->GetOwner()), *GetNameSafe(Component), *GetPathNameSafe(StaticMesh), Reason);
                }
                ++Stats.SkippedComponents;
                continue;
            }

            if (!RegisterStaticMeshComponent(Component))
            {
                if (IsMergedMesh(StaticMesh))
                {
                    UE_LOG(LogRGLScene, Error,
                        TEXT("[MergedMesh] FAILED actor=%s component=%s mesh=%s"),
                        *GetNameSafe(Component->GetOwner()), *GetNameSafe(Component), *StaticMesh->GetPathName());
                }
                ++Stats.FailedComponents;
            }
        }
    }

    Stats.RegisteredEntities = Entities.Num();
    Stats.CachedMeshes = MeshCache.Num();
    return Stats;
}

bool URGLSceneSubsystem::RegisterStaticMeshComponent(UStaticMeshComponent* Component)
{
    if (!IsValid(Component) || Component->GetWorld() != GetWorld() || Component->GetStaticMesh() == nullptr ||
        Component->IsA<UInstancedStaticMeshComponent>())
    {
        return false;
    }

    const TWeakObjectPtr<UStaticMeshComponent> ComponentKey(Component);
    if (Entities.Contains(ComponentKey))
    {
        return true;
    }

    UStaticMesh* StaticMesh = Component->GetStaticMesh();
    const TObjectKey<UStaticMesh> MeshKey(StaticMesh);
    FMeshEntry* MeshEntry = MeshCache.Find(MeshKey);
    if (MeshEntry == nullptr)
    {
        rgl_mesh_t MeshHandle = nullptr;
        if (!CreateMesh(StaticMesh, MeshHandle))
        {
            return false;
        }
        MeshEntry = &MeshCache.Add(MeshKey, {MeshHandle, 0});
    }

    rgl_entity_t EntityHandle = nullptr;
    if (!CheckRGL(rgl_entity_create(&EntityHandle, nullptr, MeshEntry->Handle), TEXT("rgl_entity_create")))
    {
        if (MeshEntry->ReferenceCount == 0)
        {
            rgl_mesh_destroy(MeshEntry->Handle);
            MeshCache.Remove(MeshKey);
        }
        return false;
    }

    const int32 EntityId = NextEntityId++;
    const rgl_mat3x4f Transform = FRGLCoordinateConverter::Transform(Component->GetComponentTransform());
    if (!CheckRGL(rgl_entity_set_id(EntityHandle, EntityId), TEXT("rgl_entity_set_id")) ||
        !CheckRGL(rgl_entity_set_transform(EntityHandle, &Transform), TEXT("rgl_entity_set_transform")))
    {
        rgl_entity_destroy(EntityHandle);
        if (MeshEntry->ReferenceCount == 0)
        {
            rgl_mesh_destroy(MeshEntry->Handle);
            MeshCache.Remove(MeshKey);
        }
        return false;
    }

    ++MeshEntry->ReferenceCount;
    Entities.Add(ComponentKey, {EntityHandle, MeshKey, EntityId, Component->GetComponentTransform()});
    ComponentsByEntityId.Add(EntityId, ComponentKey);

    if (IsMergedMesh(StaticMesh))
    {
        uint32 VertexCount = 0;
        int32 TriangleCount = 0;
        GetMeshGeometryCounts(StaticMesh, VertexCount, TriangleCount);
        UE_LOG(LogRGLScene, Display,
            TEXT("[MergedMesh] REGISTERED entity=%d actor=%s component=%s mesh=%s vertices=%u triangles=%d transform=%s"),
            EntityId, *GetNameSafe(Component->GetOwner()), *GetNameSafe(Component), *StaticMesh->GetPathName(),
            VertexCount, TriangleCount, *Component->GetComponentTransform().ToHumanReadableString());
    }
    return true;
}

bool URGLSceneSubsystem::UnregisterStaticMeshComponent(UStaticMeshComponent* Component)
{
    const TWeakObjectPtr<UStaticMeshComponent> ComponentKey(Component);
    FEntityEntry Entry;
    if (!Entities.RemoveAndCopyValue(ComponentKey, Entry))
    {
        return false;
    }

    ComponentsByEntityId.Remove(Entry.EntityId);
    CheckRGL(rgl_entity_destroy(Entry.Handle), TEXT("rgl_entity_destroy"));
    ReleaseMesh(Entry.MeshKey);
    return true;
}

void URGLSceneSubsystem::SynchronizeTransforms()
{
    TArray<TWeakObjectPtr<UStaticMeshComponent>> StaleComponents;
    for (TPair<TWeakObjectPtr<UStaticMeshComponent>, FEntityEntry>& Pair : Entities)
    {
        UStaticMeshComponent* Component = Pair.Key.Get();
        if (!IsValid(Component) || !Component->IsRegistered())
        {
            StaleComponents.Add(Pair.Key);
            continue;
        }

        const FTransform CurrentTransform = Component->GetComponentTransform();
        if (!CurrentTransform.Equals(Pair.Value.LastTransform))
        {
            const rgl_mat3x4f RGLTransform = FRGLCoordinateConverter::Transform(CurrentTransform);
            if (CheckRGL(rgl_entity_set_transform(Pair.Value.Handle, &RGLTransform), TEXT("rgl_entity_set_transform")))
            {
                Pair.Value.LastTransform = CurrentTransform;
            }
        }
    }

    for (const TWeakObjectPtr<UStaticMeshComponent>& ComponentKey : StaleComponents)
    {
        FEntityEntry Entry;
        if (Entities.RemoveAndCopyValue(ComponentKey, Entry))
        {
            ComponentsByEntityId.Remove(Entry.EntityId);
            CheckRGL(rgl_entity_destroy(Entry.Handle), TEXT("rgl_entity_destroy"));
            ReleaseMesh(Entry.MeshKey);
        }
    }
}

int32 URGLSceneSubsystem::GetEntityId(const UStaticMeshComponent* Component) const
{
    if (const FEntityEntry* Entry = Entities.Find(TWeakObjectPtr<UStaticMeshComponent>(const_cast<UStaticMeshComponent*>(Component))))
    {
        return Entry->EntityId;
    }
    return INDEX_NONE;
}

UStaticMeshComponent* URGLSceneSubsystem::FindComponentByEntityId(const int32 EntityId) const
{
    if (const TWeakObjectPtr<UStaticMeshComponent>* Component = ComponentsByEntityId.Find(EntityId))
    {
        return Component->Get();
    }
    return nullptr;
}

int32 URGLSceneSubsystem::GetMeshReferenceCount(const UStaticMesh* StaticMesh) const
{
    if (const FMeshEntry* Entry = MeshCache.Find(TObjectKey<UStaticMesh>(const_cast<UStaticMesh*>(StaticMesh))))
    {
        return Entry->ReferenceCount;
    }
    return 0;
}

bool URGLSceneSubsystem::GetLastSynchronizedTransform(
    const UStaticMeshComponent* Component, FTransform& OutTransform) const
{
    if (const FEntityEntry* Entry = Entities.Find(
        TWeakObjectPtr<UStaticMeshComponent>(const_cast<UStaticMeshComponent*>(Component))))
    {
        OutTransform = Entry->LastTransform;
        return true;
    }
    return false;
}

bool URGLSceneSubsystem::CreateMesh(UStaticMesh* StaticMesh, rgl_mesh_t& OutMesh) const
{
    const FStaticMeshRenderData* RenderData = StaticMesh != nullptr ? StaticMesh->GetRenderData() : nullptr;
    if (RenderData == nullptr || RenderData->LODResources.IsEmpty())
    {
        UE_LOG(LogRGLScene, Warning, TEXT("Static mesh %s has no render LOD data"), *GetNameSafe(StaticMesh));
        return false;
    }

    const FStaticMeshLODResources& LOD = RenderData->LODResources[0];
    const uint32 VertexCount = LOD.VertexBuffers.PositionVertexBuffer.GetNumVertices();
    const FIndexArrayView IndexView = LOD.IndexBuffer.GetArrayView();
    if (VertexCount == 0 || IndexView.Num() < 3 || IndexView.Num() % 3 != 0)
    {
        UE_LOG(LogRGLScene, Warning, TEXT("Static mesh %s has invalid LOD0 geometry"), *GetNameSafe(StaticMesh));
        return false;
    }

    TArray<rgl_vec3f> Vertices;
    Vertices.Reserve(VertexCount);
    for (uint32 VertexIndex = 0; VertexIndex < VertexCount; ++VertexIndex)
    {
        Vertices.Add(FRGLCoordinateConverter::Position(LOD.VertexBuffers.PositionVertexBuffer.VertexPosition(VertexIndex)));
    }

    TArray<rgl_vec3i> Triangles;
    Triangles.Reserve(IndexView.Num() / 3);
    for (int32 Index = 0; Index < IndexView.Num(); Index += 3)
    {
        Triangles.Add({{static_cast<int32>(IndexView[Index]), static_cast<int32>(IndexView[Index + 1]), static_cast<int32>(IndexView[Index + 2])}});
    }

    return CheckRGL(rgl_mesh_create(&OutMesh, Vertices.GetData(), Vertices.Num(), Triangles.GetData(), Triangles.Num()),
        TEXT("rgl_mesh_create"));
}

void URGLSceneSubsystem::ReleaseMesh(const TObjectKey<UStaticMesh>& MeshKey)
{
    FMeshEntry* MeshEntry = MeshCache.Find(MeshKey);
    if (MeshEntry != nullptr && --MeshEntry->ReferenceCount <= 0)
    {
        CheckRGL(rgl_mesh_destroy(MeshEntry->Handle), TEXT("rgl_mesh_destroy"));
        MeshCache.Remove(MeshKey);
    }
}

void URGLSceneSubsystem::ClearScene()
{
    for (const TPair<TWeakObjectPtr<UStaticMeshComponent>, FEntityEntry>& Pair : Entities)
    {
        CheckRGL(rgl_entity_destroy(Pair.Value.Handle), TEXT("rgl_entity_destroy"));
    }
    for (const TPair<TObjectKey<UStaticMesh>, FMeshEntry>& Pair : MeshCache)
    {
        CheckRGL(rgl_mesh_destroy(Pair.Value.Handle), TEXT("rgl_mesh_destroy"));
    }
    Entities.Empty();
    ComponentsByEntityId.Empty();
    MeshCache.Empty();
    NextEntityId = 1;
}

bool URGLSceneSubsystem::CheckRGL(const rgl_status_t Status, const TCHAR* Operation)
{
    if (Status == RGL_SUCCESS)
    {
        return true;
    }
    const char* Error = nullptr;
    rgl_get_last_error_string(&Error);
    UE_LOG(LogRGLScene, Error, TEXT("%s failed: %s"), Operation,
        Error != nullptr ? UTF8_TO_TCHAR(Error) : TEXT("Unknown RGL error"));
    return false;
}
