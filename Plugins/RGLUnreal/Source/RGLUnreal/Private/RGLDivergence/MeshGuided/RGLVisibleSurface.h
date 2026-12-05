#pragma once

#include "RGLDivergenceRuntime.h"

// Built once per capture, then read by all candidate workers.
struct FRGLBeamWorldIndex;

class FRGLVisibleSurface
{
  public:
    explicit FRGLVisibleSurface(const FRGLDivergenceSceneSnapshot &Scene);
    EMeshGuidedResult Propose(const FMeshGuidedProbe &Probe, const FRGLDivergenceSettings &Settings, double NearCm,
                              double FarCm, FMeshGuidedTarget &Target, int32 &TargetEntity, int32 &TargetSurface,
                              FMeshGuidedProfile *Profile) const;

  private:
    struct FEntry
    {
        const FRGLDivergenceEntitySnapshot *Entity;
        FBox Bounds;
        int32 Id;
        bool bHasTopology;
    };
    struct FBlocker
    {
        int32 Entity = INDEX_NONE, Triangle = INDEX_NONE;
        double RayParameter = 0.; // Origin + Direction * RayParameter is the first hit.
        bool bHit = false;
        bool bUncertain = false;
    };

    int32 BuildNode(int32 First, int32 Count);
    FBlocker FindBlocker(const FVector &Origin, const FVector &Direction, double Near, double Far) const;

    const FRGLDivergenceSceneSnapshot &Scene;
    TSharedPtr<const FRGLBeamWorldIndex, ESPMode::ThreadSafe> WorldIndex;
    TArray<FEntry> Entries;
    TArray<FMeshGuidedNode> Nodes;
    bool bUnboundedEntity = false;
};
