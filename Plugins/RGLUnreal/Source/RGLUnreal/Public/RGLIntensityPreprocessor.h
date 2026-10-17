#pragma once

#include "RGLPhysicalFeatureTypes.h"

/** Deterministic CPU reference implementation for the Intensity module. */
class RGLUNREAL_API FRGLIntensityPreprocessor
{
public:
    static void Apply(FRGLPhysicalHit& Hit,
        const FRGLIntensityInput& Input,
        const FRGLIntensityPreprocessSettings& Settings);
};
