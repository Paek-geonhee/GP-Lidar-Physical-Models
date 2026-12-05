#pragma once

#include "CoreMinimal.h"
#include "RGLAPI.h"
#include "RGLDivergenceRuntime.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "RGLSceneSubsystem.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class FRGLSceneMeshRegistry;

USTRUCT(BlueprintType)
struct RGLUNREAL_API FRGLSceneRegistrationStats
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) int32 RegisteredEntities = 0;
    UPROPERTY(BlueprintReadOnly) int32 CachedMeshes = 0;
    UPROPERTY(BlueprintReadOnly) int32 SkippedComponents = 0;
    UPROPERTY(BlueprintReadOnly) int32 FailedComponents = 0;
};

/** Owns the mapping between one Unreal World and entities in RGL's default scene. */
UCLASS()
class RGLUNREAL_API URGLSceneSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintCallable, Category="RGL|Scene")
    FRGLSceneRegistrationStats RebuildScene();

    bool RegisterStaticMeshComponent(UStaticMeshComponent* Component);
    bool UnregisterStaticMeshComponent(UStaticMeshComponent* Component);
    void SynchronizeTransforms();
    /** Commit coalesced transforms on the GT just before capturing the shared beam snapshot. */
    bool FlushDeferredMeshTransforms();
    /** GT only. Flushes dirty poses and snapshots the immutable registered geometry. */
    FRGLDivergenceSceneSnapshot CaptureDivergenceSnapshot();

    UFUNCTION(BlueprintPure, Category="RGL|Scene") int32 GetRegisteredEntityCount() const { return Entities.Num(); }
    UFUNCTION(BlueprintPure, Category="RGL|Scene") int32 GetCachedMeshCount() const { return MeshCache.Num(); }
    UFUNCTION(BlueprintPure, Category="RGL|Scene") int32 GetEntityId(const UStaticMeshComponent* Component) const;
    UFUNCTION(BlueprintPure, Category="RGL|Scene") UStaticMeshComponent* FindComponentByEntityId(int32 EntityId) const;
    int32 GetMeshReferenceCount(const UStaticMesh* StaticMesh) const;
    bool GetLastSynchronizedTransform(const UStaticMeshComponent* Component, FTransform& OutTransform) const;

private:
    struct FMeshEntry
    {
        rgl_mesh_t Handle = nullptr;
        int32 ReferenceCount = 0;
        TSharedPtr<const FMeshGuidedMesh,ESPMode::ThreadSafe> Topology;
    };

    struct FEntityEntry
    {
        rgl_entity_t Handle = nullptr;
        TObjectKey<UStaticMesh> MeshKey;
        int32 EntityId = INDEX_NONE;
        FTransform LastTransform;
        uint64 AppliedPoseRevision = 0;
    };

    bool CreateMesh(UStaticMesh* StaticMesh, rgl_mesh_t& OutMesh,
        TSharedPtr<const FMeshGuidedMesh,ESPMode::ThreadSafe>& OutTopology) const;
    void ReleaseMesh(const TObjectKey<UStaticMesh>& MeshKey);
    void ClearScene();
    bool RemoveEntity(TWeakObjectPtr<UStaticMeshComponent> Key);
    TSharedPtr<FRGLSceneMeshRegistry, ESPMode::ThreadSafe> MeshRegistry;
    static bool CheckRGL(rgl_status_t Status, const TCHAR* Operation);

    TSharedPtr<FRGLBeamWorldCache,ESPMode::ThreadSafe> WorldBeamCache;
    TMap<TObjectKey<UStaticMesh>, FMeshEntry> MeshCache;
    TMap<TWeakObjectPtr<UStaticMeshComponent>, FEntityEntry> Entities;
    TMap<int32, TWeakObjectPtr<UStaticMeshComponent>> ComponentsByEntityId;
    int32 NextEntityId = 1;
};
