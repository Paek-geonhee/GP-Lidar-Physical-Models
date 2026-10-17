#include "FoliageMCPToolset.h"

#include "Editor.h"
#include "Editor/GroupActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "FoliageType_InstancedStaticMesh.h"
#include "InstancedFoliage.h"
#include "InstancedFoliageActor.h"
#include "ScopedTransaction.h"
#include "StaticMeshEditorSubsystem.h"
#include "StaticMeshEditorSubsystemHelpers.h"

namespace
{
    AInstancedFoliageActor* GetCurrentFoliageActor(UWorld*& OutWorld)
    {
        OutWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
        return OutWorld ? AInstancedFoliageActor::GetInstancedFoliageActorForCurrentLevel(OutWorld, false) : nullptr;
    }

    bool MatchesAnyFilter(const FString& MeshPath, const FString& TypePath, const TArray<FString>& SuppliedFilters)
    {
        static const TArray<FString> DefaultTreeFilters = {
            TEXT("tree"), TEXT("pine"), TEXT("oak"), TEXT("birch"), TEXT("spruce"),
            TEXT("fir"), TEXT("cedar"), TEXT("willow"), TEXT("maple"), TEXT("trunk"),
            TEXT("conifer"), TEXT("poplar"), TEXT("aspen"), TEXT("palm")
        };
        const TArray<FString>& Filters = SuppliedFilters.IsEmpty() ? DefaultTreeFilters : SuppliedFilters;
        for (const FString& Filter : Filters)
        {
            if (!Filter.IsEmpty() && (MeshPath.Contains(Filter, ESearchCase::IgnoreCase) || TypePath.Contains(Filter, ESearchCase::IgnoreCase)))
            {
                return true;
            }
        }
        return false;
    }

    uint32 StableCandidateHash(int32 Seed, const FString& TypePath, int32 Index, const FVector& Location)
    {
        uint32 Hash = HashCombineFast(GetTypeHash(Seed), GetTypeHash(TypePath));
        Hash = HashCombineFast(Hash, GetTypeHash(Index));
        Hash = HashCombineFast(Hash, GetTypeHash(FMath::RoundToInt(Location.X)));
        Hash = HashCombineFast(Hash, GetTypeHash(FMath::RoundToInt(Location.Y)));
        return HashCombineFast(Hash, GetTypeHash(FMath::RoundToInt(Location.Z)));
    }

    struct FCandidate
    {
        int32 Index = INDEX_NONE;
        uint32 Hash = 0;
    };
}

FFoliageInventoryResult UFoliageMCPToolset::ListFoliage()
{
    FFoliageInventoryResult Result;
    UWorld* World = nullptr;
    AInstancedFoliageActor* IFA = GetCurrentFoliageActor(World);
    if (!World)
    {
        Result.Error = TEXT("No editor world is available.");
        return Result;
    }
    Result.LevelPath = World->GetCurrentLevel() ? World->GetCurrentLevel()->GetOutermost()->GetName() : FString();
    if (!IFA)
    {
        Result.Error = TEXT("The current level has no InstancedFoliageActor.");
        return Result;
    }
    Result.FoliageActorPath = IFA->GetPathName();
    IFA->ForEachFoliageInfo([&Result](UFoliageType* FoliageType, FFoliageInfo& Info)
    {
        const UFoliageType_InstancedStaticMesh* MeshType = Cast<UFoliageType_InstancedStaticMesh>(FoliageType);
        if (MeshType && MeshType->GetStaticMesh())
        {
            FFoliageMeshSummary& Summary = Result.Meshes.AddDefaulted_GetRef();
            Summary.FoliageTypePath = FoliageType->GetPathName();
            Summary.MeshPath = MeshType->GetStaticMesh()->GetPathName();
            Summary.InstanceCount = Info.GetPlacedInstanceCount();
        }
        return true;
    });
    return Result;
}

