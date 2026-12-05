#include "RGLBeamWorldIndex.h"
#include "HAL/PlatformTime.h"
#include "Misc/ScopeLock.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include <algorithm>

namespace
{
struct FTriangleBound
{
    FBox Box;
    FVector Center;
};

// Minimize the surface area traversed by rays. The median fallback also
// bounds recursion when an outlier would give a very unbalanced partition.
int32 PartitionByArea(int32 *Order, int32 Count, const TArray<FTriangleBound> &Bounds, const FBox &Centers)
{
    constexpr int32 Bins = 12;
    struct FBin
    {
        FBox Box{ForceInit};
        int32 Count = 0;
    };
    const auto Area = [](const FBox &Box) {
        const FVector D = Box.GetSize();
        return D.X * D.Y + D.Y * D.Z + D.Z * D.X;
    };
    double BestCost = TNumericLimits<double>::Max();
    int32 BestAxis = INDEX_NONE, BestSplit = 0;
    const auto BinIndex = [&](int32 Id, int32 Axis) {
        const double Fraction = (Bounds[Id].Center[Axis] - Centers.Min[Axis]) / (Centers.Max[Axis] - Centers.Min[Axis]);
        return FMath::Clamp(static_cast<int32>(Fraction * Bins), 0, Bins - 1);
    };
    for (int32 Axis = 0; Axis < 3; ++Axis)
    {
        if (Centers.Max[Axis] - Centers.Min[Axis] <= 1.e-12)
            continue;
        FBin Bin[Bins];
        for (int32 I = 0; I < Count; ++I)
        {
            FBin &B = Bin[BinIndex(Order[I], Axis)];
            B.Box += Bounds[Order[I]].Box;
            ++B.Count;
        }
        double RightCost[Bins]{};
        FBin Right;
        for (int32 J = Bins - 1; J > 0; --J)
        {
            if (Bin[J].Count)
                Right.Box += Bin[J].Box;
            Right.Count += Bin[J].Count;
            if (Right.Count)
                RightCost[J] = Right.Count * Area(Right.Box);
        }
        FBin Left;
        for (int32 J = 0; J < Bins - 1; ++J)
        {
            if (Bin[J].Count)
                Left.Box += Bin[J].Box;
            Left.Count += Bin[J].Count;
            if (FMath::Min(Left.Count, Count - Left.Count) < FMath::Max(1, Count / 32))
                continue;
            const double Cost = Left.Count * Area(Left.Box) + RightCost[J + 1];
            if (Cost < BestCost)
            {
                BestCost = Cost;
                BestAxis = Axis;
                BestSplit = J;
            }
        }
    }
    if (BestAxis == INDEX_NONE)
        return 0;
    return static_cast<int32>(
        std::partition(Order, Order + Count, [&](int32 Id) { return BinIndex(Id, BestAxis) <= BestSplit; }) - Order);
}

bool BuildMedianMesh(TArray<FMeshGuidedTriangle> &Triangles, uint64 Generation, FMeshGuidedMesh &Out)
{
    TArray<FTriangleBound> Bounds;
    Bounds.Reserve(Triangles.Num());
    Out.Order.Reserve(Triangles.Num());
    for (const auto &T : Triangles)
    {
        if (T.A.ContainsNaN() || T.B.ContainsNaN() || T.C.ContainsNaN() ||
            FVector::CrossProduct(T.B - T.A, T.C - T.A).SizeSquared() < 1.e-16)
            return false;
        FBox Box(ForceInit);
        Box += T.A;
        Box += T.B;
        Box += T.C;
        Out.Order.Add(Bounds.Num());
        Bounds.Add({Box, Box.GetCenter()});
    }
    Out.MeshGeneration = Generation;
    Out.Triangles = MoveTemp(Triangles);
    const auto Build = [&](auto &Self, int32 First, int32 Count) -> int32 {
        const int32 Slot = Out.Nodes.AddDefaulted();
        FBox Box(ForceInit), Centers(ForceInit);
        for (int32 I = First; I < First + Count; ++I)
        {
            const auto &B = Bounds[Out.Order[I]];
            Box += B.Box;
            Centers += B.Center;
        }
        Out.Nodes[Slot].Bounds = Box;
        if (Count <= 4)
        {
            Out.Nodes[Slot].First = First;
            Out.Nodes[Slot].Count = Count;
            return Slot;
        }
        const FVector Extent = Centers.GetExtent();
        const int32 Axis = Extent.X >= Extent.Y && Extent.X >= Extent.Z ? 0 : (Extent.Y >= Extent.Z ? 1 : 2);
        int32 *Start = Out.Order.GetData() + First;
        int32 Half = PartitionByArea(Start, Count, Bounds, Centers);
        if (!Half)
        {
            Half = Count / 2;
            std::nth_element(Start, Start + Half, Start + Count, [&](int32 A, int32 B) {
                const double X = Bounds[A].Center[Axis], Y = Bounds[B].Center[Axis];
                return X == Y ? A < B : X < Y;
            });
        }
        const int32 Left = Self(Self, First, Half), Right = Self(Self, First + Half, Count - Half);
        Out.Nodes[Slot].Left = Left;
        Out.Nodes[Slot].Right = Right;
        return Slot;
    };
    Build(Build, 0, Out.Order.Num());
    return true;
}
}

