#pragma once

#include "RGLDivergenceRuntime.h"
#include "HAL/CriticalSection.h"

// Owned by a World; workers only retain immutable geometry for their snapshot.
struct FRGLBeamWorldIndex
{
    struct FSource
    {
        int32 Entity, Triangle;
        bool bMirrored;
    };
    FMeshGuidedMesh Mesh;
    TArray<FSource> Sources;
};

class FRGLBeamWorldCache
{
  public:
    TSharedPtr<const FRGLBeamWorldIndex, ESPMode::ThreadSafe> Get(const FRGLDivergenceSceneSnapshot &Scene);

  private:
    FCriticalSection Mutex;
    TOptional<uint64> LastGeneration;
    TSharedPtr<FRGLBeamWorldIndex, ESPMode::ThreadSafe> Index;
    struct FEntityRange
    {
        TSharedPtr<const FMeshGuidedMesh, ESPMode::ThreadSafe> Topology;
        int32 FirstTriangle;
        uint64 PoseRevision;
    };
    TMap<int32, FEntityRange> Ranges;
    TArray<int32> TriangleLeaves, Parents;
    void RecordLayout(const FRGLDivergenceSceneSnapshot &Scene);
    bool TryRefit(const FRGLDivergenceSceneSnapshot &Scene);
};
