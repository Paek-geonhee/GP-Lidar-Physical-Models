#include "RGLVisibleSurface.h"
#include <limits>
#include "RGLBeamVisibilityReference.h"
#include "RGLBeamWorldIndex.h"

#include "HAL/PlatformTime.h"
#include "RGLEllipticalConeIntersection.h"
#include "RGLSurfaceSelectionCore.h"

namespace
{
template <class Accept, class Visit>
void VisitLeafNodes(const TArray<FMeshGuidedNode> &Nodes, uint32 InitialMask, Accept &&AcceptNode, Visit &&VisitNode)
{
    struct FPending
    {
        int32 Index;
        uint32 Mask;
    };
    TArray<FPending, TInlineAllocator<64>> Stack{{0, InitialMask}};
    while (!Stack.IsEmpty())
    {
        FPending Pending = Stack.Pop(EAllowShrinking::No);
        const FMeshGuidedNode &Node = Nodes[Pending.Index];
        if (!AcceptNode(Node.Bounds, Pending.Mask))
            continue;
        if (Node.Count != 0)
        {
            VisitNode(Pending.Index);
            continue;
        }
        Stack.Add({Node.Right, Pending.Mask});
        Stack.Add({Node.Left, Pending.Mask});
    }
}

template <class Accept, class Visit>
void VisitLeaves(const TArray<FMeshGuidedNode> &Nodes, uint32 InitialMask, Accept &&AcceptNode, Visit &&VisitLeaf)
{
    VisitLeafNodes(Nodes, InitialMask, AcceptNode, [&](int32 Index) {
        const auto &Node = Nodes[Index];
        for (int32 I = Node.First; I < Node.First + Node.Count; ++I)
            VisitLeaf(I);
    });
}

bool LeafBlocksSegment(const FMeshGuidedMesh &Mesh, const FMeshGuidedNode &Node, const FVector &Origin,
                       const FVector &Direction, double Far)
{
    for (int32 I = Node.First; I < Node.First + Node.Count; ++I)
    {
        const auto &T = Mesh.Triangles[Mesh.Order[I]];
        if (RGLSurfaceSelection::IntersectTriangle(Origin, Direction, T.A, T.B, T.C, 0., Far))
            return true;
    }
    return false;
}

// The immutable world BVH contains every opaque triangle in this generation.
// An open sight segment needs only one blocker, including back faces.
bool WorldSegmentBlocked(const FMeshGuidedMesh &Mesh, const FVector &Origin, const FVector &Direction, double Far)
{
    if (Far < 0.)
        return false;
    TArray<int32, TInlineAllocator<64>> Stack{0};
    while (!Stack.IsEmpty())
    {
        const auto &Node = Mesh.Nodes[Stack.Pop(EAllowShrinking::No)];
        if (!RGLSurfaceSelection::IntersectsBox(Origin, Direction, Node.Bounds.Min, Node.Bounds.Max, 0., Far))
            continue;
        if (!Node.Count)
        {
            Stack.Add(Node.Left);
            Stack.Add(Node.Right);
            continue;
        }
        if (LeafBlocksSegment(Mesh, Node, Origin, Direction, Far))
            return true;
    }
    return false;
}
struct FBeamFrame
{
    FVector Origin, Forward, Right, Up;

    FVector Local(const FVector &World) const
    {
        const FVector P = World - Origin;
        return {FVector::DotProduct(P, Right), FVector::DotProduct(P, Up), FVector::DotProduct(P, Forward)};
    }

