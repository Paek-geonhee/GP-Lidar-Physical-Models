#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "RGLNoisePreprocessor.h"

namespace RGLHitNoiseTests
{
FRGLHitNoiseKey Key(int32 ReturnOccurrence = 0)
{
    FRGLHitNoiseKey Result;
    Result.ExperimentSeed = 104729;
    Result.StableSensorId = FGuid(0x10203040, 0x50607080, 0x90abcdef, 0xfedcba09);
    Result.CaptureSequence = 17;
    Result.LocalRayIndex = 23;
    Result.DivergenceSampleIndex = 0;
    Result.ReturnOccurrence = ReturnOccurrence;
    return Result;
}

FRGLPhysicalHit Hit()
{
    FRGLPhysicalHit Result;
    Result.bIsHit = true;
    Result.OriginSensorLocal = FVector(123.0, -456.0, 78.0);
    Result.PositionSensorLocal = Result.OriginSensorLocal + FVector(2000.0, -200.0, 300.0);
    Result.DirectionSensorLocal = (Result.PositionSensorLocal - Result.OriginSensorLocal).GetSafeNormal();
    Result.DistanceMeters = static_cast<float>((Result.PositionSensorLocal - Result.OriginSensorLocal).Length() * .01);
    Result.Intensity = 42.0f;
    Result.SensorId = 9;
    Result.LocalRayIndex = 23;
    Result.CaptureSequence = 17;
    Result.DivergenceSampleIndex = 0;
    return Result;
}

bool Same(const FRGLPhysicalHit& A, const FRGLPhysicalHit& B)
{
    return A.bIsHit == B.bIsHit && A.OriginSensorLocal.Equals(B.OriginSensorLocal, 0) &&
        A.DirectionSensorLocal.Equals(B.DirectionSensorLocal, 0) && A.PositionSensorLocal.Equals(B.PositionSensorLocal, 0) &&
        A.DistanceMeters == B.DistanceMeters && A.Intensity == B.Intensity && A.SensorId == B.SensorId &&
        A.LocalRayIndex == B.LocalRayIndex && A.CaptureSequence == B.CaptureSequence &&
        A.DivergenceSampleIndex == B.DivergenceSampleIndex;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLHitpointAngularContractTest, "RGL.Noise.HitpointDistance.HitpointContract",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLHitpointAngularContractTest::RunTest(const FString&)
{
    using namespace RGLHitNoiseTests;
    FRGLNoisePreprocessSettings Settings;
    Settings.AngularMeanDegrees = .05f;
    Settings.HorizontalAngularStdDevDegrees = .35f;
    Settings.VerticalAngularStdDevDegrees = .25f;
    const auto Original = Hit();
    auto First = Original;
    FRGLAngularHitpointNoiseSample Sample;
    TestTrue(TEXT("Valid hitpoint input accepted"), FRGLNoisePreprocessor::ApplyAngularHitpoint(First, Settings, Key(), &Sample));
    TestTrue(TEXT("Horizontal and vertical draws are nonzero"), Sample.HorizontalRadians != 0 && Sample.VerticalRadians != 0);
    TestFalse(TEXT("Hitpoint position changed"), First.PositionSensorLocal.Equals(Original.PositionSensorLocal, 1.e-6));
    const FVector OriginalOffsetM = (Original.PositionSensorLocal - Original.OriginSensorLocal) * .01;
    const FVector OutputOffsetM = (First.PositionSensorLocal - First.OriginSensorLocal) * .01;
    TestTrue(TEXT("Angular rotation preserves range"), FMath::Abs(OutputOffsetM.Length() - OriginalOffsetM.Length()) < 1.e-10);
    TestTrue(TEXT("Position and distance remain synchronized"), FMath::Abs(OutputOffsetM.Length() - First.DistanceMeters) < 1.e-6);
    TestTrue(TEXT("Direction matches the rotated point"), First.DirectionSensorLocal.Equals(OutputOffsetM.GetSafeNormal(), 1.e-10));
    TestTrue(TEXT("Sensor-local origin is preserved"), First.OriginSensorLocal.Equals(Original.OriginSensorLocal, 0));
    TestTrue(TEXT("Hit identity, intensity and capture metadata are preserved"), First.bIsHit && First.Intensity == Original.Intensity &&
        First.SensorId == Original.SensorId && First.LocalRayIndex == Original.LocalRayIndex &&
        First.CaptureSequence == Original.CaptureSequence && First.DivergenceSampleIndex == Original.DivergenceSampleIndex);

    auto Replay = Original;
    FRGLAngularHitpointNoiseSample ReplaySample;
    TestTrue(TEXT("Same hit key replays"), FRGLNoisePreprocessor::ApplyAngularHitpoint(Replay, Settings, Key(), &ReplaySample));
    TestTrue(TEXT("Same key yields exact sample and hit"), Sample.HorizontalRadians == ReplaySample.HorizontalRadians &&
        Sample.VerticalRadians == ReplaySample.VerticalRadians && Same(First, Replay));
    auto OtherReturn = Original;
    FRGLAngularHitpointNoiseSample OtherSample;
    TestTrue(TEXT("Different return key accepted"), FRGLNoisePreprocessor::ApplyAngularHitpoint(OtherReturn, Settings, Key(1), &OtherSample));
    TestFalse(TEXT("Return slots use distinct angular streams"), Sample.HorizontalRadians == OtherSample.HorizontalRadians &&
        Sample.VerticalRadians == OtherSample.VerticalRadians);

    FRGLNoisePreprocessSettings Zero;
    auto Identity = Original;
    TestTrue(TEXT("Zero angular model bypasses"), FRGLNoisePreprocessor::ApplyAngularHitpoint(Identity, Zero, FRGLHitNoiseKey()));
    TestTrue(TEXT("Zero angular path is exact identity"), Same(Identity, Original));
    Zero.bEnabled = false; Zero.AngularMeanDegrees = 2.0f;
    TestTrue(TEXT("Disabled angular model bypasses"), FRGLNoisePreprocessor::ApplyAngularHitpoint(Identity, Zero, FRGLHitNoiseKey()));
    TestTrue(TEXT("Disabled path is exact identity"), Same(Identity, Original));

    auto Miss = Original; Miss.bIsHit = false;
    const auto MissBefore = Miss;
    TestTrue(TEXT("Miss bypasses angular postprocess"), FRGLNoisePreprocessor::ApplyAngularHitpoint(Miss, Settings, Key()));
    TestTrue(TEXT("Miss is not synthesized or changed"), Same(Miss, MissBefore));
    auto Invalid = Original; const auto BeforeInvalid = Invalid; auto BadKey = Key(); BadKey.LocalRayIndex = INDEX_NONE;
    TestFalse(TEXT("Invalid hit key rejected"), FRGLNoisePreprocessor::ApplyAngularHitpoint(Invalid, Settings, BadKey));
    TestTrue(TEXT("Rejected angular input is not mutated"), Same(Invalid, BeforeInvalid));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLDistanceContractTest, "RGL.Noise.HitpointDistance.DistanceContract",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLDistanceContractTest::RunTest(const FString&)
{
    using namespace RGLHitNoiseTests;
    auto Original = Hit();
    FRGLNoisePreprocessSettings Settings;
    Settings.DistanceMeanMeters = .01f;
    Settings.DistanceStdDevBaseMeters = .02f;
    Settings.DistanceStdDevRisePerMeter = .003f;
    auto Result = Original;
    FRGLDistanceNoiseSample Sample;
    TestTrue(TEXT("Valid distance input accepted"), FRGLNoisePreprocessor::ApplyDistance(Result, Settings, Key(), &Sample));
    const double InputDistance = (Original.PositionSensorLocal - Original.OriginSensorLocal).Length() * .01;
    const FVector Direction = (Original.PositionSensorLocal - Original.OriginSensorLocal).GetSafeNormal();
    const double ExpectedSigma = Settings.DistanceStdDevBaseMeters + Settings.DistanceStdDevRisePerMeter * InputDistance;
    const double ExpectedDistance = InputDistance + Settings.DistanceMeanMeters + ExpectedSigma * Sample.StandardNormal;
    const FVector ExpectedPosition = Original.OriginSensorLocal + Direction * (ExpectedDistance * 100.0);
    TestTrue(TEXT("Sigma is base plus range times rise"), FMath::Abs(Sample.SigmaMeters - ExpectedSigma) < 1.e-12);
    TestTrue(TEXT("Distance applies bias and keyed Gaussian draw"), FMath::Abs(Result.DistanceMeters - ExpectedDistance) < 2.e-6);
    TestTrue(TEXT("XYZ is moved along the incoming hit direction"), Result.PositionSensorLocal.Equals(ExpectedPosition, 2.e-5));
    TestTrue(TEXT("Signed distance equals projection onto pre-distance direction"),
        FMath::Abs(FVector::DotProduct((Result.PositionSensorLocal - Result.OriginSensorLocal) * .01, Direction) - Result.DistanceMeters) < 2.e-6);
    TestTrue(TEXT("Position norm equals absolute signed distance"),
        FMath::Abs((Result.PositionSensorLocal - Result.OriginSensorLocal).Length() * .01 - FMath::Abs(Result.DistanceMeters)) < 2.e-6);
    TestTrue(TEXT("Metadata and hit count are preserved"), Result.bIsHit && Result.Intensity == Original.Intensity &&
        Result.SensorId == Original.SensorId && Result.LocalRayIndex == Original.LocalRayIndex &&
        Result.CaptureSequence == Original.CaptureSequence && Result.DivergenceSampleIndex == Original.DivergenceSampleIndex);

    auto Replay = Original;
    FRGLDistanceNoiseSample ReplaySample;
    TestTrue(TEXT("Same return key replays"), FRGLNoisePreprocessor::ApplyDistance(Replay, Settings, Key(), &ReplaySample));
    TestTrue(TEXT("Same key gives exact distance output"), Sample.StandardNormal == ReplaySample.StandardNormal && Same(Result, Replay));

    auto OtherReturn = Original;
    FRGLDistanceNoiseSample OtherSample;
    TestTrue(TEXT("Other return slot accepted"), FRGLNoisePreprocessor::ApplyDistance(OtherReturn, Settings, Key(1), &OtherSample));
    TestFalse(TEXT("Distance stream includes return slot"), Sample.StandardNormal == OtherSample.StandardNormal);

    auto Short = Original;
    Short.PositionSensorLocal = Short.OriginSensorLocal + FVector(50.0, 0, 0);
    Short.DirectionSensorLocal = FVector::ForwardVector;
    Short.DistanceMeters = .5f;
    auto NegativeSettings = FRGLNoisePreprocessSettings(); NegativeSettings.DistanceMeanMeters = -1.0f;
    TestTrue(TEXT("Finite signed-distance result accepted"), FRGLNoisePreprocessor::ApplyDistance(Short, NegativeSettings, Key()));
    TestTrue(TEXT("Negative distance is retained without dropping the hit"), Short.bIsHit && Short.DistanceMeters < 0);
    TestTrue(TEXT("Negative point lies along the signed ray beyond the origin"), Short.PositionSensorLocal.X < Short.OriginSensorLocal.X);

    auto Identity = Original;
    FRGLNoisePreprocessSettings Zero;
    TestTrue(TEXT("Zero distance model bypasses"), FRGLNoisePreprocessor::ApplyDistance(Identity, Zero, FRGLHitNoiseKey()));
    TestTrue(TEXT("Zero distance path is exact identity"), Same(Identity, Original));
    auto Miss = Original; Miss.bIsHit = false; const auto MissBefore = Miss;
    TestTrue(TEXT("Miss bypasses distance postprocess"), FRGLNoisePreprocessor::ApplyDistance(Miss, Settings, Key()));
    TestTrue(TEXT("Distance model does not synthesize a miss"), Same(Miss, MissBefore));
    auto Invalid = Original; const auto BeforeInvalid = Invalid; auto BadSettings = Settings; BadSettings.DistanceStdDevBaseMeters = -1;
    TestFalse(TEXT("Negative standard deviation rejected"), FRGLNoisePreprocessor::ApplyDistance(Invalid, BadSettings, Key()));
    TestTrue(TEXT("Rejected distance input is not mutated"), Same(Invalid, BeforeInvalid));
    return !HasAnyErrors();
}
#endif
