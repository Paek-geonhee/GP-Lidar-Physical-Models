#pragma once

#include "CoreMinimal.h"

// Immutable value snapshots only. Coordinates are UE world/local centimetres.
struct RGLUNREAL_API FMeshGuidedTriangle
{
    FVector A, B, C;
};

struct RGLUNREAL_API FMeshGuidedNode
{
    FBox Bounds = FBox(ForceInit);
    int32 Left = INDEX_NONE, Right = INDEX_NONE, First = 0, Count = 0;
};

struct RGLUNREAL_API FMeshGuidedMesh
{
    uint64 MeshGeneration = 0;
    TArray<FMeshGuidedTriangle> Triangles;
    TArray<int32> Order;
    TArray<FMeshGuidedNode> Nodes;
};

struct RGLUNREAL_API FMeshGuidedProbe
{
    bool bHit = false;
    int32 EntityId = INDEX_NONE;
    uint64 SceneGeneration = 0, MeshGeneration = 0;
    FVector OriginWorldCm = FVector::ZeroVector;
    FVector DirectionWorld = FVector::ForwardVector;
    FVector HorizontalWorld = FVector::RightVector;
    FVector HitWorldCm = FVector::ZeroVector;
    FVector NormalWorld = FVector::ZeroVector;
    FTransform LocalToWorld = FTransform::Identity;
};

struct RGLUNREAL_API FMeshGuidedTarget
{
    FVector PointWorldCm = FVector::ZeroVector;
    FVector DirectionWorld = FVector::ZeroVector;
    int32 TriangleIndex = INDEX_NONE;
    int32 SampleIndex = 0;
};

enum class EMeshGuidedResult : uint8 { Ok, CenterMiss, InvalidInput, StaleSnapshot };
enum class EMeshGuidedPath : uint8 { Legacy, FrustumMask, EllipticalCone };

// Optional per-call output. Caller owns it; no shared aggregation. Times are CPU wall ms.
// BuildMs is inclusive. Proposal phase times are exclusive sampled regions, not total latency.
struct RGLUNREAL_API FMeshGuidedProfile
{
    double BuildMs = 0, ValidateMs = 0, BoundsMs = 0, TraverseMs = 0, SortMs = 0, ClipMs = 0, CentroidEmitMs = 0;
    int32 BuildInputTriangles = 0, BuildNodes = 0;
    int32 VisitedNodes = 0, VisitedTriangles = 0, ClippedTriangles = 0, NonemptyClips = 0, Proposals = 0;
};

class RGLUNREAL_API FRGLMeshGuided
{
public:
    // Build once from the same LOD topology submitted to the RGL entity.
    static bool Build(const TArray<FMeshGuidedTriangle>& Triangles, uint64 MeshGeneration, FMeshGuidedMesh& Out, FMeshGuidedProfile* Profile = nullptr);
    // Proposals are not hits. Caller must raytrace every target and preserve its own sidecar.
    // H/V are full angles in degrees and range is in centimetres.
    // HorizontalWorld is the captured ray-frame horizontal basis; mesh and probe must stay immutable.
    static EMeshGuidedResult Propose(const FMeshGuidedMesh& Mesh, const FMeshGuidedProbe& Probe,
        uint64 CurrentSceneGeneration, double HorizontalDegrees, double VerticalDegrees,
        double MinRangeCm, double MaxRangeCm, int32 MaxTargets, TArray<FMeshGuidedTarget>& Out,
        FMeshGuidedProfile* Profile = nullptr, EMeshGuidedPath Path = EMeshGuidedPath::Legacy, bool bPreferFar = false);
};