    FVector WorldDirection(const FVector &LocalVector) const
    {
        return Right * LocalVector.X + Up * LocalVector.Y + Forward * LocalVector.Z;
    }
};

// RGL shootSamplingRay subtracts two float world points one metre apart.
// In particular, its OptiX tmax applies to this direction before normalisation.
FVector NativeRayDirection(const FVector3f &OriginMeters, const FVector &Column)
{
    const FVector3f Tip = OriginMeters + FVector3f(Column);
    return FVector(Tip - OriginMeters);
}

bool RefineConfirmationAim(FRGLBeamVisibilityReference &Faces, const FBeamFrame &Frame, const FVector &AxisColumn,
                           double H, double V, double NearCm, double FarCm, bool bPreferFar, FMeshGuidedTarget &Target,
                           int32 &Entity)
{
    const FVector3f Origin(Frame.Origin / 100.);
    const auto InBeam = [H, V](const FVector &D) {
        return D.Z > 0. && FMath::Square(D.X / H) + FMath::Square(D.Y / V) <= FMath::Square(D.Z) * (1. + 1.e-12);
    };
    struct FPrediction
    {
        FVector Point = FVector::ZeroVector, Column = FVector::ZeroVector;
        int32 Entity = INDEX_NONE, Triangle = INDEX_NONE;
        double Range = 0.;
        bool bUsable = false, bClear = false;
    };
    const auto Rounded = [&](const FVector &Column) {
        return NativeRayDirection(Origin, Column.Equals(Frame.Forward, 1.e-12) ? AxisColumn : Column.GetSafeNormal());
    };
    const auto Predict = [&](const FVector &Column, const FVector &World, const FPrediction *Incumbent) {
        FPrediction Result;
        Result.Column = Column;
        const FVector Local(World.Dot(Frame.Right), World.Dot(Frame.Up), World.Dot(Frame.Forward));
        if (!InBeam(Local))
            return Result;
        bool bFront = false;
        if (Faces.FirstAlongDirection(Local, FarCm, Result.Point, Result.Entity, Result.Triangle, bFront))
        {
            Result.Range = Result.Point.Size();
            Result.bUsable = bFront && InBeam(Local) && FMath::IsWithinInclusive(Result.Range, NearCm, FarCm);
            const double MarginCm =
                8. * std::numeric_limits<float>::epsilon() * (100. + Frame.Origin.GetAbsMax() + Result.Range);
            // Once a clear incumbent exists, an equal or worse range cannot replace it.
            const bool bCanWin = !Incumbent || !Incumbent->bClear ||
                                 (bPreferFar ? Result.Range > Incumbent->Range : Result.Range < Incumbent->Range);
            Result.bClear = Result.bUsable && bCanWin && Faces.ClearsForegroundEdges(Result.Point, MarginCm);
        }
        return Result;
    };
    const FVector Ideal = Frame.Local(Target.PointWorldCm);
    const FVector OriginalDirection = Rounded(Target.DirectionWorld);
    const FPrediction Original = Predict(Target.DirectionWorld, OriginalDirection, nullptr);
    // A shared diagonal on the same surface may belong to either triangle.
    const double PrecisionCm =
        4. * std::numeric_limits<float>::epsilon() * (100. + Frame.Origin.GetAbsMax() + Ideal.Size());
    if (Original.bClear && Original.Entity == Entity && FVector::Dist(Original.Point, Ideal) <= PrecisionCm)
    {
        Target.PointWorldCm = Frame.Origin + Frame.WorldDirection(Original.Point);
        return true;
    }

    const double Step = std::numeric_limits<float>::epsilon() * (1. + FVector(Origin).GetAbsMax());
    const FVector Slopes(Ideal.X / Ideal.Z, Ideal.Y / Ideal.Z, 1.);
    FPrediction Best = Original;
    const auto Consider = [&](const FVector &Column) {
        const FVector World = Rounded(Column);
        const FPrediction Candidate = Predict(Column, World, &Best);
        if (Candidate.bUsable && (!Best.bUsable || (Candidate.bClear && !Best.bClear) ||
                                  (Candidate.bClear == Best.bClear &&
                                   (bPreferFar ? Candidate.Range > Best.Range : Candidate.Range < Best.Range))))
            Best = Candidate;
    };
    Consider(Frame.Forward);
    // Search adjacent representable directions on both sides of a shadow or range edge.
    for (const int32 Radius : {1, 2, 4, 8})
    {
        for (int32 X = -1; X <= 1; ++X)
            for (int32 Y = -1; Y <= 1; ++Y)
            {
                if (X == 0 && Y == 0)
                    continue;
                const FVector D = Slopes + FVector(X * Step * Radius, Y * Step * Radius, 0.);
                if (InBeam(D))
                    Consider(Frame.WorldDirection(D.GetSafeNormal()));
            }
    }
    // The visible sliver can follow the rim almost tangentially. Stepping only
    // around its extremum can then miss the entire sliver. Solve again on the
    // clipped faces with an inset beam and range, and verify on the original beam.
    const double IdealRange = Ideal.Size();
    for (const double Margin : {Step, 4. * Step, 16. * Step})
    {
        const double Loss = bPreferFar ? IdealRange - Best.Range : Best.Range - IdealRange;
        if (Best.bClear && Loss <= .1)
            break; // one millimetre in beam coordinates
        const double RangeMargin = Margin * IdealRange;
        if (Margin >= FMath::Min(H, V) || FarCm - NearCm <= 2. * RangeMargin)
            break;
        const FRGLEllipticalConeIntersection Inner(H - Margin, V - Margin, NearCm + RangeMargin, FarCm - RangeMargin);
        FVector Inset;
        int32 InsetEntity, InsetTriangle;
        if (Faces.Select(Inner, bPreferFar, Inset, InsetEntity, InsetTriangle))
            Consider(Frame.WorldDirection(Inset.GetSafeNormal()));
    }
    if (Best.bUsable)
    {
        Entity = Best.Entity;
        Target.TriangleIndex = Best.Triangle;
        Target.DirectionWorld = Best.Column;
        Target.PointWorldCm = Frame.Origin + Frame.WorldDirection(Best.Point);
    }
    return Best.bUsable;
}

// A point in the beam is the axial segment plus an offset in its elliptical
// cross-section. Expand each world-space slab by that ellipse's support at
// maximum range. This test only selects BVH leaves for the exact cone query.
class FBeamSlabQuery
{
  public:
    FBeamSlabQuery(const FBeamFrame &Frame, double H, double V, double Far, const FBox &Root)
        : Origin(Frame.Origin), FarDepth(Far)
    {
        for (int32 Axis = 0; Axis < 3; ++Axis)
        {
            const double D = Frame.Forward[Axis];
            const double Scale = 1. + Far + FMath::Abs(Origin[Axis]) +
                                 FMath::Max(FMath::Abs(Root.Min[Axis]), FMath::Abs(Root.Max[Axis]));
            Error[Axis] = 2.e-12 * Scale;
            Padding[Axis] =
                Far * FMath::Sqrt(FMath::Square(H * Frame.Right[Axis]) + FMath::Square(V * Frame.Up[Axis])) +
                (1.e-9 * (1. + Far) + 256. * std::numeric_limits<double>::epsilon() * Scale);
            Inverse[Axis] = FMath::Abs(D) > 1.e-14 ? 1. / D : 0.;
            if (Inverse[Axis] == 0.)
                Padding[Axis] += FMath::Abs(D) * Far;
        }
    }
    // A segment from the origin is contained if its endpoint lies strictly inside
    // the same swept box used to collect leaves. Reserve slack for slab roundoff.
    bool ContainsSegment(const FVector &Delta, const FVector &Forward) const
    {
        const double Depth = Delta.Dot(Forward);
        if (!(Depth >= 0. && Depth <= FarDepth))
            return false;
        for (int32 Axis = 0; Axis < 3; ++Axis)
        {
            const double Center = Inverse[Axis] == 0. ? 0. : Depth * Forward[Axis];
            if (!(FMath::Abs(Delta[Axis] - Center) + Error[Axis] < Padding[Axis]))
                return false;
        }
        return true;
    }
    bool Intersects(const FBox &Box) const
    {
        double Enter = 0., Exit = FarDepth;
        for (int32 Axis = 0; Axis < 3; ++Axis)
        {
            const double Low = Box.Min[Axis] - Origin[Axis] - Padding[Axis];
            const double High = Box.Max[Axis] - Origin[Axis] + Padding[Axis];
            const double Inv = Inverse[Axis];
            if (Inv == 0.)
            {
                if (Low > 0. || High < 0.)
                    return false;
                continue;
            }
            const double A = Low * Inv, B = High * Inv;
            Enter = FMath::Max(Enter, FMath::Min(A, B));
            Exit = FMath::Min(Exit, FMath::Max(A, B));
            if (Enter > Exit)
                return false;
        }
        return true;
    }

