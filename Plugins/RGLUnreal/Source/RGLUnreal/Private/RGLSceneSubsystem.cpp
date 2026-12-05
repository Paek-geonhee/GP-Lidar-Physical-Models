#include "RGLSceneSubsystem.h"
#include "RGLSceneMeshRegistry.h"
#include "RGLDivergence/MeshGuided/RGLBeamWorldIndex.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "RGLCoordinateConverter.h"
#include "RGLUnrealModule.h"
#include "RGLCaptureRuntime.h"
#include "RGLidarSensorComponent.h"
#include "RGLUnifiedLidarSubsystem.h"
#include "Misc/ScopeLock.h"
#include "StaticMeshResources.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

DEFINE_LOG_CATEGORY_STATIC(LogRGLScene, Log, All);

namespace
{
bool IsMergedMesh(const UStaticMesh *StaticMesh)
{
    return StaticMesh != nullptr && StaticMesh->GetPathName().StartsWith(TEXT("/Game/Merged/"));
}

void GetMeshGeometryCounts(const UStaticMesh *StaticMesh, uint32 &OutVertexCount, int32 &OutTriangleCount)
{
    OutVertexCount = 0;
    OutTriangleCount = 0;
    const FStaticMeshRenderData *RenderData = StaticMesh != nullptr ? StaticMesh->GetRenderData() : nullptr;
    if (RenderData != nullptr && !RenderData->LODResources.IsEmpty())
    {
        const FStaticMeshLODResources &LOD = RenderData->LODResources[0];
        OutVertexCount = LOD.VertexBuffers.PositionVertexBuffer.GetNumVertices();
        OutTriangleCount = LOD.IndexBuffer.GetNumIndices() / 3;
    }
}
}

bool URGLSceneSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::Editor ||
           WorldType == EWorldType::EditorPreview;
}

void URGLSceneSubsystem::OnWorldBeginPlay(UWorld &InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    const FRGLSceneRegistrationStats Stats = RebuildScene();
    UE_LOG(LogRGLScene, Log, TEXT("RGL scene initialized: %d entities, %d shared meshes, %d skipped, %d failed"),
           Stats.RegisteredEntities, Stats.CachedMeshes, Stats.SkippedComponents, Stats.FailedComponents);
}

void URGLSceneSubsystem::Deinitialize()
{
    // Drain outside the native lock: workers need the same lock to finish.
    if (auto *World = GetWorld())
    {
        for (TActorIterator<AActor> It(World); It; ++It)
        {
            TInlineComponentArray<URGLidarSensorComponent *> Sensors(*It);
            for (auto *Sensor : Sensors)
            {
                Sensor->StopSensor();
            }
        }
        if (auto *Unified = World->GetSubsystem<URGLUnifiedLidarSubsystem>())
        {
            Unified->WaitForPendingScan();
        }
    }
    FScopeLock NativeLock(&RGLNativeMutex());
    ClearScene();
    WorldBeamCache.Reset();
    Super::Deinitialize();
}

