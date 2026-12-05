#include "RGLBeamVisibilityReference.h"
#include "RGLSurfaceSelectionCore.h"
#include "RGLEllipticalConeIntersection.h"
#include "HAL/PlatformTime.h"
#include <limits>

namespace RGLBeamVisibility
{
using FPolygon = TArray<FVector, TInlineAllocator<8>>;

// Discard a whole fragment only when a separating side plane puts every vertex
// outside the enclosing cone. All later shadow cuts are convex combinations.
bool OutsideCone(const FPolygon &Poly, double H, double V, double Slack)
{
    uint8 Common = 15;
    for (const FVector &P : Poly)
    {
        const double X = H * P.Z + Slack, Y = V * P.Z + Slack;
        const uint8 Mask = (P.X > X ? 1 : 0) | (-P.X > X ? 2 : 0) | (P.Y > Y ? 4 : 0) | (-P.Y > Y ? 8 : 0);
        Common &= Mask;
        if (!Common)
            return false;
    }
    return true;
}

bool HasArea(const FPolygon &Polygon)
{
    for (int32 I = 1; I + 1 < Polygon.Num(); ++I)
        if (!FVector::CrossProduct(Polygon[I] - Polygon[0], Polygon[I + 1] - Polygon[0]).IsZero())
            return true;
    return false;
}

// Intersect a convex polygon with both halves of the plane in a single pass.
void Split(const FPolygon &Polygon, const FPlane &Plane, FPolygon &Inside, FPolygon &Outside)
{
    FVector A = Polygon.Last();
    double DA = Plane.PlaneDot(A);
    for (const FVector &B : Polygon)
    {
        const double DB = Plane.PlaneDot(B);
        if ((DA < 0 && DB > 0) || (DA > 0 && DB < 0))
        {
            const FVector Crossing = A + (B - A) * (DA / (DA - DB));
            Inside.Add(Crossing);
            Outside.Add(Crossing);
        }
        if (DB >= 0)
            Inside.Add(B);
        if (DB <= 0)
            Outside.Add(B);
        A = B;
        DA = DB;
    }
}

// The shadow is the angular footprint of the blocker intersected with the
// half-space behind its plane. This also splits faces whose depth order changes.
void SubtractShadow(FPolygon &&Piece, const FPlane (&Planes)[4], TArray<FPolygon> &Remaining)
{
    // Equal-depth faces do not hide each other. Handle the depth plane first.
    double MaxBehind = -TNumericLimits<double>::Max();
    double Scale = FMath::Max(1., FMath::Abs(Planes[0].W));
    for (const FVector &P : Piece)
    {
        MaxBehind = FMath::Max(MaxBehind, Planes[0].PlaneDot(P));
        Scale = FMath::Max(Scale, P.GetAbsMax());
    }
    if (MaxBehind <= 64 * std::numeric_limits<double>::epsilon() * Scale)
    {
        Remaining.Add(MoveTemp(Piece));
        return;
    }

    FPolygon Clipped;
    const FPolygon *Pending = &Piece;
    const int32 Start = Remaining.Num();
    for (const FPlane &Plane : Planes)
    {
        {
            bool AllInside = true, AllOutside = true;
            for (const FVector &Vertex : *Pending)
            {
                const double Distance = Plane.PlaneDot(Vertex);
                AllInside &= Distance > 0.;
                AllOutside &= Distance < 0.;
                if (!AllInside && !AllOutside)
                    break;
            }
            if (AllInside)
                continue;
            if (AllOutside)
            {
                Remaining.SetNum(Start, EAllowShrinking::No);
                Remaining.Add(MoveTemp(Piece));
                return;
            }
        }
        FPolygon Inside, Outside;
        Split(*Pending, Plane, Inside, Outside);
        if (!HasArea(Inside))
        {
            // Empty shadow intersection. Preserve the original edges and avoid artificial fragments.
            Remaining.SetNum(Start, EAllowShrinking::No);
            Remaining.Add(MoveTemp(Piece));
            return;
        }
        if (HasArea(Outside))
            Remaining.Add(MoveTemp(Outside));
        Clipped = MoveTemp(Inside);
        Pending = &Clipped;
    }
}
}