void FRGLBeamWorldCache::RecordLayout(const FRGLDivergenceSceneSnapshot &Scene)
{
    Ranges.Reset();
    for (int32 Id = 0; Id < Index->Sources.Num(); ++Id)
    {
        const auto &Source = Index->Sources[Id];
        if (Source.Triangle == 0)
        {
            const auto &Entity = Scene.Entities.FindChecked(Source.Entity);
            Ranges.Add(Source.Entity, {Entity.Mesh, Id, Entity.AppliedPoseRevision});
        }
    }
    const auto &Mesh = Index->Mesh;
    TriangleLeaves.SetNumUninitialized(Mesh.Triangles.Num());
    Parents.Init(INDEX_NONE, Mesh.Nodes.Num());
    for (int32 Id = 0; Id < Mesh.Nodes.Num(); ++Id)
    {
        const auto &Node = Mesh.Nodes[Id];
        if (Node.Count)
        {
            for (int32 I = Node.First; I < Node.First + Node.Count; ++I)
                TriangleLeaves[Mesh.Order[I]] = Id;
        }
        else
        {
            Parents[Node.Left] = Parents[Node.Right] = Id;
        }
    }
}

bool FRGLBeamWorldCache::TryRefit(const FRGLDivergenceSceneSnapshot &Scene)
{
    const double Start = FPlatformTime::Seconds();
    if (Scene.Entities.Num() != Ranges.Num())
        return false;
    TArray<int32> Changed;
    for (const auto &Pair : Scene.Entities)
    {
        const auto *Range = Ranges.Find(Pair.Key);
        if (!Range || Range->Topology != Pair.Value.Mesh)
            return false;
        if (Range->PoseRevision != Pair.Value.AppliedPoseRevision)
            Changed.Add(Pair.Key);
    }
    // An older query may still own its tree. Cache lookups are serialized by Mutex.
    if (!Index.IsUnique())
        Index = MakeShared<FRGLBeamWorldIndex, ESPMode::ThreadSafe>(*Index);
    auto &Mesh = Index->Mesh;
    TSet<int32> Affected;
    int32 TriangleCount = 0;
    for (int32 EntityId : Changed)
    {
        const auto &Entity = Scene.Entities.FindChecked(EntityId);
        auto &Range = Ranges.FindChecked(EntityId);
        const auto &Pose = Entity.LocalToWorld;
        if (Pose.ContainsNaN() || Pose.GetScale3D().GetAbsMin() < 1.e-8)
            return false;
        const bool bMirrored = Pose.GetDeterminant() < 0;
        for (int32 I = 0; I < Entity.Mesh->Triangles.Num(); ++I)
        {
            const int32 Id = Range.FirstTriangle + I;
            const auto &Local = Entity.Mesh->Triangles[I];
            auto &T = Mesh.Triangles[Id];
            T = {Pose.TransformPosition(Local.A), Pose.TransformPosition(Local.B), Pose.TransformPosition(Local.C),
                 Local.Section};
            if (T.A.ContainsNaN() || T.B.ContainsNaN() || T.C.ContainsNaN() ||
                FVector::CrossProduct(T.B - T.A, T.C - T.A).SizeSquared() < 1.e-16)
                return false;
            Index->Sources[Id].bMirrored = bMirrored;
            for (int32 N = TriangleLeaves[Id]; N != INDEX_NONE && !Affected.Contains(N); N = Parents[N])
                Affected.Add(N);
        }
        TriangleCount += Entity.Mesh->Triangles.Num();
        Range.PoseRevision = Entity.AppliedPoseRevision;
    }
    // Both builders allocate a parent before its children. Recompute mixed leaves
    // from all their triangles so vacated bounds can shrink as well as expand.
    TArray<int32> Order = Affected.Array();
    Order.Sort(TGreater<int32>());
    for (int32 Id : Order)
    {
        auto &Node = Mesh.Nodes[Id];
        FBox Bounds(ForceInit);
        if (Node.Count)
        {
            for (int32 I = Node.First; I < Node.First + Node.Count; ++I)
            {
                const auto &T = Mesh.Triangles[Mesh.Order[I]];
                Bounds += T.A;
                Bounds += T.B;
                Bounds += T.C;
            }
        }
        else
        {
            Bounds = Mesh.Nodes[Node.Left].Bounds + Mesh.Nodes[Node.Right].Bounds;
        }
        Node.Bounds = Bounds;
    }
    Mesh.MeshGeneration = Scene.Generation;
    UE_LOG(LogTemp, Display, TEXT("BEAM_WORLD_REFIT generation=%llu changed=%d triangles=%d nodes=%d refit_ms=%.3f"),
           Scene.Generation, Changed.Num(), TriangleCount, Order.Num(), (FPlatformTime::Seconds() - Start) * 1000.);
    return true;
}