FFoliageReductionResult UFoliageMCPToolset::ReduceTreeDensity(
    float removal_ratio, int32 seed, float cell_size,
    const TArray<FString>& mesh_name_filters, bool preview_only)
{
    FFoliageReductionResult Result;
    Result.bPreviewOnly = preview_only;
    UWorld* World = nullptr;
    AInstancedFoliageActor* IFA = GetCurrentFoliageActor(World);
    if (!World)
    {
        Result.Error = TEXT("No editor world is available.");
        return Result;
    }
    Result.LevelPath = World->GetCurrentLevel() ? World->GetCurrentLevel()->GetOutermost()->GetName() : FString();
    if (!IFA)
    {
        Result.Error = TEXT("The current level has no InstancedFoliageActor.");
        return Result;
    }

    const float Ratio = FMath::Clamp(removal_ratio, 0.0f, 0.5f);
    const float CellSize = FMath::Max(cell_size, 100.0f);
    TUniquePtr<FScopedTransaction> Transaction;
    if (!preview_only)
    {
        Transaction = MakeUnique<FScopedTransaction>(NSLOCTEXT("FoliageMCP", "ReduceTreeDensity", "Reduce Tree Foliage Density"));
        IFA->Modify();
        if (IFA->GetLevel()) IFA->GetLevel()->Modify();
    }

    IFA->ForEachFoliageInfo([&](UFoliageType* FoliageType, FFoliageInfo& Info)
    {
        UFoliageType_InstancedStaticMesh* MeshType = Cast<UFoliageType_InstancedStaticMesh>(FoliageType);
        UStaticMesh* Mesh = MeshType ? MeshType->GetStaticMesh() : nullptr;
        if (!Mesh) return true;

        const FString MeshPath = Mesh->GetPathName();
        const FString TypePath = FoliageType->GetPathName();
        if (!MatchesAnyFilter(MeshPath, TypePath, mesh_name_filters)) return true;

        FFoliageReductionEntry& Entry = Result.Meshes.AddDefaulted_GetRef();
        Entry.MeshPath = MeshPath;
        Entry.BeforeCount = Info.Instances.Num();
        Result.TotalBefore += Entry.BeforeCount;

        TMap<FIntPoint, TArray<FCandidate>> Cells;
        for (int32 Index = 0; Index < Info.Instances.Num(); ++Index)
        {
            const FVector& Location = Info.Instances[Index].Location;
            const FIntPoint Cell(FMath::FloorToInt(Location.X / CellSize), FMath::FloorToInt(Location.Y / CellSize));
            Cells.FindOrAdd(Cell).Add({Index, StableCandidateHash(seed, TypePath, Index, Location)});
        }

        TArray<int32> IndicesToRemove;
        for (TPair<FIntPoint, TArray<FCandidate>>& Pair : Cells)
        {
            TArray<FCandidate>& Candidates = Pair.Value;
            Candidates.Sort([](const FCandidate& A, const FCandidate& B) { return A.Hash < B.Hash; });
            const int32 RemoveCount = FMath::Clamp(FMath::RoundToInt(Candidates.Num() * Ratio), 0, Candidates.Num());
            for (int32 CandidateIndex = 0; CandidateIndex < RemoveCount; ++CandidateIndex)
            {
                IndicesToRemove.Add(Candidates[CandidateIndex].Index);
            }
        }

        Entry.RemovedCount = IndicesToRemove.Num();
        Entry.AfterCount = Entry.BeforeCount - Entry.RemovedCount;
        Result.TotalRemoved += Entry.RemovedCount;
        Result.TotalAfter += Entry.AfterCount;
        if (!preview_only && !IndicesToRemove.IsEmpty())
        {
            IndicesToRemove.Sort(TGreater<int32>());
            Info.RemoveInstances(IndicesToRemove, true);
        }
        return true;
    });

    Result.ActualRemovalRatio = Result.TotalBefore > 0
        ? static_cast<float>(Result.TotalRemoved) / static_cast<float>(Result.TotalBefore) : 0.0f;
    if (Result.Meshes.IsEmpty())
    {
        Result.Error = TEXT("No foliage mesh matched the supplied tree filters.");
    }
    else if (!preview_only)
    {
        IFA->MarkPackageDirty();
        World->MarkPackageDirty();
    }
    return Result;
}

