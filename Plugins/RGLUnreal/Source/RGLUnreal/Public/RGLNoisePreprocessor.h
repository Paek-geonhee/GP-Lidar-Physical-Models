#pragma once

#include "RGLPhysicalFeatureTypes.h"

/** Value-only, capture-scoped prefix. Copy with the immutable sensor snapshot. */
struct RGLUNREAL_API FRGLNoiseCaptureCache
{
    bool Matches(uint64 Seed, const FGuid& Id, uint64 Sequence) const
    { return ExperimentSeed == Seed && StableSensorId == Id && CaptureSequence == Sequence; }
    uint64 GetPrefix() const { return Prefix; }
private:
    friend class FRGLNoisePreprocessor;
    uint64 Prefix = 0, ExperimentSeed = 0, CaptureSequence = 0;
    FGuid StableSensorId;
};

/** Value-only identity for the original ray, before divergence. Never seed with SensorId. */
struct RGLUNREAL_API FRGLAngularRayNoiseKey
{
    uint64 ExperimentSeed = 0;
    FGuid StableSensorId;
    uint64 CaptureSequence = 0;
    int32 LocalRayIndex = INDEX_NONE;
    int32 DivergenceSampleIndex = 0;
};

/** Stable identity for a compacted hit/return processed after raytrace. */
struct RGLUNREAL_API FRGLHitNoiseKey
{
    uint64 ExperimentSeed = 0;
    FGuid StableSensorId;
    uint64 CaptureSequence = 0;
    int32 LocalRayIndex = INDEX_NONE;
    int32 DivergenceSampleIndex = 0;
    int32 ReturnOccurrence = 0;
};

struct RGLUNREAL_API FRGLAngularRayNoiseSample
{
    double HorizontalRadians = 0;
    double VerticalRadians = 0;
};

struct RGLUNREAL_API FRGLAngularHitpointNoiseSample
{
    double HorizontalRadians = 0;
    double VerticalRadians = 0;
};

struct RGLUNREAL_API FRGLDistanceNoiseSample
{
    double StandardNormal = 0;
    double SigmaMeters = 0;
    double ErrorMeters = 0;
};

/**
 * Deterministic CPU reference implementation for the Noise module.
 * CPU reference calculations for the Noise submodels. These methods own no UObject,
 * RGL graph or worker state; callers provide immutable identity and hit snapshots.
 */
class RGLUNREAL_API FRGLNoisePreprocessor
{
public:
    static FRGLNoiseCaptureCache MakeCaptureCache(uint64 ExperimentSeed, const FGuid& StableSensorId,
        uint64 CaptureSequence);
    /**
     * Prototype: rotate the entire rigid sensor-local UE pose (translation in cm),
     * before world pose / divergence / raytrace. False rejects input without mutation.
     * Disabled/all-zero paths are exact bypasses. OutSample reports injected angles,
     * not changes in spherical azimuth/elevation. No UObject or native graph access.
     */
    static bool ApplyAngularRay(FTransform& RayPoseSensorLocal,
        const FRGLNoisePreprocessSettings& Settings, const FRGLAngularRayNoiseKey& Key,
        FRGLAngularRayNoiseSample* OutSample = nullptr, const FRGLNoiseCaptureCache* Cache = nullptr);

    /** Explicit-angle reference for axis/order tests and deterministic injection. */
    static FTransform RotateAngularRayPose(const FTransform& Pose, const FRGLAngularRayNoiseSample& Sample);
    /** Rotate a compacted sensor-local hit around its sensor origin, after raytrace. */
    static bool ApplyAngularHitpoint(FRGLPhysicalHit& Hit,
        const FRGLNoisePreprocessSettings& Settings, const FRGLHitNoiseKey& Key,
        FRGLAngularHitpointNoiseSample* OutSample = nullptr, const FRGLNoiseCaptureCache* Cache = nullptr);

    /** Apply range-dependent signed distance noise after hitpoint angular noise. */
    static bool ApplyDistance(FRGLPhysicalHit& Hit,
        const FRGLNoisePreprocessSettings& Settings, const FRGLHitNoiseKey& Key,
        FRGLDistanceNoiseSample* OutSample = nullptr, const FRGLNoiseCaptureCache* Cache = nullptr);

};
