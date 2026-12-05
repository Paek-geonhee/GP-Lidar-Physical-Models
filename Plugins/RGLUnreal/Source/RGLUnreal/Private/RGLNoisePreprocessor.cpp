#include "RGLNoisePreprocessor.h"

namespace
{
// Version 1: FNV-1a over explicit little-endian words; no padding, GetTypeHash or
// platform-dependent GUID string formatting. Counter draws use SplitMix64.
uint64 AxisSeed(const FRGLAngularRayNoiseKey& Key, uint32 Axis, const FRGLNoiseCaptureCache* Cache)
{
    uint64 Hash = Cache ? Cache->GetPrefix() : FRGLNoisePreprocessor::MakeCaptureCache(Key.ExperimentSeed, Key.StableSensorId, Key.CaptureSequence).GetPrefix();
    auto Word = [&Hash](uint64 Value, int32 Bytes)
    {
        for (int32 I = 0; I < Bytes; ++I)
        {
            Hash = (Hash ^ (Value & 255)) * 1099511628211ull;
            Value >>= 8;
        }
    };
    Word(static_cast<uint32>(Key.LocalRayIndex), 4);
    Word(static_cast<uint32>(Key.DivergenceSampleIndex), 4);
    Word(0x41524159, 4); // angular-ray domain; distinct from future hitpoint/distance
    Word(Axis, 4); // H=0, V=1; independent draws
    return Hash;
}

uint64 HitSeed(const FRGLHitNoiseKey& Key, uint32 ModelTag, uint32 Axis, const FRGLNoiseCaptureCache* Cache)
{
    uint64 Hash = Cache ? Cache->GetPrefix() : FRGLNoisePreprocessor::MakeCaptureCache(Key.ExperimentSeed, Key.StableSensorId, Key.CaptureSequence).GetPrefix();
    auto Word = [&Hash](uint64 Value, int32 Bytes)
    {
        for (int32 I = 0; I < Bytes; ++I)
        {
            Hash = (Hash ^ (Value & 255)) * 1099511628211ull;
            Value >>= 8;
        }
    };
    Word(static_cast<uint32>(Key.LocalRayIndex), 4);
    Word(static_cast<uint32>(Key.DivergenceSampleIndex), 4);
    Word(static_cast<uint32>(Key.ReturnOccurrence), 4);
    Word(ModelTag, 4);
    Word(Axis, 4);
    return Hash;
}

uint64 Next(uint64& State)
{
    uint64 Z = (State += 0x9e3779b97f4a7c15ull);
    Z = (Z ^ (Z >> 30)) * 0xbf58476d1ce4e5b9ull;
    Z = (Z ^ (Z >> 27)) * 0x94d049bb133111ebull;
    return Z ^ (Z >> 31);
}

double Gaussian(uint64 State)
{
    // Open (0,1), 52 bits: log(0) and rounding to 1 are impossible.
    const double U1 = (static_cast<double>(Next(State) >> 12) + 0.5) / 4503599627370496.0;
    const double U2 = (static_cast<double>(Next(State) >> 12) + 0.5) / 4503599627370496.0;
    return FMath::Sqrt(-2.0 * FMath::Loge(U1)) * FMath::Cos(2.0 * UE_DOUBLE_PI * U2);
}
}

FRGLNoiseCaptureCache FRGLNoisePreprocessor::MakeCaptureCache(uint64 ExperimentSeed,
    const FGuid& StableSensorId, uint64 CaptureSequence)
{
    FRGLNoiseCaptureCache Result;
    Result.ExperimentSeed = ExperimentSeed; Result.StableSensorId = StableSensorId;
    Result.CaptureSequence = CaptureSequence;
    uint64 Hash = 14695981039346656037ull;
    auto Word = [&Hash](uint64 Value, int32 Bytes)
    {
        for (int32 I = 0; I < Bytes; ++I) { Hash = (Hash ^ (Value & 255)) * 1099511628211ull; Value >>= 8; }
    };
    Word(1, 4); Word(ExperimentSeed, 8);
    Word(StableSensorId.A, 4); Word(StableSensorId.B, 4);
    Word(StableSensorId.C, 4); Word(StableSensorId.D, 4); Word(CaptureSequence, 8);
    Result.Prefix = Hash;
    return Result;
}

FTransform FRGLNoisePreprocessor::RotateAngularRayPose(const FTransform& Pose,
    const FRGLAngularRayNoiseSample& Sample)
{
    // C^-1 Rx(v) Ry(h) C. Reflection across Y conjugates the X rotation.
    const FQuat Q = FQuat(FVector::XAxisVector, -Sample.VerticalRadians) *
        FQuat(FVector::YAxisVector, Sample.HorizontalRadians);
    const FVector OriginMeters = Pose.GetTranslation() * 0.01;
    return FTransform(Q * Pose.GetRotation(), Q.RotateVector(OriginMeters) * 100.0, Pose.GetScale3D());
}

