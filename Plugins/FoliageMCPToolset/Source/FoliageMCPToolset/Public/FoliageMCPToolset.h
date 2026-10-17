#pragma once

#include "CoreMinimal.h"
#include "ToolsetRegistry/ToolsetDefinition.h"
#include "FoliageMCPToolset.generated.h"

USTRUCT()
struct FFoliageMeshSummary
{
    GENERATED_BODY()
    UPROPERTY() FString FoliageTypePath;
    UPROPERTY() FString MeshPath;
    UPROPERTY() int32 InstanceCount = 0;
};

USTRUCT()
struct FFoliageInventoryResult
{
    GENERATED_BODY()
    UPROPERTY() FString LevelPath;
    UPROPERTY() FString FoliageActorPath;
    UPROPERTY() TArray<FFoliageMeshSummary> Meshes;
    UPROPERTY() FString Error;
};

USTRUCT()
struct FFoliageReductionEntry
{
    GENERATED_BODY()
    UPROPERTY() FString MeshPath;
    UPROPERTY() int32 BeforeCount = 0;
    UPROPERTY() int32 RemovedCount = 0;
    UPROPERTY() int32 AfterCount = 0;
};

USTRUCT()
struct FFoliageReductionResult
{
    GENERATED_BODY()
    UPROPERTY() FString LevelPath;
    UPROPERTY() int32 TotalBefore = 0;
    UPROPERTY() int32 TotalRemoved = 0;
    UPROPERTY() int32 TotalAfter = 0;
    UPROPERTY() float ActualRemovalRatio = 0.0f;
    UPROPERTY() bool bPreviewOnly = true;
    UPROPERTY() TArray<FFoliageReductionEntry> Meshes;
    UPROPERTY() FString Error;
};

USTRUCT()
struct FGroupMergeEntry
{
    GENERATED_BODY()
    UPROPERTY() FString GroupPath;
    UPROPERTY() int32 StaticMeshActorCount = 0;
    UPROPERTY() FString MergedActorPath;
    UPROPERTY() FString AssetPath;
    UPROPERTY() FString Error;
};

USTRUCT()
struct FGroupMergeResult
{
    GENERATED_BODY()
    UPROPERTY() FString LevelPath;
    UPROPERTY() int32 CandidateGroupCount = 0;
    UPROPERTY() int32 MergedGroupCount = 0;
    UPROPERTY() int32 SourceActorCount = 0;
    UPROPERTY() TArray<FGroupMergeEntry> Groups;
    UPROPERTY() FString Error;
};

/** MCP tools for inspecting foliage and reducing tree density in the current editor level. */
UCLASS()
class FOLIAGEMCPTOOLSET_API UFoliageMCPToolset : public UToolsetDefinition
{
    GENERATED_BODY()
public:
    /** Returns static-mesh foliage types and placed instance counts in the current level. */
    UFUNCTION(meta = (AICallable))
    static FFoliageInventoryResult ListFoliage();

    /** Removes a deterministic, spatially stratified sample of matching tree foliage. */
    UFUNCTION(meta = (AICallable))
    static FFoliageReductionResult ReduceTreeDensity(
        float removal_ratio,
        int32 seed,
        float cell_size,
        const TArray<FString>& mesh_name_filters,
        bool preview_only);

    /** Lists or merges editor GroupActors containing at least min_actor_count static-mesh actors. */
    UFUNCTION(meta = (AICallable))
    static FGroupMergeResult MergeActorGroups(
        int32 min_actor_count,
        bool merge_materials,
        bool destroy_source_actors,
        bool preview_only);
};
