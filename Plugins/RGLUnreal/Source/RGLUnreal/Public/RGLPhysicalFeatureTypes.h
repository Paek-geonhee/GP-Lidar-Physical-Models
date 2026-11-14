#pragma once

#include "CoreMinimal.h"

/**
 * CPU-side ray snapshot consumed by the physical-feature reference preprocessors.
 * Directions and positions are expressed in the sensor-local UE basis (X forward,
 * Y right, Z up). The production graph adapter must convert to RGL after preprocessing.
 */
struct RGLUNREAL_API FRGLPhysicalRay
{
    FVector OriginSensorLocal = FVector::ZeroVector;
    FVector DirectionSensorLocal = FVector::ForwardVector;
    float MinimumRangeMeters = 0.0f;
    float MaximumRangeMeters = 0.0f;
    int32 SensorId = INDEX_NONE;
    int32 LocalRayIndex = INDEX_NONE;
    uint64 CaptureSequence = 0;
    int32 DivergenceSampleIndex = 0;
    FGuid StableSensorId;
    uint64 ExperimentSeed = 0;
};

/** CPU-side hit snapshot shared by hitpoint noise and intensity processing. */
struct RGLUNREAL_API FRGLPhysicalHit
{
    bool bIsHit = false;
    FVector OriginSensorLocal = FVector::ZeroVector;
    FVector DirectionSensorLocal = FVector::ForwardVector;
    FVector PositionSensorLocal = FVector::ZeroVector;
    float DistanceMeters = 0.0f;
    float Intensity = 0.0f;
    int32 SensorId = INDEX_NONE;
    int32 LocalRayIndex = INDEX_NONE;
    uint64 CaptureSequence = 0;
    int32 DivergenceSampleIndex = 0;
};

/** Parameters for the three noise submodels owned by the Noise module. */
struct RGLUNREAL_API FRGLNoisePreprocessSettings
{
    bool bEnabled = true;
    float AngularMeanDegrees = 0.0f;
    float HorizontalAngularStdDevDegrees = 0.0f;
    float VerticalAngularStdDevDegrees = 0.0f;
    float DistanceMeanMeters = 0.0f;
    float DistanceStdDevBaseMeters = 0.0f;
    float DistanceStdDevRisePerMeter = 0.0f;
};

/** Beam footprint and supplemental-ray parameters for the Divergence module. */
struct RGLUNREAL_API FRGLDivergencePreprocessSettings
{
    bool bEnabled = true;
    float HorizontalDegrees = 0.0f;
    float VerticalDegrees = 0.0f;
    int32 SupplementalRayCount = 0;
    uint32 Seed = 0;
};

/** Reference intensity parameters; range attenuation is intentionally opt-in. */
struct RGLUNREAL_API FRGLIntensityPreprocessSettings
{
    bool bEnabled = true;
    float DefaultIntensity = 0.0f;
    float ReflectivityAlpha = 0.0f;
    float RangeAttenuationPerMeter = 0.0f;
};

struct RGLUNREAL_API FRGLIntensityInput
{
    bool bHasNativeIntensity = false;
    float NativeIntensity = 0.0f;
    float Reflectivity = 1.0f;
};
