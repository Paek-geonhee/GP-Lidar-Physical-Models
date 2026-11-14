#include "RGLEllipticalConeIntersection.h"
#include "RGLDivergence/RGLDivergenceOptimization.h"
#include "RGLDivergence/MeshGuided/RGLMeshGuided.h"
#include <cmath>
#include <limits>

namespace
{
constexpr double Roundoff = 64 * std::numeric_limits<double>::epsilon();
using FDepthPolygon = TArray<FVector, TInlineAllocator<6>>;

void ClipDepth(FDepthPolygon& Polygon, double Depth, double Sign)
{
    if (Polygon.IsEmpty()) return;
    FDepthPolygon Next;
    FVector A = Polygon.Last();
    double DA = Sign * (A.Z - Depth);
    for (const FVector& B : Polygon)
    {
        const double DB = Sign * (B.Z - Depth);
        if ((DA >= 0) != (DB >= 0)) Next.Add(A + (B - A) * (DA / (DA - DB)));
        if (DB >= 0) Next.Add(B);
        A = B;
        DA = DB;
    }
    Polygon = MoveTemp(Next);
}

template <typename FVisit>
void VisitRoots(double A, double B, double C, FVisit Visit)
{
    const double Scale = FMath::Max3(FMath::Abs(A), FMath::Abs(B), FMath::Abs(C));
    if (Scale == 0 || !FMath::IsFinite(Scale)) return;
    A /= Scale;
    B /= Scale;
    C /= Scale;
    if (FMath::Abs(A) <= Roundoff)
    {
        if (FMath::Abs(B) > Roundoff) Visit(-C / B);
        return;
    }
    const double Product = 4 * A * C;
    const double Discriminant = std::fma(B, B, -Product);
    if (Discriminant < -Roundoff * (B * B + FMath::Abs(Product))) return;
    const double Q = -0.5 * (B + std::copysign(FMath::Sqrt(FMath::Max(0.0, Discriminant)), B));
    if (Q == 0) { Visit(-B / (2 * A)); return; }
    Visit(Q / A);
    Visit(C / Q);
}

bool IsOnTriangle(const FVector& P, const FMeshGuidedTriangle& Triangle, const FVector& UnitNormal)
{
    const FVector Vertices[] = {Triangle.A, Triangle.B, Triangle.C};
    for (int32 I = 0; I < 3; ++I)
    {
        const FVector Edge = Vertices[(I + 1) % 3] - Vertices[I];
        const FVector Offset = P - Vertices[I];
        const double Side = FVector::DotProduct(FVector::CrossProduct(Edge, Offset), UnitNormal);
        if (Side < -Roundoff * Edge.Size() * Offset.Size()) return false;
    }
    return true;
}
}

FRGLEllipticalConeIntersection::FRGLEllipticalConeIntersection(double TanH, double TanV, double NearRange, double FarRange)
    : H(TanH), V(TanV), Near(NearRange), Far(FarRange),
      NearDepth(NearRange / FMath::Sqrt(1.0 + FMath::Square(FMath::Max(TanH, TanV)))),
      bCullRangeRoots(RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EPass::GeometryClassification)),
      bSkipDepthClips(RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EConePass::DepthSlab)),
      bSkipInsideEdgeRoots(RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EConePass::InsideEdges))
{
}

bool FRGLEllipticalConeIntersection::RejectsBySidePlanes(const FMeshGuidedTriangle& Triangle) const
{
    // A triangle strictly outside any one of the four enclosing side planes
    // cannot contain a valid target. Keep near-boundary cases in the solver.
    const auto Outside = [](double Lateral, double Depth)
    {
        const double Slack = 8 * Roundoff * FMath::Max3(1.0, FMath::Abs(Lateral), FMath::Abs(Depth));
        return Lateral - Depth > Slack;
    };
    for (int32 Axis : {0, 1})
    {
        const double Tangent = Axis == 0 ? H : V;
        const double A = Triangle.A[Axis] / Tangent;
        const double B = Triangle.B[Axis] / Tangent;
        const double C = Triangle.C[Axis] / Tangent;
        for (double Sign : {-1.0, 1.0})
        {
            if (Outside(Sign * A, Triangle.A.Z) && Outside(Sign * B, Triangle.B.Z) &&
                Outside(Sign * C, Triangle.C.Z)) return true;
        }
    }
    return false;
}