void FRGLBeamVisibilityReference::Add(const FMeshGuidedTriangle &Triangle, bool bMirrored, int32 Entity,
                                      int32 TriangleIndex)
{
    const FVector Cross = FVector::CrossProduct(Triangle.B - Triangle.A, Triangle.C - Triangle.A);
    if (Cross.IsZero())
        return;
    const FVector N = Cross.GetSafeNormal(0.);
    const double Offset = FVector::DotProduct(N, Triangle.A);
    // Degenerate or exactly edge-on as seen from the origin: zero solid angle.
    if (Offset == 0. || !FMath::IsFinite(Offset))
        return;
    const double Sign = Offset > 0 ? 1. : -1.;
    FFace &Face = Faces.AddDefaulted_GetRef();
    Face.Triangle = Triangle;
    Face.Entity = Entity;
    Face.Index = TriangleIndex;
    // UE -> RGL reflects Y; the RGL winding normal has the opposite facing sign.
    Face.bFront = bMirrored ? Offset < 0 : Offset > 0;
    Face.Shadow[0] = FPlane(Sign * N, Sign * Offset);
    const FVector V[] = {Triangle.A, Triangle.B, Triangle.C};
    for (int32 I = 0; I < 3; ++I)
    {
        const FVector Side = FVector::CrossProduct(V[I], V[(I + 1) % 3]).GetSafeNormal(0.);
        Face.Shadow[I + 1] = FPlane(Sign * Side, 0.);
    }
}

bool FRGLBeamVisibilityReference::FirstAlongDirection(const FVector &Direction, double FarCm, FVector &Point,
                                                      int32 &Entity, int32 &TriangleIndex, bool &bFront) const
{
    const FFace *First = nullptr;
    if (Direction.Z > FMath::Max(FMath::Abs(Direction.X), FMath::Abs(Direction.Y)))
    {
        const RGLSurfaceSelection::FPositiveZRay Ray(Direction.X, Direction.Y, Direction.Z);
        for (const FFace &Face : Faces)
        {
            const auto &T = Face.Triangle;
            const auto Hit = Ray.Intersect(T.A, T.B, T.C, FarCm);
            if (Hit && (!First || *Hit < FarCm))
            {
                FarCm = *Hit;
                First = &Face;
            }
        }
    }
    else
    {
        for (const FFace &Face : Faces)
        {
            const auto &T = Face.Triangle;
            const auto Hit =
                RGLSurfaceSelection::IntersectTriangle(FVector::ZeroVector, Direction, T.A, T.B, T.C, 0., FarCm);
            if (Hit && (!First || *Hit < FarCm))
            {
                FarCm = *Hit;
                First = &Face;
            }
        }
    }
    if (!First)
        return false;
    Point = Direction * FarCm;
    Entity = First->Entity;
    TriangleIndex = First->Index;
    bFront = First->bFront;
    return true;
}

bool FRGLBeamVisibilityReference::ClearsForegroundEdges(const FVector &Point, double MarginCm) const
{
    // At each foreground plane compare the ray to all three edges of its
    // projected triangle. Back faces cast the same opaque shadow as front faces.
    for (const FFace &Face : Faces)
    {
        const FPlane &Plane = Face.Shadow[0];
        if (Plane.PlaneDot(Point) <= MarginCm)
            continue;
        const FVector Crossing = Point * (Plane.W / FVector::DotProduct(Plane, Point));
        if (Face.Shadow[1].PlaneDot(Crossing) >= -MarginCm && Face.Shadow[2].PlaneDot(Crossing) >= -MarginCm &&
            Face.Shadow[3].PlaneDot(Crossing) >= -MarginCm)
            return false;
    }
    return true;
}

