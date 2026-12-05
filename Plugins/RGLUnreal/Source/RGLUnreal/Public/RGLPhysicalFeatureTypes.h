#pragma once

#include "CoreMinimal.h"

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