bool FRGLEllipticalConeIntersection::FindTarget(const FMeshGuidedTriangle& Triangle, bool bPreferFar, FVector& Out) const
{
    const FVector Normal = FVector::CrossProduct(Triangle.B - Triangle.A, Triangle.C - Triangle.A).GetSafeNormal(0.0);
    if (Normal.IsZero() || Normal.ContainsNaN()) return false;

    FDepthPolygon Polygon = {Triangle.A, Triangle.B, Triangle.C};
    if (bSkipDepthClips)
    {
        const double MinZ = FMath::Min3(Triangle.A.Z, Triangle.B.Z, Triangle.C.Z);
        const double MaxZ = FMath::Max3(Triangle.A.Z, Triangle.B.Z, Triangle.C.Z);
        if (MaxZ < NearDepth || MinZ > Far) return false;
        if (MinZ < NearDepth)
        {
            ClipDepth(Polygon, NearDepth, 1);
            // Keep the reference far pass on newly interpolated vertices.
            ClipDepth(Polygon, Far, -1);
        }
        else if (MaxZ > Far)
        {
            ClipDepth(Polygon, Far, -1);
        }
    }
    else
    {
        ClipDepth(Polygon, NearDepth, 1);
        ClipDepth(Polygon, Far, -1);
    }
    if (Polygon.IsEmpty()) return false;

    const double NearSq = FMath::Square(Near);
    const double FarSq = FMath::Square(Far);
    double Best = bPreferFar ? -1 : TNumericLimits<double>::Max();
    bool bFound = false, bBracketNear = false, bBracketFar = false;
    FVector Below = FVector::ZeroVector, Above = FVector::ZeroVector;
    double BelowSq = -1, AboveSq = TNumericLimits<double>::Max();
    auto Consider = [&](const FVector& P)
    {
        if (P.ContainsNaN() || P.Z <= 0) return;
        const double DepthSlack = Roundoff * FMath::Max(1.0, P.Z);
        if (P.Z < NearDepth - DepthSlack || P.Z > Far + DepthSlack) return;
        const double Radial = FMath::Square(P.X / H) + FMath::Square(P.Y / V);
        const double Axial = FMath::Square(P.Z);
        if (!FMath::IsFinite(Radial) || Radial > Axial * (1 + Roundoff)) return;

        const double DistanceSq = P.SizeSquared();
        if (DistanceSq < NearSq * (1 - Roundoff))
        {
            if (DistanceSq > BelowSq) { Below = P; BelowSq = DistanceSq; bBracketNear = true; }
            return;
        }
        if (DistanceSq > FarSq * (1 + Roundoff))
        {
            if (DistanceSq < AboveSq) { Above = P; AboveSq = DistanceSq; bBracketFar = true; }
            return;
        }
        if (bPreferFar ? DistanceSq > Best : DistanceSq < Best)
        {
            Best = DistanceSq;
            Out = P;
            bFound = true;
        }
    };

    const auto ScaleToCone = [this](const FVector& P) { return FVector(P.X / H, P.Y / V, P.Z); };
    const auto ConeProduct = [](const FVector& A, const FVector& B) { return A.X * B.X + A.Y * B.Y - A.Z * B.Z; };
    uint32 InsideMask = 0;
    if (bSkipInsideEdgeRoots)
    {
        for (int32 I = 0; I < Polygon.Num(); ++I)
        {
            const FVector P = ScaleToCone(Polygon[I]);
            const double Radial = FMath::Square(P.X) + FMath::Square(P.Y);
            const double Axial = FMath::Square(P.Z);
            if (P.Z > 0 && FMath::IsFinite(Axial) && Radial < Axial * (1 - 8 * Roundoff))
            {
                InsideMask |= 1u << I;
            }
        }
    }
    for (int32 I = 0; I < Polygon.Num(); ++I)
    {
        const int32 Next = (I + 1) % Polygon.Num();
        const FVector A = Polygon[I];
        const FVector B = Polygon[Next];
        const FVector Edge = B - A;
        Consider(A);
        const double EdgeSq = Edge.SizeSquared();
        if (EdgeSq == 0) continue;

        const uint32 EdgeMask = (1u << I) | (1u << Next);
        // Convexity excludes a lateral crossing between strictly interior endpoints.
        if ((InsideMask & EdgeMask) != EdgeMask)
        {
            const FVector SA = ScaleToCone(A), SE = ScaleToCone(Edge);
            VisitRoots(ConeProduct(SE, SE), 2 * ConeProduct(SA, SE), ConeProduct(SA, SA), [&](double T)
            {
                if (T >= 0 && T <= 1) Consider(A + T * Edge);
            });
        }

        // Also offer the nearest radial point on the edge and exact range-boundary intersections.
        const double Projection = FVector::DotProduct(A, Edge);
        const double A2 = A.SizeSquared();
        const double Closest = -Projection / EdgeSq;
        const bool bClosestIsInterior = Closest > 0 && Closest < 1;
        const FVector ClosestPoint = bClosestIsInterior ? A + Closest * Edge : (Closest <= 0 ? A : B);
        if (bClosestIsInterior) Consider(ClosestPoint);
        const double MinEdgeRangeSq = bCullRangeRoots ? ClosestPoint.SizeSquared() : 0;
        const double MaxEdgeRangeSq = bCullRangeRoots ? FMath::Max(A2, B.SizeSquared()) : 0;
        for (const double RangeSq : {NearSq, FarSq})
        {
            if (bCullRangeRoots)
            {
                // Include roundoff near tangency, where the reference solver can clamp its discriminant.
                const double Slack = 8 * Roundoff * FMath::Max3(MaxEdgeRangeSq, EdgeSq, RangeSq);
                if (RangeSq < MinEdgeRangeSq - Slack || RangeSq > MaxEdgeRangeSq + Slack) continue;
            }
            VisitRoots(EdgeSq, 2 * Projection, A2 - RangeSq, [&](double T)
            {
                if (T > 0 && T < 1) Consider(A + T * Edge);
            });
        }
    }

    const double Plane = FVector::DotProduct(Normal, Triangle.A);
    const auto ConsiderFace = [&](const FVector& P)
    {
        if (IsOnTriangle(P, Triangle, Normal)) Consider(P);
    };
    const auto AlongPlane = [&](const FVector& Direction)
    {
        const double Denominator = FVector::DotProduct(Normal, Direction);
        if (Denominator != 0) ConsiderFace(Direction * (Plane / Denominator));
    };

    // Interior plane witnesses include the on-axis point and the axial extrema of the cone/plane curve.
    AlongPlane(FVector(0, 0, 1));
    ConsiderFace(Plane * Normal);
    const FVector2D Lateral(H * Normal.X, V * Normal.Y);
    const double Slope = Lateral.Size();
    if (Slope > Roundoff)
    {
        const FVector Boundary(H * Lateral.X / Slope, V * Lateral.Y / Slope, 0);
        AlongPlane(FVector(0, 0, 1) + Boundary);
        AlongPlane(FVector(0, 0, 1) - Boundary);
    }
    else
    {
        AlongPlane(FVector(H, 0, 1));
        AlongPlane(FVector(-H, 0, 1));
        AlongPlane(FVector(0, V, 1));
        AlongPlane(FVector(0, -V, 1));
    }

    const bool bCrossesPreferredLimit = bPreferFar ? bBracketFar && (bFound || bBracketNear)
                                                   : bBracketNear && (bFound || bBracketFar);
    if (bCrossesPreferredLimit)
    {
        // The triangle and forward cone are convex. The bracket segment stays in both.
        const FVector Lower = bPreferFar && bFound ? Out : Below;
        const FVector Upper = !bPreferFar && bFound ? Out : Above;
        const double RangeSq = bPreferFar ? FarSq : NearSq;
        double Lo = 0, Hi = 1;
        for (int32 I = 0; I < 48; ++I)
        {
            const double Mid = (Lo + Hi) * 0.5;
            if (FMath::Lerp(Lower, Upper, Mid).SizeSquared() < RangeSq) Lo = Mid;
            else Hi = Mid;
        }
        Consider(FMath::Lerp(Lower, Upper, bPreferFar ? Lo : Hi));
    }
    return bFound;
}
