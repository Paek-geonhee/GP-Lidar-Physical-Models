#pragma once

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace RGLDivergenceOptimization
{
enum class EPass : int32
{
    SpacingStorage = 1,
    GeometryClassification = 2,
    ParallelMesh = 4,
    BatchPublisherWait = 8,
    IntensityPublisherCompletion = 16,
    TypedOriginalKeys = 32,
    FirstSelection = 64,
    QueryStorage = 128,
};

inline bool IsEnabled(EPass Pass)
{
    static const int32 Value = []
    {
        int32 Mask = 0;
        FParse::Value(FCommandLine::Get(), TEXT("RGLDvgOptimization="), Mask);
        return Mask;
    }();
    return (Value & static_cast<int32>(Pass)) != 0;
}

enum class EConePass : int32
{
    LeafPlanes = 1,
    DepthSlab = 2,
    InsideEdges = 4,
    All = 7,
};

inline int32 GetConeMask()
{
    static const int32 Value = []
    {
        int32 Mask = 0;
        FParse::Value(FCommandLine::Get(), TEXT("RGLDvgConeOptimization="), Mask);
        return Mask >= 0 && Mask <= static_cast<int32>(EConePass::All) ? Mask : 0;
    }();
    return Value;
}

inline bool IsEnabled(EConePass Pass)
{
    return (GetConeMask() & static_cast<int32>(Pass)) != 0;
}
}
