#pragma once

#include "Async/Future.h"
#include "Components/SceneComponent.h"
#include "RGLAPI.h"
#include "RGLLidarReturnMode.h"
#include "RGLCaptureRuntime.h"
#include "RGLidarSensorComponent.generated.h"

/**
 * GPU LiDAR sensor backed by RGL's default scene.
 * Attach to an otherwise empty Actor; the component transform is the sensor pose.
 */
UCLASS(ClassGroup=(RGL), meta=(BlueprintSpawnableComponent), BlueprintType)
class RGLUNREAL_API URGLidarSensorComponent : public USceneComponent
{
    GENERATED_BODY()

public:
    URGLidarSensorComponent();
    virtual void OnComponentCreated() override;
    virtual void PostLoad() override;
    virtual void PostDuplicate(EDuplicateMode::Type DuplicateMode) override;
    void EnsureStableSensorId();

    UPROPERTY(EditAnywhere, Category="RGL|LiDAR|Identity") FGuid StableSensorId;
    UPROPERTY(EditAnywhere, Category="RGL|LiDAR|Noise") uint64 ExperimentSeed=104729;
    int32 GetManagedSensorId() const {return ManagedSensorId;}
    FRGLNoisePreprocessSettings GetAngularRaySettings() const;
    /** Sensor-local post-hit angular settings; distinct from emitted-ray angular noise. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Hitpoint Noise") bool bEnableAngularHitpointNoise=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Hitpoint Noise") float HitpointAngularMeanDegrees=0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Hitpoint Noise", meta=(ClampMin="0.0")) float HorizontalHitpointStdDevDegrees=0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Hitpoint Noise", meta=(ClampMin="0.0")) float VerticalHitpointStdDevDegrees=0;
    void BuildRuntimePattern(TArray<FTransform>& Pattern) const;
    const TArray<FTransform>& GetCapturePattern() const {return RuntimePattern;}
    UPROPERTY(EditAnywhere, Category="RGL|LiDAR|ROS2") bool bPublishWorldCoordinates=false;

    /** Horizontal field of view centered on the sensor forward axis. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Scan Pattern", meta=(ClampMin="0.1", ClampMax="360.0"))
    float HorizontalFieldOfViewDegrees = 360.0f;

    /** Horizontal angular step. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Scan Pattern", meta=(ClampMin="0.1", ClampMax="360.0"))
    float HorizontalResolutionDegrees = 1.0f;

    /** Vertical field of view centered on the sensor forward axis. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Scan Pattern", meta=(ClampMin="0.1", ClampMax="180.0"))
    float VerticalFieldOfViewDegrees = 180.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Scan Pattern", meta=(ClampMin="0.1", ClampMax="360.0"))
    float VerticalResolutionDegrees = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR", meta=(ClampMin="0.0"))
    float MinimumRangeMeters = 0.1f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR", meta=(ClampMin="0.01"))
    float MaximumRangeMeters = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR", meta=(ClampMin="0.1"))
    float ScanRateHz = 10.0f;

    /** Apply Gaussian angular and distance noise to approximate a physical sensor. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real")
    bool bEnableNoise = true;

    /** Mean angular error applied to every ray, in degrees. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Noise")
    float AngularNoiseMeanDegrees = 0.0f;

    /** Horizontal (azimuth) angular standard deviation, in degrees. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Noise", meta=(ClampMin="0.0"))
    float HorizontalAngularNoiseStdDevDegrees = 0.10f;

    /** Vertical (elevation) angular standard deviation, in degrees. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Noise", meta=(ClampMin="0.0"))
    float VerticalAngularNoiseStdDevDegrees = 0.10f;

    /** Constant distance bias, in meters. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Noise")
    float DistanceNoiseMeanMeters = 0.0f;

    /** Distance noise standard deviation at the sensor origin, in meters. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Noise", meta=(ClampMin="0.0"))
    float DistanceNoiseStdDevBaseMeters = 0.03f;

    /** Additional distance standard deviation per meter of measured range. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Noise", meta=(ClampMin="0.0"))
    float DistanceNoiseStdDevRisePerMeter = 0.002f;

    /** Horizontal laser beam divergence, in degrees. Zero disables divergence. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Optics", meta=(ClampMin="0.0"))
    float HorizontalBeamDivergenceDegrees = 0.5f;

    /** Vertical laser beam divergence, in degrees. Zero disables divergence. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Optics", meta=(ClampMin="0.0"))
    float VerticalBeamDivergenceDegrees = 0.5f;

    /** Selects the nearest or farthest visible surface in each beam. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Optics")
    ERGLLidarReturnMode ReturnMode = ERGLLidarReturnMode::First;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Divergence") bool bEnableDivergence=true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Divergence", meta=(ClampMin="0")) int32 DivergenceMaxSupplementalSamples=1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|ROS2")
    FString TopicName = TEXT("/rgl/lidar/points");

    /** Prefix TopicName with the owning actor's unique runtime name. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|ROS2")
    bool bUseOwnerActorNameAsNamespace = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|ROS2")
    FString FrameId = TEXT("lidar");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR")
    bool bAutoStart = true;

    UFUNCTION(BlueprintCallable, Category="RGL|LiDAR")
    bool StartSensor();

    UFUNCTION(BlueprintCallable, Category="RGL|LiDAR")
    void StopSensor();

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR")
    bool IsSensorRunning() const { return bSensorRunning; }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR")
    int32 GetRayCount() const { return RayCount; }

    /** Fully resolved ROS 2 topic used by the currently built sensor graph. */
    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|ROS2")
    FString GetResolvedTopicName() const { return ResolvedTopicName; }

    /** Builds the effective scan angles for the sensor snapshot. */
    void BuildHorizontalAnglesDegrees(TArray<float>& OutAngles) const;
    void BuildVerticalAnglesDegrees(TArray<float>& OutAngles) const;

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    int32 GetLastUnifiedPointCount() const { return LastUnifiedPointCount; }

    void HandleUnifiedScanResult(int32 PointCount) { LastUnifiedPointCount = PointCount; }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
    FString ResolveTopicName() const;
    int32 ManagedSensorId=INDEX_NONE;
    TArray<FTransform> RuntimePattern;
    int32 RayCount=0,LastUnifiedPointCount=0;
    bool bSensorRunning=false;
    FString ResolvedTopicName;
};