bool FRGLBeamVisibilityReference::IsFirstSurface(const FFace &Face, const FVector &Point) const
{
    // Ray parameter 1 is the proposed point in the original triangle's frame.
    const auto Hit = [&](const FFace &F, double Near, double Far) {
        const auto &T = F.Triangle;
        return RGLSurfaceSelection::IntersectTriangle(FVector::ZeroVector, Point, T.A, T.B, T.C, Near, Far).has_value();
    };
    constexpr double RelativeSlack = 1.e-9;
    if (!Hit(Face, 1. - RelativeSlack, 1. + RelativeSlack))
        return false;
    const double SideSlack = 1.e-10 * (1. + Point.GetAbsMax());
    for (const FFace &Blocker : Faces)
    {
        if (&Blocker == &Face)
            continue;
        // W is positive for every recorded plane. Ignore equal-depth surfaces.
        if (Blocker.Shadow[0].PlaneDot(Point) <= RelativeSlack * Blocker.Shadow[0].W)
            continue;
        if (Blocker.Shadow[1].PlaneDot(Point) < -SideSlack || Blocker.Shadow[2].PlaneDot(Point) < -SideSlack ||
            Blocker.Shadow[3].PlaneDot(Point) < -SideSlack)
            continue;
        if (Hit(Blocker, 0., 1. - RelativeSlack))
            return false;
    }
    return true;
}

