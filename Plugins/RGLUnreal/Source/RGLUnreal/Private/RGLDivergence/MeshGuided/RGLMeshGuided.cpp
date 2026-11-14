#include "RGLDivergence/MeshGuided/RGLMeshGuided.h"
#include "RGLDivergence/RGLDivergenceOptimization.h"
#include "RGLEllipticalConeIntersection.h"
#include "RGLMeshFrustumMask.h"
#include "HAL/PlatformTime.h"
#include <limits>

namespace
{
struct FPhaseTimer
{
    double* Output; double Start;
    explicit FPhaseTimer(double* In) : Output(In), Start(In ? FPlatformTime::Seconds() : 0) {}
    void Stop() { if (Output) { *Output += (FPlatformTime::Seconds() - Start) * 1000.0; Output = nullptr; } }
    ~FPhaseTimer() { Stop(); }
};
FBox BoundsOf(const FMeshGuidedTriangle& T)
{
    FBox B(ForceInit); B += T.A; B += T.B; B += T.C; return B;
}
bool Finite(const FVector& V) { return FMath::IsFinite(V.X) && FMath::IsFinite(V.Y) && FMath::IsFinite(V.Z); }
int32 BuildNode(FMeshGuidedMesh& Mesh, int32 First, int32 Count)
{
    const int32 Index = Mesh.Nodes.AddDefaulted();
    FBox Bounds(ForceInit), Centers(ForceInit);
    for (int32 I = First; I < First + Count; ++I) { const FBox B = BoundsOf(Mesh.Triangles[Mesh.Order[I]]); Bounds += B; Centers += B.GetCenter(); }
    Mesh.Nodes[Index].Bounds = Bounds;
    if (Count <= 4) { Mesh.Nodes[Index].First = First; Mesh.Nodes[Index].Count = Count; return Index; }
    const FVector Extent = Centers.GetExtent();
    const int32 Axis = Extent.X >= Extent.Y && Extent.X >= Extent.Z ? 0 : (Extent.Y >= Extent.Z ? 1 : 2);
    // Tie-break by triangle index for reproducible trees.
    TArray<int32> Part; Part.Reserve(Count);
    for (int32 I = First; I < First + Count; ++I) Part.Add(Mesh.Order[I]);
    Part.Sort([&](int32 A, int32 B) { const double X = BoundsOf(Mesh.Triangles[A]).GetCenter()[Axis], Y = BoundsOf(Mesh.Triangles[B]).GetCenter()[Axis]; return X == Y ? A < B : X < Y; });
    for (int32 I = 0; I < Count; ++I) Mesh.Order[First + I] = Part[I];
    const int32 Half = Count / 2;
    const int32 L = BuildNode(Mesh, First, Half), R = BuildNode(Mesh, First + Half, Count - Half);
    Mesh.Nodes[Index].Left = L; Mesh.Nodes[Index].Right = R; return Index;
}
// Retain dot(P, Plane.xyz)+Plane.w >= 0; interpolation preserves triangle membership.
template <typename Allocator>
void Clip(TArray<FVector, Allocator>& Poly, const FVector& N, double W)
{
    if (Poly.IsEmpty()) return;
    TArray<FVector, Allocator> Next; FVector A = Poly.Last(); double DA = FVector::DotProduct(N, A) + W;
    for (const FVector& B : Poly)
    {
        const double DB = FVector::DotProduct(N, B) + W;
        if ((DA >= 0) != (DB >= 0)) Next.Add(A + (B - A) * (DA / (DA - DB)));
        if (DB >= 0) Next.Add(B);
        A = B; DA = DB;
    }
    Poly = MoveTemp(Next);
}

void ClipClassified(TArray<FVector, TInlineAllocator<24>>& Polygon, const FPlane& Plane)
{
    const FVector Normal(Plane.X, Plane.Y, Plane.Z);
    const int32 Count = Polygon.Num();
    int32 Index = 0;
    double DA = FVector::DotProduct(Normal, Polygon.Last()) + Plane.W;
    double DB = DA;
    for (; Index < Count; ++Index)
    {
        DB = FVector::DotProduct(Normal, Polygon[Index]) + Plane.W;
        if ((DA >= 0) != (DB >= 0)) break;
        DA = DB;
    }
    if (Index == Count)
    {
        if (!(DA >= 0)) Polygon.Reset();
        return;
    }

    TArray<FVector, TInlineAllocator<24>> Next;
    // The preceding vertices are unchanged. Preserve the original wrap-edge order.
    if (DA >= 0 && Index > 0) Next.Append(Polygon.GetData(), Index);
    const FVector& A = Index == 0 ? Polygon.Last() : Polygon[Index - 1];
    const FVector& B = Polygon[Index];
    Next.Add(A + (B - A) * (DA / (DA - DB)));
    if (DB >= 0) Next.Add(B);
    DA = DB;
    for (++Index; Index < Count; ++Index)
    {
        const FVector& Prev = Polygon[Index - 1];
        const FVector& Current = Polygon[Index];
        DB = FVector::DotProduct(Normal, Current) + Plane.W;
        if ((DA >= 0) != (DB >= 0)) Next.Add(Prev + (Current - Prev) * (DA / (DA - DB)));
        if (DB >= 0) Next.Add(Current);
        DA = DB;
    }
    Polygon = MoveTemp(Next);
}

FMeshGuidedTarget MakeTarget(const FVector& Origin, const FVector& Relative, int32 TriangleIndex)
{
    FMeshGuidedTarget Target;
    Target.PointWorldCm = Origin + Relative;
    Target.DirectionWorld = Relative.GetSafeNormal();
    Target.TriangleIndex = TriangleIndex;
    return Target;
}
}

