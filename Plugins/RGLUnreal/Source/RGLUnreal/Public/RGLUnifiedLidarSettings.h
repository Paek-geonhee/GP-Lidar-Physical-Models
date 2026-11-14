#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "RGLLidarReturnMode.h"
#include "RGLUnifiedLidarSettings.generated.h"

UENUM(BlueprintType)
enum class ERGLUnifiedSubsystemExecutionMode : uint8
{
    Synchronous UMETA(DisplayName="Synchronous"),
    Asynchronous UMETA(DisplayName="Asynchronous")
};

UENUM(BlueprintType)
enum class ERGLUnifiedPublicationMode : uint8
{
    SingleTopic UMETA(DisplayName="Single Unified Topic"),
    PerSensorTopics UMETA(DisplayName="Per-Sensor Topics")
};

/** Project-wide defaults loaded by each Unified LiDAR WorldSubsystem. */
UCLASS(Config=RGLUnified, DefaultConfig, meta=(DisplayName="RGL Unified LiDAR"))
class RGLUNREAL_API URGLUnifiedLidarSettings : public UDeveloperSettings
{
    GENERATED_BODY()

public:
    UPROPERTY(Config, EditAnywhere, Category="Divergence") bool bUseDivergencePreprocessor=false;
    /** 0 native-reference, 1 mesh-guided, 2 spacing one-pass, 3 result-guided. */
    UPROPERTY(Config, EditAnywhere, Category="Divergence", meta=(ClampMin="0",ClampMax="3")) int32 DivergenceMethod=0;
    UPROPERTY(Config, EditAnywhere, Category="Divergence") bool bDivergenceNativeCenterAxisOutput=false;
    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Execution")
    ERGLUnifiedSubsystemExecutionMode ExecutionMode = ERGLUnifiedSubsystemExecutionMode::Asynchronous;

    /** Split the Unified result by ray index and publish one cloud per registered sensor. */
    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Publication")
    bool bPublishPerSensorTopics = false;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Publication",
        meta=(EditCondition="!bPublishPerSensorTopics"))
    FString UnifiedTopicName = TEXT("/rgl/unified/points");

    /** Zero uses the highest ScanRateHz among registered sensors. */
    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Scheduling", meta=(ClampMin="0.0"))
    float ScanRateOverrideHz = 0.0f;

    /** Applies one common Sim-to-Real model to the combined Unified ray set. */
    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real")
    bool bEnableNoise = true;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Noise")
    float AngularNoiseMeanDegrees = 0.0f;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Noise", meta=(ClampMin="0.0"))
    float HorizontalAngularNoiseStdDevDegrees = 0.10f;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Noise", meta=(ClampMin="0.0"))
    float VerticalAngularNoiseStdDevDegrees = 0.10f;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Noise")
    float DistanceNoiseMeanMeters = 0.0f;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Noise", meta=(ClampMin="0.0"))
    float DistanceNoiseStdDevBaseMeters = 0.03f;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Noise", meta=(ClampMin="0.0"))
    float DistanceNoiseStdDevRisePerMeter = 0.002f;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Optics", meta=(ClampMin="0.0"))
    float HorizontalBeamDivergenceDegrees = 0.5f;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Optics", meta=(ClampMin="0.0"))
    float VerticalBeamDivergenceDegrees = 0.5f;

    /** Selects which reflection candidate(s) the Unified graph emits for every ray. */
    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Optics")
    ERGLLidarReturnMode ReturnMode = ERGLLidarReturnMode::FirstLast;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Intensity", meta=(ClampMin="0.0"))
    float DefaultIntensity = 100.0f;

    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sim To Real|Intensity", meta=(ClampMin="0.0"))
    float ReflectivityAlpha = 0.1f;
};
