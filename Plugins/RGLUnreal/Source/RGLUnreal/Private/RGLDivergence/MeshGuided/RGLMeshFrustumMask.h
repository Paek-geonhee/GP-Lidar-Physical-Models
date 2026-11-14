#pragma once

#include "CoreMinimal.h"
#include "Containers/StaticArray.h"

class FRGLMeshFrustumMask
{
public:
    static constexpr int32 Sides = 16;
    static constexpr int32 PlaneCount = Sides + 2;
    static constexpr uint32 FullMask = (1u << PlaneCount) - 1u;

    FRGLMeshFrustumMask(const FVector& Forward, const FVector& Right, const FVector& Up,
        double TanH, double TanV, double NearDepth, double FarDepth, bool bEncloseEllipse,
        const FVector& Origin, const FTransform& LocalToWorld);

    const FPlane& RelativeWorldPlane(int32 Index) const { return World[Index]; }
    bool Intersects(const FBox& Bounds, uint32& Mask) const;

private:
    TStaticArray<FPlane, PlaneCount> World;
    TStaticArray<FPlane, PlaneCount> Local;
};