bool FRGLMeshGuided::Build(const TArray<FMeshGuidedTriangle>& Triangles, uint64 MeshGeneration, FMeshGuidedMesh& Out, FMeshGuidedProfile* Profile)
{
    if (Profile) { *Profile = FMeshGuidedProfile(); Profile->BuildInputTriangles = Triangles.Num(); }
    FPhaseTimer Timer(Profile ? &Profile->BuildMs : nullptr);
    Out = FMeshGuidedMesh();
    if (Triangles.IsEmpty()) return false;
    for (const FMeshGuidedTriangle& T : Triangles)
        if (!Finite(T.A) || !Finite(T.B) || !Finite(T.C) || FVector::CrossProduct(T.B-T.A, T.C-T.A).SizeSquared() < 1.e-16) return false;
    Out.MeshGeneration = MeshGeneration; Out.Triangles = Triangles;
    for (int32 I = 0; I < Triangles.Num(); ++I) Out.Order.Add(I);
    BuildNode(Out, 0, Out.Order.Num()); if (Profile) Profile->BuildNodes = Out.Nodes.Num(); return true;
}

EMeshGuidedResult FRGLMeshGuided::Propose(const FMeshGuidedMesh& Mesh, const FMeshGuidedProbe& Probe,
    uint64 CurrentSceneGeneration, double H, double V, double MinRangeCm, double MaxRangeCm,
    int32 MaxTargets, TArray<FMeshGuidedTarget>& Out, FMeshGuidedProfile* Profile, EMeshGuidedPath Path, bool bPreferFar)
{
    if (Profile) *Profile = FMeshGuidedProfile();
    FPhaseTimer Validate(Profile ? &Profile->ValidateMs : nullptr);
    Out.Reset();
    if (!Probe.bHit) return EMeshGuidedResult::CenterMiss;
    if (Probe.SceneGeneration != CurrentSceneGeneration || Probe.MeshGeneration != Mesh.MeshGeneration) return EMeshGuidedResult::StaleSnapshot;
    const FVector D = Probe.DirectionWorld.GetSafeNormal();
    const FVector U = Probe.HorizontalWorld.GetSafeNormal();
    if (Probe.EntityId == INDEX_NONE || Mesh.Nodes.IsEmpty() || !Finite(Probe.OriginWorldCm) || !Finite(Probe.HitWorldCm) || !Finite(Probe.NormalWorld) || Probe.NormalWorld.IsNearlyZero() || D.IsNearlyZero() || !Finite(D) || !Finite(U) || U.IsNearlyZero() || FMath::Abs(FVector::DotProduct(D,U)) > 1.e-4 || !FMath::IsFinite(H) || !FMath::IsFinite(V) || H < 0 || V < 0 || H >= 179 || V >= 179 || ((H == 0) != (V == 0)) || !FMath::IsFinite(MinRangeCm) || !FMath::IsFinite(MaxRangeCm) || MinRangeCm < 0 || MaxRangeCm <= MinRangeCm || MaxTargets < 0 || Probe.LocalToWorld.ContainsNaN() || Probe.LocalToWorld.GetScale3D().GetAbsMin() < 1.e-8) return EMeshGuidedResult::InvalidInput;
    const double AnchorRange = FVector::DotProduct(Probe.HitWorldCm - Probe.OriginWorldCm, D);
    // RGL hit/pose fields are float meters. Subtraction and normalization in double can
    // put a valid boundary hit a few float rounding steps outside its requested range.
    // This allowance validates the probe only; clipping and subsequent queries keep the original range.
    const double FloatScaleCm = FMath::Max(MaxRangeCm, FMath::Max(Probe.OriginWorldCm.GetAbsMax(), Probe.HitWorldCm.GetAbsMax()));
    const double RangeRoundoffCm = 16.0 * std::numeric_limits<float>::epsilon() * FMath::Max(1.0, FloatScaleCm);
    if (AnchorRange < MinRangeCm - RangeRoundoffCm || AnchorRange > MaxRangeCm + RangeRoundoffCm || FVector::CrossProduct(Probe.HitWorldCm - Probe.OriginWorldCm, D).Size() > 0.1) return EMeshGuidedResult::InvalidInput;
    if (MaxTargets == 0 || H == 0) return EMeshGuidedResult::Ok;
    if (Path != EMeshGuidedPath::Legacy && Path != EMeshGuidedPath::FrustumMask && Path != EMeshGuidedPath::EllipticalCone)
        return EMeshGuidedResult::InvalidInput;
    Validate.Stop();
    FPhaseTimer BoundsTimer(Profile ? &Profile->BoundsMs : nullptr);
    const FVector W = FVector::CrossProduct(D,U).GetSafeNormal();
    const bool bEllipse = Path == EMeshGuidedPath::EllipticalCone;
    const bool bCullConeTriangles = bEllipse &&
        RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EConePass::LeafPlanes);
    const bool bClassifyPlanes = RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EPass::GeometryClassification);
    const FVector Right = bEllipse ? FVector::CrossProduct(W, D).GetSafeNormal() : U;
    const double TH = FMath::Tan(FMath::DegreesToRadians(H * 0.5)), TV = FMath::Tan(FMath::DegreesToRadians(V * 0.5));
    // Bounding box enclosing the entire elliptical cone truncated at MaxRangeCm.
    FBox Query(ForceInit); Query += Probe.LocalToWorld.InverseTransformPosition(Probe.OriginWorldCm);
    for (int32 X : {-1, 1}) for (int32 Y : {-1, 1})
        Query += Probe.LocalToWorld.InverseTransformPosition(Probe.OriginWorldCm + MaxRangeCm * (D + X*TH*Right + Y*TV*W));
    TOptional<FRGLEllipticalConeIntersection> Cone;
    if (bEllipse) Cone.Emplace(TH, TV, MinRangeCm, MaxRangeCm);
    TOptional<FRGLMeshFrustumMask> Frustum;
    if (Path != EMeshGuidedPath::Legacy)
        Frustum.Emplace(D, Right, W, TH, TV, bEllipse ? Cone->GetNearDepth() : MinRangeCm,
            MaxRangeCm, bEllipse, Probe.OriginWorldCm, Probe.LocalToWorld);
    BoundsTimer.Stop();
    FPhaseTimer TraverseTimer(Profile ? &Profile->TraverseMs : nullptr);
    struct FMaskedIndex { int32 Index; uint32 Mask; };
    TArray<FMaskedIndex, TInlineAllocator<64>> Stack = {{0, FRGLMeshFrustumMask::FullMask}};
    TArray<FMaskedIndex, TInlineAllocator<16>> Indices;
    while (!Stack.IsEmpty())
    {
        const FMaskedIndex Entry = Stack.Pop(EAllowShrinking::No);
        const FMeshGuidedNode& N = Mesh.Nodes[Entry.Index];
        uint32 Mask = Entry.Mask;
        if (Profile) ++Profile->VisitedNodes;
        if (!N.Bounds.Intersect(Query) || (Frustum && !Frustum->Intersects(N.Bounds, Mask))) continue;
        if (N.Count)
        {
            for (int32 I = 0; I < N.Count; ++I) Indices.Add({Mesh.Order[N.First + I], Mask});
            if (Profile) Profile->VisitedTriangles += N.Count;
        }
        else
        {
            Stack.Add({N.Left, Mask});
            Stack.Add({N.Right, Mask});
        }
    }
    TraverseTimer.Stop();
    FPhaseTimer SortTimer(Profile ? &Profile->SortMs : nullptr);
    if (!bEllipse) Indices.Sort([](const FMaskedIndex& A, const FMaskedIndex& B) { return A.Index < B.Index; });
    SortTimer.Stop();
    struct FRankedTarget { FMeshGuidedTarget Target; double RangeSq; };
    TArray<FRankedTarget, TInlineAllocator<8>> Ranked;
    const auto Better = [bPreferFar](const FRankedTarget& A, const FRankedTarget& B)
    {
        if (A.RangeSq == B.RangeSq) return A.Target.TriangleIndex < B.Target.TriangleIndex;
        return bPreferFar ? A.RangeSq > B.RangeSq : A.RangeSq < B.RangeSq;
    };
    const auto Worse = [&](const FRankedTarget& A, const FRankedTarget& B) { return Better(B, A); };
    for (const FMaskedIndex& Entry : Indices)
    {
        FPhaseTimer ClipTimer(Profile ? &Profile->ClipMs : nullptr);
        const int32 Id = Entry.Index;
        const auto& T = Mesh.Triangles[Id];
        const FVector A = Probe.LocalToWorld.TransformPosition(T.A) - Probe.OriginWorldCm;
        const FVector B = Probe.LocalToWorld.TransformPosition(T.B) - Probe.OriginWorldCm;
        const FVector C = Probe.LocalToWorld.TransformPosition(T.C) - Probe.OriginWorldCm;
        if (bEllipse)
        {
            const auto ToBeam = [&](const FVector& P)
            {
                return FVector(FVector::DotProduct(P, Right), FVector::DotProduct(P, W), FVector::DotProduct(P, D));
            };
            const FMeshGuidedTriangle BeamTriangle{ToBeam(A), ToBeam(B), ToBeam(C)};
            if (bCullConeTriangles && Cone->RejectsBySidePlanes(BeamTriangle)) continue;
            if (Profile) ++Profile->ClippedTriangles;
            FVector Point;
            if (!Cone->FindTarget(BeamTriangle, bPreferFar, Point)) continue;
            if (Profile) ++Profile->NonemptyClips;
            ClipTimer.Stop();
            FPhaseTimer EmitTimer(Profile ? &Profile->CentroidEmitMs : nullptr);
            const FVector Relative = Point.X * Right + Point.Y * W + Point.Z * D;
            if (Relative.IsNearlyZero()) continue;
            const FRankedTarget Candidate{MakeTarget(Probe.OriginWorldCm, Relative, Id), Relative.SizeSquared()};
            if (Ranked.Num() == MaxTargets)
            {
                if (!Better(Candidate, Ranked.HeapTop())) continue;
                Ranked.HeapPopDiscard(Worse, EAllowShrinking::No);
            }
            Ranked.HeapPush(Candidate, Worse);
            continue;
        }

        if (Profile) ++Profile->ClippedTriangles;
        TArray<FVector, TInlineAllocator<24>> InlinePolygon;
        TArray<FVector> LegacyPolygon;
        TArrayView<const FVector> Polygon;
        if (Frustum)
        {
            auto& P = InlinePolygon;
            P = {A, B, C};
            if (bClassifyPlanes)
            {
                for (uint32 Mask = Entry.Mask; Mask && !P.IsEmpty(); Mask &= Mask - 1)
                {
                    ClipClassified(P, Frustum->RelativeWorldPlane(FMath::CountTrailingZeros(Mask)));
                }
            }
            else
            {
                for (int32 I = 0; I < FRGLMeshFrustumMask::PlaneCount && !P.IsEmpty(); ++I)
                {
                    if (!(Entry.Mask & (1u << I))) continue;
                    const FPlane& Plane = Frustum->RelativeWorldPlane(I);
                    Clip(P, FVector(Plane.X, Plane.Y, Plane.Z), Plane.W);
                }
            }
            Polygon = MakeArrayView(P);
        }
        else
        {
            auto& P = LegacyPolygon;
            P = {A, B, C};
            Clip(P, D, -MinRangeCm); Clip(P, -D, MaxRangeCm);
            constexpr int32 Sides = FRGLMeshFrustumMask::Sides;
            const double Inradius = FMath::Cos(PI / Sides);
            for (int32 I = 0; I < Sides && !P.IsEmpty(); ++I)
            {
                const double Angle = 2 * PI * I / Sides;
                Clip(P, Inradius * D - FMath::Cos(Angle) / TH * U - FMath::Sin(Angle) / TV * W, 0);
            }
            Polygon = MakeArrayView(P);
        }
        if (Polygon.Num() < 3) continue;
        if (Profile) ++Profile->NonemptyClips;
        ClipTimer.Stop();
        FPhaseTimer EmitTimer(Profile ? &Profile->CentroidEmitMs : nullptr);
        FVector Center = FVector::ZeroVector;
        for (const FVector& P : Polygon) Center += P;
        Center /= Polygon.Num();
        if (Center.IsNearlyZero()) continue;
        FMeshGuidedTarget Target = MakeTarget(Probe.OriginWorldCm, Center, Id);
        Target.SampleIndex = Out.Num() + 1;
        Out.Add(Target);
        if (Profile) ++Profile->Proposals;
        if (Out.Num() == MaxTargets) break;
    }
    if (bEllipse)
    {
        FPhaseTimer EmitTimer(Profile ? &Profile->CentroidEmitMs : nullptr);
        Ranked.Sort(Better);
        for (FRankedTarget& Candidate : Ranked)
        {
            Candidate.Target.SampleIndex = Out.Num() + 1;
            Out.Add(Candidate.Target);
        }
        if (Profile) Profile->Proposals = Out.Num();
    }
    return EMeshGuidedResult::Ok;
}
