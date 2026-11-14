#pragma once

#include "RGLPhysicalFeatureTypes.h"

// Experimental, local to this variant; no Scene queries or output returns are fabricated.
struct FRGLSpacingSettings
{
    bool bEnabled = true;
    double HorizontalFullDegrees = 0;
    double VerticalFullDegrees = 0;
    double ReferenceRangeMeters = 0;
    double MaxCellDiameterMeters = 0;
    double RangeDiscontinuityMeters = 0;
    int32 MaxSupplementalSamples = 0;
    int32 MaxRefinementRounds = 0;
};

struct FRGLSpacingCell
{
    double MinX = -1, MaxX = 1, MinY = -1, MaxY = 1;
    int32 SampleIndex = 0;
    int32 Round = 0;
};

struct FRGLSpacingSample
{
    FRGLPhysicalRay Ray;
    // Target coordinates on the plane perpendicular to the input ray, in metres.
    double PlaneX = 0, PlaneY = 0;
};

struct FRGLSpacingBatch
{
    FRGLPhysicalRay BaseSnapshot;
    FRGLSpacingSettings SettingsSnapshot;
    TArray<FRGLSpacingSample> Samples;
    TArray<FRGLSpacingCell> Frontier;
    bool bCapReached = false;
    bool bSpacingUnresolved = false;
};

// One observation per frontier cell from a completed real query.
struct FRGLSpacingObservation
{
    int32 SampleIndex = 0;
    bool bHit = false;
    int32 EntityId = INDEX_NONE;
    double DistanceMeters = 0;
};

class RGLUNREAL_API FRGLSpacingAdaptive
{
public:
    // Full refinement without result input, yielding a single future query batch.
    static bool BuildOnePass(const FRGLPhysicalRay& Base, const FRGLSpacingSettings& Settings,
        FRGLSpacingBatch& Out);
    // Initial center and coarse cells. The caller must query them before refinement.
    static bool BuildInitial(const FRGLPhysicalRay& Base, const FRGLSpacingSettings& Settings,
        FRGLSpacingBatch& Out);
    // At most one refinement round per call. Out is unchanged on invalid/missing input.
    static bool RefineFromResults(const FRGLPhysicalRay& Base, const FRGLSpacingSettings& Settings,
        const FRGLSpacingBatch& Previous, const TArray<FRGLSpacingObservation>& Observations,
        FRGLSpacingBatch& Out);
};