  private:
    FVector Origin, Padding, Inverse, Error;
    double FarDepth;
};
FMeshGuidedTriangle InBeam(const FMeshGuidedTriangle &T, const FTransform &Transform, const FBeamFrame &Frame)
{
    return {Frame.Local(Transform.TransformPosition(T.A)), Frame.Local(Transform.TransformPosition(T.B)),
            Frame.Local(Transform.TransformPosition(T.C)), T.Section};
}
}

FRGLVisibleSurface::FRGLVisibleSurface(const FRGLDivergenceSceneSnapshot &InScene) : Scene(InScene)
{
    Entries.Reserve(Scene.Entities.Num());
    for (const auto &Pair : Scene.Entities)
    {
        const auto &E = Pair.Value;
        const bool bValidTransform = !E.LocalToWorld.ContainsNaN() && E.LocalToWorld.GetScale3D().GetAbsMin() >= 1.e-8;
        const bool bHasTopology = bValidTransform && E.Mesh.IsValid() && !E.Mesh->Nodes.IsEmpty();
        const FBox Bounds = bHasTopology ? E.Mesh->Nodes[0].Bounds.TransformBy(E.LocalToWorld) : E.WorldBounds;
        if (!Bounds.IsValid || Bounds.Min.ContainsNaN() || Bounds.Max.ContainsNaN())
        {
            bUnboundedEntity = true;
            continue;
        }
        Entries.Add({&E, Bounds, Pair.Key, bHasTopology});
    }
    if (!Entries.IsEmpty())
        BuildNode(0, Entries.Num());
    if (Scene.WorldCache && !bUnboundedEntity)
        WorldIndex = Scene.WorldCache->Get(Scene);
}

