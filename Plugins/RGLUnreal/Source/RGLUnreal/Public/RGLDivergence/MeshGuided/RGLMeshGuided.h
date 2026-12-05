#pragma once

#include "CoreMinimal.h"

// Immutable value snapshots only. Coordinates are UE world/local centimetres.
struct RGLUNREAL_API FMeshGuidedTriangle
{
    FVector A, B, C;
    int32 Section = INDEX_NONE;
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
    FVector OriginWorldCm = FVector::ZeroVector;
    FVector DirectionWorld = FVector::ForwardVector;
    FVector HorizontalWorld = FVector::RightVector;
};

struct RGLUNREAL_API FMeshGuidedTarget
{
    FVector PointWorldCm = FVector::ZeroVector;
    FVector DirectionWorld = FVector::ZeroVector;
    int32 TriangleIndex = INDEX_NONE;
    int32 SampleIndex = 0;
};

enum class EMeshGuidedResult : uint8 { Ok, InvalidInput, StaleSnapshot };

// Optional per-call output. Caller owns it; no shared aggregation. Times are CPU wall ms.
// BuildMs is inclusive. Proposal phase times are exclusive sampled regions, not total latency.
struct RGLUNREAL_API FMeshGuidedProfile
{
    double BuildMs = 0, ValidateMs = 0, BoundsMs = 0, TraverseMs = 0, SortMs = 0, ClipMs = 0, CentroidEmitMs = 0;
    int32 BuildInputTriangles = 0, BuildNodes = 0;
    int32 VisitedNodes = 0, VisitedTriangles = 0, ClippedTriangles = 0, NonemptyClips = 0, Proposals = 0;
    double VisibilityMs = 0;
    int32 VisibilityChecks = 0, BlockedDirections = 0, UncertainDirections = 0;
};

class RGLUNREAL_API FRGLMeshGuided
{
public:
    // Build once from the same LOD topology submitted to the RGL entity.
    static bool Build(const TArray<FMeshGuidedTriangle>& Triangles, uint64 MeshGeneration, FMeshGuidedMesh& Out, FMeshGuidedProfile* Profile = nullptr);
};