FRGLSceneRegistrationStats URGLSceneSubsystem::RebuildScene()
{
    FScopeLock NativeLock(&RGLNativeMutex());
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

    UWorld *World = GetWorld();
    if (World == nullptr)
    {
        return Stats;
    }

    for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
    {
        TInlineComponentArray<UStaticMeshComponent *> Components(*ActorIt);
        for (UStaticMeshComponent *Component : Components)
        {
            UStaticMesh *StaticMesh = Component != nullptr ? Component->GetStaticMesh() : nullptr;
            if (Component == nullptr || Component->IsA<UInstancedStaticMeshComponent>() || StaticMesh == nullptr ||
                !Component->IsRegistered())
            {
                if (IsMergedMesh(StaticMesh))
                {
                    const TCHAR *Reason = Component->IsA<UInstancedStaticMeshComponent>()
                                              ? TEXT("instanced components are unsupported")
                                          : !Component->IsRegistered() ? TEXT("component is not registered")
                                                                       : TEXT("invalid component or mesh");
                    UE_LOG(LogRGLScene, Warning, TEXT("[MergedMesh] SKIPPED actor=%s component=%s mesh=%s reason=%s"),
                           *GetNameSafe(Component->GetOwner()), *GetNameSafe(Component), *GetPathNameSafe(StaticMesh),
                           Reason);
                }
                ++Stats.SkippedComponents;
                continue;
            }

            if (!RegisterStaticMeshComponent(Component))
            {
                if (IsMergedMesh(StaticMesh))
                {
                    UE_LOG(LogRGLScene, Error, TEXT("[MergedMesh] FAILED actor=%s component=%s mesh=%s"),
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

bool URGLSceneSubsystem::RegisterStaticMeshComponent(UStaticMeshComponent *Component)
{
    FScopeLock NativeLock(&RGLNativeMutex());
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

    UStaticMesh *StaticMesh = Component->GetStaticMesh();
    const TObjectKey<UStaticMesh> MeshKey(StaticMesh);
    FMeshEntry *MeshEntry = MeshCache.Find(MeshKey);
    if (MeshEntry == nullptr)
    {
        rgl_mesh_t MeshHandle = nullptr;
        TSharedPtr<const FMeshGuidedMesh, ESPMode::ThreadSafe> Topology;
        if (!CreateMesh(StaticMesh, MeshHandle, Topology))
        {
            return false;
        }
        MeshEntry = &MeshCache.Add(MeshKey, {MeshHandle, 0, Topology});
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
    if (!MeshRegistry)
        MeshRegistry = MakeShared<FRGLSceneMeshRegistry, ESPMode::ThreadSafe>();
    MeshRegistry->Register(Component);
    ComponentsByEntityId.Add(EntityId, ComponentKey);
    RGLSceneGeneration()->fetch_add(1);

    if (IsMergedMesh(StaticMesh))
    {
        uint32 VertexCount = 0;
        int32 TriangleCount = 0;
        GetMeshGeometryCounts(StaticMesh, VertexCount, TriangleCount);
        UE_LOG(LogRGLScene, Display,
               TEXT("[MergedMesh] REGISTERED entity=%d actor=%s component=%s mesh=%s vertices=%u triangles=%d "
                    "transform=%s"),
               EntityId, *GetNameSafe(Component->GetOwner()), *GetNameSafe(Component), *StaticMesh->GetPathName(),
               VertexCount, TriangleCount, *Component->GetComponentTransform().ToHumanReadableString());
    }
    return true;
}

bool URGLSceneSubsystem::UnregisterStaticMeshComponent(UStaticMeshComponent *Component)
{
    FScopeLock NativeLock(&RGLNativeMutex());
    const bool bRemoved = RemoveEntity(Component);
    if (bRemoved)
        RGLSceneGeneration()->fetch_add(1);
    return bRemoved;
}

bool URGLSceneSubsystem::RemoveEntity(TWeakObjectPtr<UStaticMeshComponent> ComponentKey)
{
    FEntityEntry Entry;
    if (!Entities.RemoveAndCopyValue(ComponentKey, Entry))
    {
        return false;
    }

    ComponentsByEntityId.Remove(Entry.EntityId);
    if (MeshRegistry)
        MeshRegistry->Remove(ComponentKey);
    CheckRGL(rgl_entity_destroy(Entry.Handle), TEXT("rgl_entity_destroy"));
    ReleaseMesh(Entry.MeshKey);
    return true;
}

bool URGLSceneSubsystem::FlushDeferredMeshTransforms()
{
    if (!MeshRegistry)
        return true;
    check(IsInGameThread());
    TSet<FRGLSceneMeshRegistry::FKey> Pending;
    TArray<FRGLSceneMeshRegistry::FKey> Stale;
    int32 DynamicCount = 0;
    MeshRegistry->Gather(Pending, Stale, DynamicCount);
    if (Pending.IsEmpty() && Stale.IsEmpty())
        return true;
    FScopeLock NativeLock(&RGLNativeMutex());
    bool bOk = true;
    int32 Applied = 0;
    for (const auto &Key : Pending)
    {
        auto *Entry = Entities.Find(Key);
        auto *Component = Key.Get();
        if (!Entry || !Component)
            continue;
        const FTransform Pose = Component->GetComponentTransform();
        if (Pose.Equals(Entry->LastTransform))
            continue;
        const auto NativePose = FRGLCoordinateConverter::Transform(Pose);
        if (!CheckRGL(rgl_entity_set_transform(Entry->Handle, &NativePose), TEXT("deferred entity transform")))
        {
            MeshRegistry->MarkDirty(Key);
            bOk = false;
            continue;
        }
        Entry->LastTransform = Pose;
        ++Entry->AppliedPoseRevision;
        ++Applied;
    }
    int32 Removed = 0;
    for (const auto &Key : Stale)
        Removed += RemoveEntity(Key);
    if (Applied || Removed)
        RGLSceneGeneration()->fetch_add(1);
    UE_LOG(LogRGLScene, Verbose, TEXT("Deferred mesh flush static=%d dynamic=%d pending=%d applied=%d removed=%d"),
           Entities.Num() - DynamicCount, DynamicCount, Pending.Num(), Applied, Removed);
    return bOk;
}

void URGLSceneSubsystem::SynchronizeTransforms()
{
    FlushDeferredMeshTransforms();
}

int32 URGLSceneSubsystem::GetEntityId(const UStaticMeshComponent *Component) const
{
    if (const FEntityEntry *Entry =
            Entities.Find(TWeakObjectPtr<UStaticMeshComponent>(const_cast<UStaticMeshComponent *>(Component))))
    {
        return Entry->EntityId;
    }
    return INDEX_NONE;
}

UStaticMeshComponent *URGLSceneSubsystem::FindComponentByEntityId(const int32 EntityId) const
{
    if (const TWeakObjectPtr<UStaticMeshComponent> *Component = ComponentsByEntityId.Find(EntityId))
    {
        return Component->Get();
    }
    return nullptr;
}

int32 URGLSceneSubsystem::GetMeshReferenceCount(const UStaticMesh *StaticMesh) const
{
    if (const FMeshEntry *Entry = MeshCache.Find(TObjectKey<UStaticMesh>(const_cast<UStaticMesh *>(StaticMesh))))
    {
        return Entry->ReferenceCount;
    }
    return 0;
}

bool URGLSceneSubsystem::GetLastSynchronizedTransform(const UStaticMeshComponent *Component,
                                                      FTransform &OutTransform) const
{
    if (const FEntityEntry *Entry =
            Entities.Find(TWeakObjectPtr<UStaticMeshComponent>(const_cast<UStaticMeshComponent *>(Component))))
    {
        OutTransform = Entry->LastTransform;
        return true;
    }
    return false;
}

FRGLDivergenceSceneSnapshot URGLSceneSubsystem::CaptureDivergenceSnapshot()
{
    check(IsInGameThread());
    FScopeLock NativeLock(&RGLNativeMutex());
    const bool RebuildValid = FlushDeferredMeshTransforms();
    FRGLDivergenceSceneSnapshot Out;
    Out.LiveGeneration = RGLSceneGeneration();
    Out.Generation = Out.LiveGeneration->load();
    if (!RebuildValid)
    {
        Out.LiveGeneration.Reset();
    }
    if (RebuildValid)
    {
        if (!WorldBeamCache)
            WorldBeamCache = MakeShared<FRGLBeamWorldCache, ESPMode::ThreadSafe>();
        Out.WorldCache = WorldBeamCache;
    }
    for (const auto &Pair : Entities)
    {
        auto *Mesh = MeshCache.Find(Pair.Value.MeshKey);
        if (Mesh)
        {
            FRGLDivergenceEntitySnapshot Entry;
            Entry.LocalToWorld = Pair.Value.LastTransform;
            Entry.AppliedPoseRevision = Pair.Value.AppliedPoseRevision;
            if (const UStaticMesh *Asset = Pair.Value.MeshKey.ResolveObjectPtr())
            {
                Entry.MeshAssetPath = Asset->GetPathName();
                Entry.WorldBounds = Asset->GetBounds().GetBox().TransformBy(Entry.LocalToWorld);
            }
            Entry.Mesh = Mesh->Topology;
            Out.Entities.Add(Pair.Value.EntityId, MoveTemp(Entry));
        }
    }
    return Out;
}

bool URGLSceneSubsystem::CreateMesh(UStaticMesh *StaticMesh, rgl_mesh_t &OutMesh,
                                    TSharedPtr<const FMeshGuidedMesh, ESPMode::ThreadSafe> &OutTopology) const
{
    const FStaticMeshRenderData *RenderData = StaticMesh != nullptr ? StaticMesh->GetRenderData() : nullptr;
    if (RenderData == nullptr || RenderData->LODResources.IsEmpty())
    {
        UE_LOG(LogRGLScene, Warning, TEXT("Static mesh %s has no render LOD data"), *GetNameSafe(StaticMesh));
        return false;
    }

    const FStaticMeshLODResources &LOD = RenderData->LODResources[0];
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
        Vertices.Add(
            FRGLCoordinateConverter::Position(LOD.VertexBuffers.PositionVertexBuffer.VertexPosition(VertexIndex)));
    }

    TArray<rgl_vec3i> Triangles;
    Triangles.Reserve(IndexView.Num() / 3);
    for (int32 Index = 0; Index < IndexView.Num(); Index += 3)
    {
        Triangles.Add({{static_cast<int32>(IndexView[Index]), static_cast<int32>(IndexView[Index + 1]),
                        static_cast<int32>(IndexView[Index + 2])}});
    }

    {
        TArray<FMeshGuidedTriangle> CPU;
        CPU.Reserve(Triangles.Num());
        for (const auto &T : Triangles)
        {
            if (!Vertices.IsValidIndex(T.value[0]) || !Vertices.IsValidIndex(T.value[1]) ||
                !Vertices.IsValidIndex(T.value[2]))
            {
                return false;
            }
            auto UE = [&](int32 I) {
                const auto &P = Vertices[I];
                return FVector(P.value[0] * 100., -P.value[1] * 100., P.value[2] * 100.);
            };
            CPU.Add({UE(T.value[0]), UE(T.value[1]), UE(T.value[2])});
        }
        for (int32 SectionIndex = 0; SectionIndex < LOD.Sections.Num(); ++SectionIndex)
        {
            const FStaticMeshSection &Section = LOD.Sections[SectionIndex];
            const uint32 First = Section.FirstIndex / 3;
            for (uint32 Offset = 0; Offset < Section.NumTriangles && First + Offset < uint32(CPU.Num()); ++Offset)
                CPU[First + Offset].Section = SectionIndex;
        }
        auto Copy = MakeShared<FMeshGuidedMesh, ESPMode::ThreadSafe>();
        if (FRGLMeshGuided::Build(CPU, RGLSceneGeneration()->fetch_add(1) + 1, *Copy))
        {
            OutTopology = Copy;
        }
        else
        {
            UE_LOG(LogRGLScene, Warning,
                   TEXT("Divergence topology unavailable for %s; native mesh is retained, mesh-guided hits on it fail "
                        "capture"),
                   *StaticMesh->GetPathName());
        }
    }
    return CheckRGL(rgl_mesh_create(&OutMesh, Vertices.GetData(), Vertices.Num(), Triangles.GetData(), Triangles.Num()),
                    TEXT("rgl_mesh_create"));
}

void URGLSceneSubsystem::ReleaseMesh(const TObjectKey<UStaticMesh> &MeshKey)
{
    FMeshEntry *MeshEntry = MeshCache.Find(MeshKey);
    if (MeshEntry != nullptr && --MeshEntry->ReferenceCount <= 0)
    {
        CheckRGL(rgl_mesh_destroy(MeshEntry->Handle), TEXT("rgl_mesh_destroy"));
        MeshCache.Remove(MeshKey);
    }
}

void URGLSceneSubsystem::ClearScene()
{
    if (MeshRegistry)
    {
        MeshRegistry->DetachFromComponents();
        MeshRegistry.Reset();
    }
    RGLSceneGeneration()->fetch_add(1);
    for (const TPair<TWeakObjectPtr<UStaticMeshComponent>, FEntityEntry> &Pair : Entities)
    {
        CheckRGL(rgl_entity_destroy(Pair.Value.Handle), TEXT("rgl_entity_destroy"));
    }
    for (const TPair<TObjectKey<UStaticMesh>, FMeshEntry> &Pair : MeshCache)
    {
        CheckRGL(rgl_mesh_destroy(Pair.Value.Handle), TEXT("rgl_mesh_destroy"));
    }
    Entities.Empty();
    ComponentsByEntityId.Empty();
    MeshCache.Empty();
    NextEntityId = 1;
}

bool URGLSceneSubsystem::CheckRGL(const rgl_status_t Status, const TCHAR *Operation)
{
    if (Status == RGL_SUCCESS)
    {
        return true;
    }
    const char *Error = nullptr;
    rgl_get_last_error_string(&Error);
    UE_LOG(LogRGLScene, Error, TEXT("%s failed: %s"), Operation,
           Error != nullptr ? UTF8_TO_TCHAR(Error) : TEXT("Unknown RGL error"));
    return false;
}
