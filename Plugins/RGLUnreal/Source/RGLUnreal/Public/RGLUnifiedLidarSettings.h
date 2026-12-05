#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "RGLLidarReturnMode.h"
#include "RGLUnifiedLidarSettings.generated.h"

/** Project-wide defaults loaded by each Unified LiDAR WorldSubsystem. */
UCLASS(Config=RGLUnified, DefaultConfig, meta=(DisplayName="RGL Unified LiDAR"))
class RGLUNREAL_API URGLUnifiedLidarSettings : public UDeveloperSettings
{
    GENERATED_BODY()

public:
    /** Zero uses the highest ScanRateHz among registered sensors. */
    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Scheduling", meta=(ClampMin="0.0"))
    float ScanRateOverrideHz = 0.0f;

    /** Master enable for sensor-specific noise. */
    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real")
    bool bEnableNoise = true;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Intensity", meta=(ClampMin="0.0"))
    float DefaultIntensity = 100.0f;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Intensity", meta=(ClampMin="0.0"))
    float ReflectivityAlpha = 0.1f;
};