FGroupMergeResult UFoliageMCPToolset::MergeActorGroups(
    int32 min_actor_count, bool merge_materials,
    bool destroy_source_actors, bool preview_only)
{
    FGroupMergeResult Result;
    UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    if (!World)
    {
        Result.Error = TEXT("No editor world is available.");
        return Result;
    }
    Result.LevelPath = World->GetCurrentLevel() ? World->GetCurrentLevel()->GetOutermost()->GetName() : FString();
    const int32 MinimumCount = FMath::Max(2, min_actor_count);
    UStaticMeshEditorSubsystem* StaticMeshSubsystem = GEditor->GetEditorSubsystem<UStaticMeshEditorSubsystem>();
    if (!preview_only && !StaticMeshSubsystem)
    {
        Result.Error = TEXT("StaticMeshEditorSubsystem is unavailable.");
        return Result;
    }

    TArray<AGroupActor*> Groups;
    for (TActorIterator<AGroupActor> It(World); It; ++It)
    {
        if (It->GetLevel() == World->GetCurrentLevel()) Groups.Add(*It);
    }

    for (AGroupActor* Group : Groups)
    {
        TArray<AActor*> Children;
        Group->GetGroupActors(Children, true);
        TArray<AStaticMeshActor*> MeshActors;
        for (AActor* Child : Children)
        {
            AStaticMeshActor* MeshActor = Cast<AStaticMeshActor>(Child);
            if (MeshActor && MeshActor->GetLevel() == Group->GetLevel() &&
                MeshActor->GetStaticMeshComponent() && MeshActor->GetStaticMeshComponent()->GetStaticMesh())
            {
                MeshActors.AddUnique(MeshActor);
            }
        }
        if (MeshActors.Num() < MinimumCount) continue;

        ++Result.CandidateGroupCount;
        FGroupMergeEntry& Entry = Result.Groups.AddDefaulted_GetRef();
        Entry.GroupPath = Group->GetPathName();
        Entry.StaticMeshActorCount = MeshActors.Num();
        Result.SourceActorCount += MeshActors.Num();
        if (preview_only) continue;

        FString SafeName = Group->GetName();
        SafeName.ReplaceInline(TEXT(" "), TEXT("_"));
        const FString UniqueSuffix = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
        const FString AssetPath = FString::Printf(TEXT("/Game/Merged/SM_%s_%s"), *SafeName, *UniqueSuffix);

        FMergeStaticMeshActorsOptions Options;
        Options.bDestroySourceActors = destroy_source_actors;
        Options.bSpawnMergedActor = true;
        Options.bRenameComponentsFromSource = true;
        Options.NewActorLabel = FString::Printf(TEXT("Merged_%s"), *SafeName);
        Options.BasePackageName = AssetPath;
        Options.MeshMergingSettings.bMergeMaterials = merge_materials;
        Options.MeshMergingSettings.bMergePhysicsData = true;
        Options.MeshMergingSettings.bBakeVertexDataToMesh = true;
        Options.MeshMergingSettings.bGenerateLightMapUV = true;

        AStaticMeshActor* MergedActor = nullptr;
        if (StaticMeshSubsystem->MergeStaticMeshActors(MeshActors, Options, MergedActor) && MergedActor)
        {
            ++Result.MergedGroupCount;
            Entry.MergedActorPath = MergedActor->GetPathName();
            Entry.AssetPath = AssetPath;
        }
        else
        {
            Entry.Error = TEXT("MergeStaticMeshActors failed.");
        }
    }

    if (Result.CandidateGroupCount == 0)
    {
        Result.Error = TEXT("No GroupActor in the current level contains enough valid StaticMeshActors.");
    }
    else if (!preview_only)
    {
        World->MarkPackageDirty();
    }
    return Result;
}
