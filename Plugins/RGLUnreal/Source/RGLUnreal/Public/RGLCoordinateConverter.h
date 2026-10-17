#pragma once

#include "CoreMinimal.h"
#include "RGLAPI.h"

/** Centralized Unreal (cm, left-handed) to RGL (m, right-handed) conversion. */
struct RGLUNREAL_API FRGLCoordinateConverter
{
    static rgl_vec3f Position(const FVector3f& UnrealPositionCm);
    static rgl_mat3x4f Transform(const FTransform& UnrealTransform);
};
