#include "RGLMeshFrustumMask.h"
#include <limits>

FRGLMeshFrustumMask::FRGLMeshFrustumMask(const FVector& Forward, const FVector& Right, const FVector& Up,
    double TanH, double TanV, double NearDepth, double FarDepth, bool bEncloseEllipse,
    const FVector& Origin, const FTransform& LocalToWorld)
{
    // Coefficients are stored as n·p + w >= 0 in both spaces.
    World[0] = FPlane(Forward, -NearDepth);
    World[1] = FPlane(-Forward, FarDepth);
    const double Inradius = bEncloseEllipse ? 1.0 : FMath::Cos(PI / Sides);
    for (int32 I = 0; I < Sides; ++I)
    {
        const double Angle = 2 * PI * I / Sides;
        const FVector N = Inradius * Forward - FMath::Cos(Angle) / TanH * Right - FMath::Sin(Angle) / TanV * Up;
        World[I + 2] = FPlane(N, 0);
    }

    const FVector Offset = LocalToWorld.GetTranslation() - Origin;
    for (int32 I = 0; I < PlaneCount; ++I)
    {
        const FVector N(World[I].X, World[I].Y, World[I].Z);
        const FVector LocalN = LocalToWorld.GetRotation().UnrotateVector(N) * LocalToWorld.GetScale3D();
        Local[I] = FPlane(LocalN, FVector::DotProduct(N, Offset) + World[I].W);
    }
}

bool FRGLMeshFrustumMask::Intersects(const FBox& Bounds, uint32& Mask) const
{
    if (Mask == 0) return true;
    const FVector Center = Bounds.GetCenter();
    const FVector Extent = Bounds.GetExtent();
    for (int32 I = 0; I < PlaneCount; ++I)
    {
        const uint32 Bit = 1u << I;
        if (!(Mask & Bit)) continue;

        const FPlane& P = Local[I];
        const FVector N(P.X, P.Y, P.Z);
        const FVector AbsN = N.GetAbs();
        const double Mid = FVector::DotProduct(N, Center) + P.W;
        const double Radius = FVector::DotProduct(AbsN, Extent);
        const double Scale = FMath::Abs(P.W) + FVector::DotProduct(AbsN, Center.GetAbs()) + Radius;
        const double Slack = 128 * std::numeric_limits<double>::epsilon() * FMath::Max(1.0, Scale);
        if (Mid + Radius < -Slack) return false;
        if (Mid - Radius > Slack) Mask &= ~Bit;
    }
    return true;
}
