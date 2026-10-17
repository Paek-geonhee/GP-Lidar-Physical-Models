#pragma once

#include "RGLPhysicalFeatureTypes.h"

/**
 * Deterministic CPU reference implementation for the Noise module.
 * This is intentionally not wired into an RGL graph yet; callers own the snapshot
 * and must invoke it before/after raytrace at the documented stages.
 */
class RGLUNREAL_API FRGLNoisePreprocessor
{
public:
    static void ApplyAngularRay(FRGLPhysicalRay& Ray, const FRGLNoisePreprocessSettings& Settings);
    static void ApplyAngularHitpoint(FRGLPhysicalHit& Hit, const FRGLNoisePreprocessSettings& Settings);
    static void ApplyDistance(FRGLPhysicalHit& Hit, const FRGLNoisePreprocessSettings& Settings);

private:
    static uint32 MakeStableSeed(int32 SensorId, int32 LocalRayIndex, uint64 CaptureSequence,
        int32 DivergenceSampleIndex, uint32 ModelTag);
    static float Gaussian(FRandomStream& Random);
};
