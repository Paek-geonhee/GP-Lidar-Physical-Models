#pragma once

#include "CoreMinimal.h"
#include "RGLAPI.h"
#include "RGLLidarReturnMode.generated.h"

/** RGL return selection applied independently to each emitted LiDAR ray. */
UENUM(BlueprintType)
enum class ERGLLidarReturnMode : uint8
{
    First UMETA(DisplayName="First"),
    Second UMETA(DisplayName="Second"),
    Last UMETA(DisplayName="Last"),
    Strongest UMETA(DisplayName="Strongest"),
    LastStrongest UMETA(DisplayName="Dual: Last + Strongest"),
    FirstLast UMETA(DisplayName="Dual: First + Last"),
    FirstStrongest UMETA(DisplayName="Dual: First + Strongest"),
    StrongestSecondStrongest UMETA(DisplayName="Dual: Strongest + Second Strongest"),
    FirstSecond UMETA(DisplayName="Dual: First + Second")
};

namespace RGLLidarReturnMode
{
inline rgl_return_mode_t ToNative(const ERGLLidarReturnMode Mode)
{
    switch (Mode)
    {
    case ERGLLidarReturnMode::Second: return RGL_RETURN_SECOND;
    case ERGLLidarReturnMode::Last: return RGL_RETURN_LAST;
    case ERGLLidarReturnMode::Strongest: return RGL_RETURN_STRONGEST;
    case ERGLLidarReturnMode::LastStrongest: return RGL_RETURN_LAST_STRONGEST;
    case ERGLLidarReturnMode::FirstLast: return RGL_RETURN_FIRST_LAST;
    case ERGLLidarReturnMode::FirstStrongest: return RGL_RETURN_FIRST_STRONGEST;
    case ERGLLidarReturnMode::StrongestSecondStrongest: return RGL_RETURN_STRONGEST_SECOND_STRONGEST;
    case ERGLLidarReturnMode::FirstSecond: return RGL_RETURN_FIRST_SECOND;
    case ERGLLidarReturnMode::First:
    default: return RGL_RETURN_FIRST;
    }
}

inline bool IsDual(const ERGLLidarReturnMode Mode)
{
    return Mode == ERGLLidarReturnMode::LastStrongest ||
        Mode == ERGLLidarReturnMode::FirstLast ||
        Mode == ERGLLidarReturnMode::FirstStrongest ||
        Mode == ERGLLidarReturnMode::StrongestSecondStrongest ||
        Mode == ERGLLidarReturnMode::FirstSecond;
}
}
