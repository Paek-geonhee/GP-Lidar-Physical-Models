#pragma once

#include "RGLDivergence/MeshGuided/RGLMeshGuided.h"

class FRGLEllipticalConeIntersection;

// Per original beam. All vertices and clip planes use the sensor as origin, +Z forward, cm.
class FRGLBeamVisibilityReference
{
  public:
    void Reset()
    {
        Faces.Reset();
    }
    void Add(const FMeshGuidedTriangle &Triangle, bool bMirrored, int32 Entity, int32 TriangleIndex);
    // Direction is the unnormalised OptiX world direction expressed in the beam frame.
    bool FirstAlongDirection(const FVector &Direction, double FarCm, FVector &Point, int32 &Entity,
                             int32 &TriangleIndex, bool &bFront) const;
    bool ClearsForegroundEdges(const FVector &Point, double MarginCm) const;
    bool Select(const FRGLEllipticalConeIntersection &Cone, bool bPreferFar, FVector &Aim, int32 &Entity,
                int32 &TriangleIndex);

  private:
    struct FFace
    {
        FMeshGuidedTriangle Triangle;
        FPlane Shadow[4];
        int32 Entity, Index;
        bool bFront;
    };
    bool IsFirstSurface(const FFace &Face, const FVector &Point) const;
    TArray<FFace> Faces;
    // Reused while subtracting shadows from candidate faces in this beam.
    using FPolygon = TArray<FVector, TInlineAllocator<8>>;
    TArray<FPolygon> ClipPieces, ClipScratch;
};
