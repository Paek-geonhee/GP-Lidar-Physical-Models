#pragma once

#include "CoreMinimal.h"
#include "RGLAPI.h"
#include "RGLLidarReturnMode.generated.h"

/** RGL return selection applied independently to each emitted LiDAR ray. */
UENUM(BlueprintType)
enum class ERGLLidarReturnMode : uint8
{
    First = 0 UMETA(DisplayName="First"),
    Last = 2 UMETA(DisplayName="Last")
};
