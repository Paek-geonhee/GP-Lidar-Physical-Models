#pragma once

#include "CoreMinimal.h"
#include "Containers/StaticArray.h"

// All vectors below use the RGL right-handed world basis, positions in metres.
// The caller supplies the full native ray pose basis after angular-ray noise.
struct RGLUNREAL_API FRGLNativeReferencePose
{
    FVector OriginMeters = FVector::ZeroVector;
    FVector AxisX = FVector(1, 0, 0);
    FVector AxisY = FVector(0, 1, 0);
    FVector AxisZ = FVector(0, 0, 1);
};

struct RGLUNREAL_API FRGLNativeReferenceSample
{
    int32 SampleIndex = 0;
    FVector OriginMeters = FVector::ZeroVector;
    FVector Direction = FVector(0, 0, 1);
};

// Indexed by sample index, including misses. ActualPositionMeters is the real
// Scene-query hit; it is never replaced with the center-axis reconstruction.
struct RGLUNREAL_API FRGLNativeReferenceHit
{
    bool bHit = false;
    bool bHasIntensity = false;
    double DistanceMeters = 0;
    double Intensity = 0;
    FVector ActualPositionMeters = FVector::ZeroVector;
};

struct RGLUNREAL_API FRGLNativeReferenceSelection
{
    int32 First = INDEX_NONE;
    int32 Second = INDEX_NONE;
    int32 Last = INDEX_NONE;
    int32 Strongest = INDEX_NONE;
    int32 SecondStrongest = INDEX_NONE;
    bool bIntensityComplete = false;
};

struct RGLUNREAL_API FRGLNativeReferenceKey
{
    FGuid StableSensorId;
    int32 SensorId = INDEX_NONE;
    uint64 CaptureSequence = 0;
    int32 LocalRayIndex = INDEX_NONE;
    int32 SampleIndex = INDEX_NONE;
};

struct RGLUNREAL_API FRGLNativeReferenceRecoveredHit
{
    FRGLNativeReferenceKey Key;
    FRGLNativeReferenceHit Hit;
};

// Factory-built local float coefficients. Reuse across poses with identical H/V.
class RGLUNREAL_API FRGLNativeReferencePattern
{
public:
    FRGLNativeReferencePattern() { for (auto& D : Directions) { D = FVector3f::ZeroVector; } }
    int32 Num() const { return Count; }
private:
    friend class FRGLNativeDivergenceReference;
    TStaticArray<FVector3f, 58> Directions;
    int32 Count = 0;
};

class RGLUNREAL_API FRGLNativeDivergenceReference
{
public:
    static constexpr int32 SamplesPerBeam = 58;

    // Full angles in degrees; both zero or both strictly positive. Zero emits
    // only the center query. Returns false without partial output on invalid input.
    static bool BuildSamples(const FRGLNativeReferencePose& Pose, double HorizontalDegrees,
        double VerticalDegrees, TArray<FRGLNativeReferenceSample>& OutSamples);

    static bool BuildPattern(double HorizontalDegrees, double VerticalDegrees, FRGLNativeReferencePattern& OutPattern);
    static bool BuildSamples(const FRGLNativeReferencePose& Pose, const FRGLNativeReferencePattern& Pattern,
        TArray<FRGLNativeReferenceSample>& OutSamples);

    // Expects one slot per emitted sample in ascending sample order, including
    // misses. Does not group or infer identities from compacted output positions.
    static bool Reduce(const TArray<FRGLNativeReferenceHit>& Slots, FRGLNativeReferenceSelection& Out);

    // Explicit queries use native FIRST: a compacted emitted index may occur at
    // most once. Any invalid index or identity fails the whole capture.
    static bool Recover(const TArray<FRGLNativeReferenceKey>& Sidecar, const TArray<uint32>& RayIndices,
        const TArray<FRGLNativeReferenceHit>& Hits, TArray<FRGLNativeReferenceRecoveredHit>& Out);

    static FVector CenterAxisPosition(const FRGLNativeReferencePose& Pose, double DistanceMeters);
};