bool FRGLNoisePreprocessor::ApplyAngularRay(FTransform& Pose,
    const FRGLNoisePreprocessSettings& Settings, const FRGLAngularRayNoiseKey& Key,
    FRGLAngularRayNoiseSample* OutSample, const FRGLNoiseCaptureCache* Cache)
{
    if (OutSample) { *OutSample = {}; }
    if (!Settings.bEnabled || (Settings.AngularMeanDegrees == 0 &&
        Settings.HorizontalAngularStdDevDegrees == 0 && Settings.VerticalAngularStdDevDegrees == 0))
    {
        return true; // bit-preserving; do not normalize or round-trip units
    }
    if ((Cache && !Cache->Matches(Key.ExperimentSeed, Key.StableSensorId, Key.CaptureSequence)) ||
        !Key.StableSensorId.IsValid() || Key.LocalRayIndex < 0 || Key.DivergenceSampleIndex != 0 ||
        Pose.ContainsNaN() || !Pose.GetRotation().IsNormalized() ||
        !Pose.GetScale3D().Equals(FVector::OneVector, 1.e-12) ||
        !FMath::IsFinite(Settings.AngularMeanDegrees) ||
        !FMath::IsFinite(Settings.HorizontalAngularStdDevDegrees) ||
        !FMath::IsFinite(Settings.VerticalAngularStdDevDegrees) ||
        Settings.HorizontalAngularStdDevDegrees < 0 || Settings.VerticalAngularStdDevDegrees < 0)
    {
        return false;
    }
    FRGLAngularRayNoiseSample Sample;
    Sample.HorizontalRadians = FMath::DegreesToRadians(static_cast<double>(Settings.AngularMeanDegrees) +
        Settings.HorizontalAngularStdDevDegrees * Gaussian(AxisSeed(Key, 0, Cache)));
    Sample.VerticalRadians = FMath::DegreesToRadians(static_cast<double>(Settings.AngularMeanDegrees) +
        Settings.VerticalAngularStdDevDegrees * Gaussian(AxisSeed(Key, 1, Cache)));
    const FTransform Result = RotateAngularRayPose(Pose, Sample);
    if (Result.ContainsNaN()) { return false; }
    Pose = Result;
    if (OutSample) { *OutSample = Sample; }
    return true;
}

bool FRGLNoisePreprocessor::ApplyAngularHitpoint(FRGLPhysicalHit& Hit,
    const FRGLNoisePreprocessSettings& Settings, const FRGLHitNoiseKey& Key,
    FRGLAngularHitpointNoiseSample* OutSample, const FRGLNoiseCaptureCache* Cache)
{
    if (OutSample) { *OutSample = {}; }
    if (!Settings.bEnabled || (Settings.AngularMeanDegrees == 0 &&
        Settings.HorizontalAngularStdDevDegrees == 0 && Settings.VerticalAngularStdDevDegrees == 0))
    {
        return true; // exact identity, including every field and metadata value
    }
    if (!Hit.bIsHit) { return true; } // misses are not manufactured or mutated
    if (Hit.DistanceMeters == 0) { return true; } // contract: valid zero-range input is an exact bypass
    if ((Cache && !Cache->Matches(Key.ExperimentSeed, Key.StableSensorId, Key.CaptureSequence)) ||
        !Key.StableSensorId.IsValid() || Key.LocalRayIndex < 0 || Key.DivergenceSampleIndex < 0 ||
        Key.ReturnOccurrence < 0 || !FMath::IsFinite(Settings.AngularMeanDegrees) ||
        !FMath::IsFinite(Settings.HorizontalAngularStdDevDegrees) ||
        !FMath::IsFinite(Settings.VerticalAngularStdDevDegrees) ||
        Settings.HorizontalAngularStdDevDegrees < 0 || Settings.VerticalAngularStdDevDegrees < 0 ||
        Hit.OriginSensorLocal.ContainsNaN() || Hit.PositionSensorLocal.ContainsNaN() ||
        !FMath::IsFinite(Hit.DistanceMeters) || Hit.DistanceMeters <= 0)
    {
        return false;
    }

    const FVector OffsetMeters = (Hit.PositionSensorLocal - Hit.OriginSensorLocal) * 0.01;
    const double GeometricDistance = OffsetMeters.Length();
    if (!FMath::IsFinite(GeometricDistance) || GeometricDistance <= UE_DOUBLE_SMALL_NUMBER)
    {
        return false;
    }

    FRGLAngularHitpointNoiseSample Sample;
    Sample.HorizontalRadians = FMath::DegreesToRadians(static_cast<double>(Settings.AngularMeanDegrees) +
        Settings.HorizontalAngularStdDevDegrees * Gaussian(HitSeed(Key, 0x41485054, 0, Cache)));
    Sample.VerticalRadians = FMath::DegreesToRadians(static_cast<double>(Settings.AngularMeanDegrees) +
        Settings.VerticalAngularStdDevDegrees * Gaussian(HitSeed(Key, 0x41485054, 1, Cache)));

    // C^-1 Rx(v) Ry(h) C: UE's reflected Y basis conjugates the X rotation.
    const FQuat Q = FQuat(FVector::XAxisVector, -Sample.VerticalRadians) *
        FQuat(FVector::YAxisVector, Sample.HorizontalRadians);
    FRGLPhysicalHit Result = Hit;
    const FVector RotatedOffsetMeters = Q.RotateVector(OffsetMeters);
    Result.PositionSensorLocal = Hit.OriginSensorLocal + RotatedOffsetMeters * 100.0;
    const double RotatedDistance = RotatedOffsetMeters.Length();
    Result.DirectionSensorLocal = OffsetMeters.SizeSquared() < UE_SMALL_NUMBER ? FVector::ZeroVector : RotatedOffsetMeters / RotatedDistance;
    Result.DistanceMeters = static_cast<float>(RotatedDistance);
    if (Result.PositionSensorLocal.ContainsNaN() || Result.DirectionSensorLocal.ContainsNaN() ||
        !FMath::IsFinite(Result.DistanceMeters))
    {
        return false;
    }

    Hit = Result;
    if (OutSample) { *OutSample = Sample; }
    return true;
}