TSharedPtr<const FRGLBeamWorldIndex, ESPMode::ThreadSafe> FRGLBeamWorldCache::Get(
    const FRGLDivergenceSceneSnapshot &Scene)
{
    FScopeLock Guard(&Mutex);
    if (!Scene.IsCurrent())
        return {};
    if (LastGeneration.IsSet() && LastGeneration.GetValue() == Scene.Generation)
        return Index;
    LastGeneration = Scene.Generation;
    if (Index && TryRefit(Scene) && Scene.IsCurrent())
        return Index;
    Index.Reset();
    if (!Scene.IsCurrent())
        return {};
    const double Start = FPlatformTime::Seconds();
    int64 Count = 0;
    for (const auto &Pair : Scene.Entities)
    {
        const auto &E = Pair.Value;
        if (!E.Mesh || E.Mesh->Nodes.IsEmpty() || E.LocalToWorld.ContainsNaN() ||
            E.LocalToWorld.GetScale3D().GetAbsMin() < 1.e-8)
            return {};
        Count += E.Mesh->Triangles.Num();
    }
    if (Count == 0 || Count > MAX_int32 / 2)
        return {};
    auto Built = MakeShared<FRGLBeamWorldIndex, ESPMode::ThreadSafe>();
    TArray<FMeshGuidedTriangle> Triangles;
    Triangles.Reserve(static_cast<int32>(Count));
    Built->Sources.Reserve(static_cast<int32>(Count));
    for (const auto &Pair : Scene.Entities)
    {
        const auto &E = Pair.Value;
        const auto &X = E.LocalToWorld;
        const bool bMirrored = X.GetDeterminant() < 0.;
        for (int32 I = 0; I < E.Mesh->Triangles.Num(); ++I)
        {
            const auto &T = E.Mesh->Triangles[I];
            Triangles.Add({X.TransformPosition(T.A), X.TransformPosition(T.B), X.TransformPosition(T.C), T.Section});
            Built->Sources.Add({Pair.Key, I, bMirrored});
        }
    }
    const bool bBuilt = BuildMedianMesh(Triangles, Scene.Generation, Built->Mesh);
    if (!bBuilt || !Scene.IsCurrent())
        return {};
    Index = Built;
    RecordLayout(Scene);
    UE_LOG(LogTemp, Display, TEXT("BEAM_WORLD_INDEX generation=%llu entities=%d triangles=%d nodes=%d build_ms=%.3f"),
           Scene.Generation, Scene.Entities.Num(), Built->Sources.Num(), Built->Mesh.Nodes.Num(),
           (FPlatformTime::Seconds() - Start) * 1000.);
    return Index;
}