int32 FRGLVisibleSurface::BuildNode(int32 First, int32 Count)
{
    const int32 Index = Nodes.AddDefaulted();
    FBox Bounds(ForceInit);
    FBox Centers(ForceInit);
    for (int32 I = First; I < First + Count; ++I)
    {
        Bounds += Entries[I].Bounds;
        Centers += Entries[I].Bounds.GetCenter();
    }
    Nodes[Index].Bounds = Bounds;
    if (Count <= 4)
    {
        Nodes[Index].First = First;
        Nodes[Index].Count = Count;
        return Index;
    }
    const FVector Spread = Centers.GetSize();
    const int32 Axis = Spread.X >= Spread.Y ? (Spread.X >= Spread.Z ? 0 : 2) : (Spread.Y >= Spread.Z ? 1 : 2);
    MakeArrayView(Entries.GetData() + First, Count).Sort([Axis](const FEntry &A, const FEntry &B) {
        const double X = A.Bounds.GetCenter()[Axis], Y = B.Bounds.GetCenter()[Axis];
        return X == Y ? A.Id < B.Id : X < Y;
    });
    const int32 Half = Count / 2;
    const int32 Left = BuildNode(First, Half);
    const int32 Right = BuildNode(First + Half, Count - Half);
    Nodes[Index].Left = Left;
    Nodes[Index].Right = Right;
    return Index;
}