bool FRGLNoisePreprocessor::ApplyDistance(FRGLPhysicalHit& Hit,
    const FRGLNoisePreprocessSettings& Settings, const FRGLHitNoiseKey& Key,
    FRGLDistanceNoiseSample* OutSample, const FRGLNoiseCaptureCache* Cache)
{
    if (OutSample) { *OutSample = {}; }
    if (!Settings.bEnabled || (Settings.DistanceMeanMeters == 0 &&
        Settings.DistanceStdDevBaseMeters == 0 && Settings.DistanceStdDevRisePerMeter == 0))
    {
        return true; // exact identity, including signed distance and metadata
    }
    if (!Hit.bIsHit) { return true; }
    if (Hit.DistanceMeters == 0) { return true; } // do not invent a direction at the sensor origin
    if ((Cache && !Cache->Matches(Key.ExperimentSeed, Key.StableSensorId, Key.CaptureSequence)) ||
        !Key.StableSensorId.IsValid() || Key.LocalRayIndex < 0 || Key.DivergenceSampleIndex < 0 ||
        Key.ReturnOccurrence < 0 || !FMath::IsFinite(Settings.DistanceMeanMeters) ||
        !FMath::IsFinite(Settings.DistanceStdDevBaseMeters) ||
        !FMath::IsFinite(Settings.DistanceStdDevRisePerMeter) ||
        Settings.DistanceStdDevBaseMeters < 0 || Settings.DistanceStdDevRisePerMeter < 0 ||
        Hit.OriginSensorLocal.ContainsNaN() || Hit.PositionSensorLocal.ContainsNaN() ||
        !FMath::IsFinite(Hit.DistanceMeters) || Hit.DistanceMeters <= 0)
    {
        return false;
    }

    const FVector OffsetMeters = (Hit.PositionSensorLocal - Hit.OriginSensorLocal) * 0.01;
    const double GeometricDistance = OffsetMeters.Length();
    if (!FMath::IsFinite(GeometricDistance) || GeometricDistance <= UE_DOUBLE_SMALL_NUMBER)
    {
        return false;
    }
    const FVector Direction = OffsetMeters / GeometricDistance;
    FRGLDistanceNoiseSample Sample;
    Sample.StandardNormal = Gaussian(HitSeed(Key, 0x44495354, 0, Cache));
    Sample.SigmaMeters = static_cast<double>(Settings.DistanceStdDevBaseMeters) +
        static_cast<double>(Settings.DistanceStdDevRisePerMeter) * GeometricDistance;
    Sample.ErrorMeters = static_cast<double>(Settings.DistanceMeanMeters) +
        Sample.SigmaMeters * Sample.StandardNormal;
    const double OutputDistance = GeometricDistance + Sample.ErrorMeters;
    if (!FMath::IsFinite(Sample.StandardNormal) || !FMath::IsFinite(Sample.SigmaMeters) ||
        !FMath::IsFinite(Sample.ErrorMeters) || !FMath::IsFinite(OutputDistance) ||
        FMath::Abs(OutputDistance) > TNumericLimits<float>::Max())
    {
        return false;
    }

    FRGLPhysicalHit Result = Hit;
    Result.PositionSensorLocal = Hit.OriginSensorLocal + Direction * (OutputDistance * 100.0);
    Result.DirectionSensorLocal = Direction;
    Result.DistanceMeters = static_cast<float>(OutputDistance); // preserve the sign; never recompute from norm
    if (Result.PositionSensorLocal.ContainsNaN() || Result.DirectionSensorLocal.ContainsNaN())
    {
        return false;
    }

    Hit = Result;
    if (OutSample) { *OutSample = Sample; }
    return true;
}
