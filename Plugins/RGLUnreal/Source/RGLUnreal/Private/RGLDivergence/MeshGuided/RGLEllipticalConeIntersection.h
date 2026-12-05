#pragma once

#include "CoreMinimal.h"

struct FMeshGuidedTriangle;

class FRGLEllipticalConeIntersection
{
  public:
    FRGLEllipticalConeIntersection(double TanH, double TanV, double NearRange, double FarRange);

    double GetHorizontalTangent() const
    {
        return H;
    }
    double GetVerticalTangent() const
    {
        return V;
    }
    double GetNearDepth() const
    {
        return NearDepth;
    }

    // Triangle and target are in the beam frame, with +Z forward and centimetres on all axes.
    bool RejectsBySidePlanes(const FMeshGuidedTriangle &Triangle) const;
    bool FindTarget(const FMeshGuidedTriangle &Triangle, bool bPreferFar, FVector &Out) const;

    void InsetReferenceRim(const FMeshGuidedTriangle &VisiblePiece, FVector &Aim) const;
    void InsetEdgeAim(const FMeshGuidedTriangle &Triangle, FVector &Aim) const;

  private:
    double H, V, Near, Far, NearDepth;
};