FRGLVisibleSurface::FBlocker FRGLVisibleSurface::FindBlocker(const FVector &Origin, const FVector &Direction,
                                                             double Near, double Far) const
{
    FBlocker Result;
    Result.bUncertain = bUnboundedEntity;
    if (Nodes.IsEmpty() || Far < Near)
        return Result;
    double BestDistance = Far;
    const auto IntersectsWorld = [&](const FBox &Box) {
        return RGLSurfaceSelection::IntersectsBox(Origin, Direction, Box.Min, Box.Max, Near, BestDistance);
    };
    VisitLeaves(
        Nodes, 0, [&](const FBox &Box, uint32 &) { return IntersectsWorld(Box); },
        [&](int32 EntryIndex) {
            const FEntry &Entry = Entries[EntryIndex];
            if (!IntersectsWorld(Entry.Bounds))
                return;
            if (!Entry.bHasTopology)
            {
                Result.bUncertain = true;
                return;
            }
            const FTransform &Transform = Entry.Entity->LocalToWorld;
            const FVector LocalOrigin = Transform.InverseTransformPosition(Origin);
            const FVector LocalDirection = Transform.InverseTransformVector(Direction);
            const auto &Mesh = *Entry.Entity->Mesh;
            VisitLeaves(
                Mesh.Nodes, 0,
                [&](const FBox &Box, uint32 &) {
                    return RGLSurfaceSelection::IntersectsBox(LocalOrigin, LocalDirection, Box.Min, Box.Max, Near,
                                                              BestDistance);
                },
                [&](int32 OrderIndex) {
                    const int32 Triangle = Mesh.Order[OrderIndex];
                    const auto &T = Mesh.Triangles[Triangle];
                    const auto Distance = RGLSurfaceSelection::IntersectTriangle(LocalOrigin, LocalDirection, T.A, T.B,
                                                                                 T.C, Near, BestDistance);
                    if (!Distance)
                        return;
                    if (Result.bHit && *Distance == BestDistance &&
                        (Entry.Id > Result.Entity || (Entry.Id == Result.Entity && Triangle >= Result.Triangle)))
                        return;
                    BestDistance = *Distance;
                    Result.RayParameter = *Distance;
                    Result.Entity = Entry.Id;
                    Result.Triangle = Triangle;
                    Result.bHit = true;
                });
        });
    return Result;
}

