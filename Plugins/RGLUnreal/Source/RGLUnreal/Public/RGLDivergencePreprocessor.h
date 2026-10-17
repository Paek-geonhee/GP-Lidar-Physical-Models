#pragma once

#include "RGLPhysicalFeatureTypes.h"

/**
 * Deterministic CPU reference implementation for the Divergence module.
 * It emits the original ray plus supplemental candidates and preserves their metadata.
 */
class RGLUNREAL_API FRGLDivergencePreprocessor
{
public:
    static void BuildSamples(const FRGLPhysicalRay& BaseRay,
        const FRGLDivergencePreprocessSettings& Settings,
        TArray<FRGLPhysicalRay>& OutSamples);
};