bool FRGLBeamVisibilityReference::Select(const FRGLEllipticalConeIntersection &Cone, bool bPreferFar, FVector &Aim,
                                         int32 &Entity, int32 &TriangleIndex)
{
    using namespace RGLBeamVisibility;
    Entity = TriangleIndex = INDEX_NONE;
    Faces.Sort(
        [](const FFace &A, const FFace &B) { return A.Entity == B.Entity ? A.Index < B.Index : A.Entity < B.Entity; });
    bool bFound = false;
    double BestRangeSq = 0.;
    const double H = Cone.GetHorizontalTangent(), V = Cone.GetVerticalTangent();
    const auto HalfWidth = [H, V](const FPlane &P) { return FMath::Abs(P.X) * H + FMath::Abs(P.Y) * V; };
    const double AngleMargin = 1.e-10 * (1. + H + V);
    double CoveredDepth = TNumericLimits<double>::Max();
    {
        for (const FFace &F : Faces)
        {
            const FPlane &P = F.Shadow[0];
            const double Den = P.Z - HalfWidth(P) - AngleMargin;
            if (Den <= 0.)
                continue;
            bool bComplete = true;
            for (int32 I = 1; I < 4; ++I)
                bComplete &= F.Shadow[I].Z > HalfWidth(F.Shadow[I]) + AngleMargin;
            if (bComplete)
                CoveredDepth = FMath::Min(CoveredDepth, P.W / Den);
        }
    }
    const FFace *WinningFace = nullptr;
    FMeshGuidedTriangle WinningPiece;
    auto &Scratch = ClipScratch;
    auto &Pieces = ClipPieces;
    for (const FFace &Face : Faces)
    {
        if (!Face.bFront)
            continue;
        if (CoveredDepth < TNumericLimits<double>::Max())
        {
            const auto &P = Face.Shadow[0];
            const double Den = P.Z + HalfWidth(P) + AngleMargin;
            if (Den > 0. && P.W / Den > CoveredDepth + 1.e-8 * (1. + CoveredDepth))
                continue;
        }
        // The remaining pieces lie inside the original triangle. This rejects
        // only a target; every face stays in the blocker list of the other targets.
        if (bFound)
        {
            const auto &T = Face.Triangle;
            const double Upper = FMath::Max3(T.A.SizeSquared(), T.B.SizeSquared(), T.C.SizeSquared());
            const double Margin = 1.e-9 * FMath::Max3(1., Upper, BestRangeSq);
            if (bPreferFar && Upper + Margin < BestRangeSq)
                continue;
            if (!bPreferFar)
            {
                const FBox Box(T.A.ComponentMin(T.B).ComponentMin(T.C), T.A.ComponentMax(T.B).ComponentMax(T.C));
                if (Box.ComputeSquaredDistanceToPoint(FVector::ZeroVector) > BestRangeSq + Margin)
                    continue;
            }
        }
        const auto EvaluatePiece = [&](const FMeshGuidedTriangle &Tri) {
            FVector P;
            if (!Cone.FindTarget(Tri, bPreferFar, P))
                return;
            // A policy extremum on the axis can lie on a shared triangle edge.
            // Keep it when the exact axial direction can see the selected face.
            bool bVerifiedAxis = false;
            if (FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) <= 1.e-12 * P.Z)
            {
                const FVector Axial(0., 0., P.Z);
                bVerifiedAxis = IsFirstSurface(Face, Axial);
                if (bVerifiedAxis)
                    P = Axial;
            }
            // Aim inside the surviving fragment, including newly cut occlusion edges.
            if (!bVerifiedAxis)
            {
                const FVector Center = (Tri.A + Tri.B + Tri.C) / 3.;
                const double Radius =
                    FMath::Max3((Tri.A - Center).Size(), (Tri.B - Center).Size(), (Tri.C - Center).Size());
                if (Radius > 0.)
                {
                    const double Weight = FMath::Min(.02, .02 / Radius);
                    const FMeshGuidedTriangle Inner{FMath::Lerp(Tri.A, Center, Weight),
                                                    FMath::Lerp(Tri.B, Center, Weight),
                                                    FMath::Lerp(Tri.C, Center, Weight)};
                    FVector Interior;
                    if (Cone.FindTarget(Inner, bPreferFar, Interior))
                        P = Interior;
                }
            }
            const double RangeSq = P.SizeSquared();
            const bool bTieWins = RangeSq == BestRangeSq &&
                                  (Face.Entity < Entity || (Face.Entity == Entity && Face.Index < TriangleIndex));
            if (!bFound || (bPreferFar ? RangeSq > BestRangeSq : RangeSq < BestRangeSq) || bTieWins)
            {
                if (!bVerifiedAxis)
                {
                    if (!IsFirstSurface(Face, P))
                    {
                        return;
                    }
                }
                WinningFace = &Face;
                bFound = true;
                BestRangeSq = RangeSq;
                WinningPiece = Tri;
                Aim = P;
                Entity = Face.Entity;
                TriangleIndex = Face.Index;
            }
        };
        Pieces.Reset();
        Pieces.Add(FPolygon{Face.Triangle.A, Face.Triangle.B, Face.Triangle.C});
        const auto &T = Face.Triangle;
        const double TargetScale = 1. + FMath::Max3(T.A.GetAbsMax(), T.B.GetAbsMax(), T.C.GetAbsMax());
        for (const FFace &Blocker : Faces)
        {
            if (&Face == &Blocker)
                continue;
            {
                // If the complete target is strictly outside a shadow half-space,
                // none of its surviving fragments can intersect this shadow.
                bool bOutside = false;
                for (const FPlane &Plane : Blocker.Shadow)
                {
                    const double Margin = 1.e-8 * (TargetScale + FMath::Abs(Plane.W));
                    if (Plane.PlaneDot(T.A) < -Margin && Plane.PlaneDot(T.B) < -Margin && Plane.PlaneDot(T.C) < -Margin)
                    {
                        bOutside = true;
                        break;
                    }
                }
                if (bOutside)
                    continue;
            }
            auto &Remaining = Scratch;
            Remaining.Reset();
            for (FPolygon &Piece : Pieces)
            {
                const int32 Start = Remaining.Num();
                SubtractShadow(MoveTemp(Piece), Blocker.Shadow, Remaining);
                if (Remaining.Num() > Start + 1)
                {
                    // Stable removal preserves candidate and tie order.
                    const double Slack =
                        1.e-9 * (1. + H + V) * (1. + FMath::Max3(T.A.GetAbsMax(), T.B.GetAbsMax(), T.C.GetAbsMax()));
                    for (int32 J = Remaining.Num() - 1; J >= Start; --J)
                        if (OutsideCone(Remaining[J], H, V, Slack))
                            Remaining.RemoveAt(J, 1, EAllowShrinking::No);
                }
            }
            Swap(Pieces, Remaining);
            if (Pieces.IsEmpty())
                break;
        }

        for (const FPolygon &Piece : Pieces)
        {
            for (int32 I = 1; I + 1 < Piece.Num(); ++I)
            {
                const FMeshGuidedTriangle Tri{Piece[0], Piece[I], Piece[I + 1]};
                EvaluatePiece(Tri);
            }
        }
    }
    if (bFound)
    {
        FVector Inset = Aim;
        Cone.InsetReferenceRim(WinningPiece, Inset);
        if (IsFirstSurface(*WinningFace, Inset))
            Aim = Inset;
    }
    return bFound;
}