EMeshGuidedResult FRGLVisibleSurface::Propose(const FMeshGuidedProbe &Probe, const FRGLDivergenceSettings &Settings,
                                              double NearCm, double FarCm, FMeshGuidedTarget &Target,
                                              int32 &TargetEntity, int32 &TargetSurface,
                                              FMeshGuidedProfile *Profile) const
{
    Target = {};
    TargetEntity = TargetSurface = INDEX_NONE;
    if (bUnboundedEntity)
        return EMeshGuidedResult::InvalidInput;
    if (Nodes.IsEmpty())
        return EMeshGuidedResult::Ok;
    const FVector Forward = Probe.DirectionWorld.GetSafeNormal();
    const FVector Up = FVector::CrossProduct(Forward, Probe.HorizontalWorld).GetSafeNormal();
    const FVector Right = FVector::CrossProduct(Up, Forward).GetSafeNormal();
    if (Forward.IsNearlyZero() || Right.IsNearlyZero() || Probe.OriginWorldCm.ContainsNaN() || Forward.ContainsNaN() ||
        Right.ContainsNaN())
        return EMeshGuidedResult::InvalidInput;
    const FBeamFrame Frame{Probe.OriginWorldCm, Forward, Right, Up};
    const double H = FMath::Tan(FMath::DegreesToRadians(Settings.HorizontalDegrees * 0.5));
    const double V = FMath::Tan(FMath::DegreesToRadians(Settings.VerticalDegrees * 0.5));
    const bool bPreferFar = Settings.ReturnMode == ERGLLidarReturnMode::Last;
    const FRGLEllipticalConeIntersection Cone(H, V, NearCm, FarCm);
    // Objects inside the minimum reportable range can still block a farther return.
    if (!WorldIndex || WorldIndex->Mesh.Nodes.IsEmpty())
        return EMeshGuidedResult::InvalidInput;
    FRGLBeamVisibilityReference Reference;
    const FRGLEllipticalConeIntersection BlockerCone(H, V, 0., FarCm);
    bool bIncomplete = false;
    const double SearchStart = Profile ? FPlatformTime::Seconds() : 0;
    const auto AngularOverlap = [H, V, FarCm](const FMeshGuidedTriangle &T) -> TOptional<bool> {
        const FVector Normal = FVector::CrossProduct(T.B - T.A, T.C - T.A);
        const double Offset = FVector::DotProduct(Normal, T.A);
        const double Scale = FMath::Max3(T.A.GetAbsMax(), T.B.GetAbsMax(), T.C.GetAbsMax());
        if (FMath::Abs(Offset) <= 1.e-11 * (1. + Scale * Normal.GetAbsMax()))
            return {};
        const double Sign = Offset > 0. ? 1. : -1.;
        const FVector P[] = {T.A, T.B, T.C};
        bool bContainsAxis = true;
        for (int32 I = 0; I < 3; ++I)
        {
            const FVector &A = P[I];
            const FVector &B = P[(I + 1) % 3];
            const FVector Side = Sign * FVector::CrossProduct(A, B);
            const double Margin = 1.e-11 * (1. + H + V) * (1. + A.GetAbsMax() * B.GetAbsMax());
            // The maximum of a linear edge function over the angular ellipse
            // is Side.Z + hypot(H*Side.X,V*Side.Y). Square only after checking sign.
            if (Side.Z < -Margin &&
                FMath::Square(Side.Z + Margin) > FMath::Square(H * Side.X) + FMath::Square(V * Side.Y))
                return false;
            bContainsAxis &= Side.Z > Margin;
        }
        if (bContainsAxis && FMath::Abs(Normal.Z) > 1.e-11 * (1. + Normal.GetAbsMax()))
        {
            const double Depth = Offset / Normal.Z;
            const double Margin = 1.e-10 * (1. + FarCm);
            if (Depth > Margin && Depth < FarCm - Margin)
                return true;
        }
        return {};
    };
    const auto InteriorVertex = [&](const FVector &Vtx) {
        if (Vtx.Z <= 0 || Vtx.Z >= FarCm)
            return false;
        return FMath::Square(Vtx.X / H) + FMath::Square(Vtx.Y / V) < FMath::Square(Vtx.Z) * (1. - 1.e-10) &&
               Vtx.SizeSquared() < FMath::Square(FarCm) * (1. - 1.e-10);
    };
    const auto AddReferenceFace = [&](const FMeshGuidedTriangle &T, bool Mirrored, int32 Id, int32 Triangle) {
        if (T.A.ContainsNaN() || T.B.ContainsNaN() || T.C.ContainsNaN())
        {
            bIncomplete = true;
            return;
        }
        if (FVector::CrossProduct(T.B - T.A, T.C - T.A).IsZero())
            return;
        FVector Witness;

        const TOptional<bool> Proof = AngularOverlap(T);
        const bool bOverlaps = Proof.IsSet() ? Proof.GetValue()
                                             : ((InteriorVertex(T.A) || InteriorVertex(T.B) || InteriorVertex(T.C))) ||
                                                   BlockerCone.FindTarget(T, false, Witness);
        if (bOverlaps)
        {
            Reference.Add(T, Mirrored, Id, Triangle);
            if (Profile)
                ++Profile->NonemptyClips;
        }
    };
    const auto &Mesh = WorldIndex->Mesh;
    const FBeamSlabQuery Slab(Frame, H, V, FarCm, Mesh.Nodes[0].Bounds);
    TArray<int32, TInlineAllocator<48>> CollectedLeaves;
    VisitLeafNodes(
        Mesh.Nodes, 0,
        [&](const FBox &Bounds, uint32 &) {
            if (Profile)
                ++Profile->VisitedNodes;
            return Slab.Intersects(Bounds);
        },
        [&](int32 NodeIndex) {
            CollectedLeaves.Add(NodeIndex);
            const auto &Node = Mesh.Nodes[NodeIndex];
            for (int32 Order = Node.First; Order < Node.First + Node.Count; ++Order)
            {
                const int32 Index = Mesh.Order[Order];
                const auto &WorldTri = Mesh.Triangles[Index];
                const FMeshGuidedTriangle T{Frame.Local(WorldTri.A), Frame.Local(WorldTri.B), Frame.Local(WorldTri.C),
                                            WorldTri.Section};
                if (Profile)
                    ++Profile->VisitedTriangles;
                if (Cone.RejectsBySidePlanes(T))
                    continue;
                if (Profile)
                    ++Profile->ClippedTriangles;
                const auto &Source = WorldIndex->Sources[Index];
                AddReferenceFace(T, Source.bMirrored, Source.Entity, Source.Triangle);
            }
        });
    if (Profile)
        Profile->TraverseMs += (FPlatformTime::Seconds() - SearchStart) * 1000;

    if (bIncomplete)
        return EMeshGuidedResult::InvalidInput;
    FVector Aim;
    const double Start = Profile ? FPlatformTime::Seconds() : 0.;
    const bool bSelected = Reference.Select(Cone, bPreferFar, Aim, TargetEntity, Target.TriangleIndex);
    bool bHasTarget = bSelected;
    if (bSelected)
    {
        Target.PointWorldCm = Frame.Origin + Frame.WorldDirection(Aim);
        Target.DirectionWorld = Frame.WorldDirection(Aim.GetSafeNormal());
        bHasTarget = RefineConfirmationAim(Reference, Frame, Probe.DirectionWorld, H, V, NearCm, FarCm, bPreferFar,
                                           Target, TargetEntity);
        if (bHasTarget)
        {
            const FVector Segment = Target.PointWorldCm - Frame.Origin;
            const FVector Sight = Segment.GetSafeNormal();
            const double End = Segment.Size() - .1;
            if (Slab.ContainsSegment(Segment, Frame.Forward))
            {
                for (const int32 Index : CollectedLeaves)
                {
                    const auto &Node = Mesh.Nodes[Index];
                    if (RGLSurfaceSelection::IntersectsBox(Frame.Origin, Sight, Node.Bounds.Min, Node.Bounds.Max, 0.,
                                                           End) &&
                        LeafBlocksSegment(Mesh, Node, Frame.Origin, Sight, End))
                    {
                        bHasTarget = false;
                        break;
                    }
                }
            }
            else
                bHasTarget = !WorldSegmentBlocked(WorldIndex->Mesh, Frame.Origin, Sight, End);
        }
    }
    // A rejected extremum can coexist with a visible surface on the beam axis.
    // Search from zero so back faces and opaque sub-minimum-range surfaces block it.
    if (!bHasTarget)
    {
        const FVector3f OriginMeters(Frame.Origin / 100.);
        const FVector Direction = NativeRayDirection(OriginMeters, Probe.DirectionWorld);
        const FBlocker First = FindBlocker(Frame.Origin, Direction, 0., FarCm);
        if (First.bHit && !First.bUncertain)
        {
            const auto &Entry = Scene.Entities.FindChecked(First.Entity);
            const auto T = InBeam(Entry.Mesh->Triangles[First.Triangle], Entry.LocalToWorld, Frame);
            const FVector Local = Frame.Local(Frame.Origin + Direction * First.RayParameter);
            const double Range = Local.Size();
            const double Winding = FVector::DotProduct(FVector::CrossProduct(T.B - T.A, T.C - T.A), T.A);
            const bool bFront = Entry.LocalToWorld.GetDeterminant() < 0. ? Winding < 0. : Winding > 0.;
            const double Margin =
                8. * std::numeric_limits<float>::epsilon() * (100. + Frame.Origin.GetAbsMax() + Range);
            if (bFront && FMath::IsWithinInclusive(Range, NearCm, FarCm) && Local.Z > 0. &&
                FMath::Square(Local.X / H) + FMath::Square(Local.Y / V) <= FMath::Square(Local.Z) * (1. + 1.e-12) &&
                Reference.ClearsForegroundEdges(Local, Margin))
            {
                Target.PointWorldCm = Frame.Origin + Direction * First.RayParameter;
                Target.DirectionWorld = Frame.Forward;
                Target.TriangleIndex = First.Triangle;
                TargetEntity = First.Entity;
                bHasTarget = true;
            }
        }
    }
    if (bHasTarget)
    {
        Target.SampleIndex = 1;
        TargetSurface = Target.TriangleIndex;
        if (Profile)
            ++Profile->Proposals;
    }
    else
    {
        Target = {};
        TargetEntity = INDEX_NONE;
    }
    if (Profile)
        Profile->VisibilityMs += (FPlatformTime::Seconds() - Start) * 1000;
    return EMeshGuidedResult::Ok;
}
