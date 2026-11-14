#pragma once

#include "CoreMinimal.h"

struct FMeshGuidedTriangle;

class FRGLEllipticalConeIntersection
{
public:
    FRGLEllipticalConeIntersection(double TanH, double TanV, double NearRange, double FarRange);

    double GetNearDepth() const { return NearDepth; }

    // Triangle and target are in the beam frame, with +Z forward and centimetres on all axes.
    bool RejectsBySidePlanes(const FMeshGuidedTriangle& Triangle) const;
    bool FindTarget(const FMeshGuidedTriangle& Triangle, bool bPreferFar, FVector& Out) const;

private:
    double H, V, Near, Far, NearDepth;
    bool bCullRangeRoots, bSkipDepthClips, bSkipInsideEdgeRoots;
};
