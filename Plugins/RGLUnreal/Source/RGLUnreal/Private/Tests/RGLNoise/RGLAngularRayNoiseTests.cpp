#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "RGLNoisePreprocessor.h"
#include "Async/Async.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include <limits>

namespace RGLNoiseTest
{
FString RawDirectory()
{
    FString Result;
    FParse::Value(FCommandLine::Get(), TEXT("RGLNoiseRaw="), Result);
    if (Result.IsEmpty())
    {
        Result = FPaths::ProjectSavedDir() / TEXT("NoisePrototype") / FDateTime::UtcNow().ToString(TEXT("%Y%m%dT%H%M%S"));
    }
    IFileManager::Get().MakeDirectory(*Result, true);
    return Result;
}

FRGLAngularRayNoiseKey Key(int32 Sensor = 0)
{
    FRGLAngularRayNoiseKey K;
    K.StableSensorId = FGuid(0x10203040 + Sensor, 0x50607080, 0x90abcdef, 0xfedcba09);
    K.CaptureSequence = 17;
    K.LocalRayIndex = 0;
    return K;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLAngularRayContractTest, "RGL.Noise.AngularRay.Contract",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLAngularRayContractTest::RunTest(const FString&)
{
    using namespace RGLNoiseTest;
    const FTransform Original(FRotator(19, -31, 47), FVector(13, -57, 92));
    FTransform Pose = Original;
    FRGLNoisePreprocessSettings S;
    auto K = Key();
    TestTrue(TEXT("Zero bypass accepted"), FRGLNoisePreprocessor::ApplyAngularRay(Pose, S, K));
    TestTrue(TEXT("Zero exact pose components"), Pose.Equals(Original, 0));
    S.bEnabled = false; S.AngularMeanDegrees = 23;
    TestTrue(TEXT("Disabled bypass accepted"), FRGLNoisePreprocessor::ApplyAngularRay(Pose, S, K));
    TestTrue(TEXT("Disabled exact pose"), Pose.Equals(Original, 0));
    S.bEnabled = true;
    FRGLAngularRayNoiseSample Angles;
    TestTrue(TEXT("Mean-only accepted"), FRGLNoisePreprocessor::ApplyAngularRay(Pose, S, K, &Angles));
    TestTrue(TEXT("Sigma zero keeps nonzero mean"), FMath::IsNearlyEqual(Angles.HorizontalRadians, FMath::DegreesToRadians(23.0), 1.e-14));
    // Independent component equations, with C on entry and exit; not the quaternion implementation.
    auto Reference = [](FVector V, double H, double Vertical)
    {
        V.Y = -V.Y;
        const FVector Y(FMath::Cos(H)*V.X + FMath::Sin(H)*V.Z, V.Y,
            -FMath::Sin(H)*V.X + FMath::Cos(H)*V.Z);
        return FVector(Y.X, -(FMath::Cos(Vertical)*Y.Y - FMath::Sin(Vertical)*Y.Z),
            FMath::Sin(Vertical)*Y.Y + FMath::Cos(Vertical)*Y.Z);
    };
    for (auto A : {FRGLAngularRayNoiseSample{0.37, 0}, {0, -0.61}, {0.37, -0.61}, {2.3, 1.9}})
    {
        const auto R = FRGLNoisePreprocessor::RotateAngularRayPose(Original, A);
        for (const FVector Axis : {FVector::XAxisVector, FVector::YAxisVector, FVector::ZAxisVector})
        {
            TestTrue(TEXT("All pose axes: C inverse Rx Ry C, no elevation clamp"),
                R.TransformVectorNoScale(Axis).Equals(Reference(Original.TransformVectorNoScale(Axis), A.HorizontalRadians, A.VerticalRadians), 1.e-12));
        }
        TestTrue(TEXT("Origin offset rotated in meters then returned in cm"),
            R.GetTranslation().Equals(Reference(Original.GetTranslation(), A.HorizontalRadians, A.VerticalRadians), 1.e-10));
        TestTrue(TEXT("Offset length preserved"), FMath::IsNearlyEqual(R.GetTranslation().Length(), Original.GetTranslation().Length(), 1.e-10));
    }
    S.AngularMeanDegrees = 0.02f; S.HorizontalAngularStdDevDegrees = .1f; S.VerticalAngularStdDevDegrees = .3f;
    Pose = Original;
    TestTrue(TEXT("Valid key"), FRGLNoisePreprocessor::ApplyAngularRay(Pose, S, K, &Angles));
    // Frozen v1 serialization/PRNG/Box-Muller vector, radians (Win64 UE5.8).
    TestTrue(TEXT("Seed v1 horizontal golden vector"), FMath::Abs(Angles.HorizontalRadians - (-0.00095407086237239973)) < 1.e-15);
    TestTrue(TEXT("Seed v1 vertical golden vector"), FMath::Abs(Angles.VerticalRadians - 0.0065259696984657891) < 1.e-15);
    auto Future = Async(EAsyncExecution::ThreadPool, [Original, S, K]() mutable
    {
        FTransform Copy = Original;
        FRGLNoisePreprocessor::ApplyAngularRay(Copy, S, K);
        return Copy;
    });
    TestTrue(TEXT("Copied value-only worker replays exactly"), Future.Get().Equals(Pose, 0));
    for (int32 Field = 0; Field < 8; ++Field)
    {
        auto Changed = K;
        switch (Field)
        {
        case 0: Changed.ExperimentSeed ^= 0x100000000ull; break;
        case 1: Changed.StableSensorId.A ^= 1; break;
        case 2: Changed.StableSensorId.B ^= 1; break;
        case 3: Changed.StableSensorId.C ^= 1; break;
        case 4: Changed.StableSensorId.D ^= 1; break;
        case 5: Changed.CaptureSequence ^= 0x100000000ull; break;
        case 6: ++Changed.LocalRayIndex; break;
        case 7: ++Changed.ExperimentSeed; break;
        }
        auto Copy = Original;
        FRGLNoisePreprocessor::ApplyAngularRay(Copy, S, Changed);
        TestFalse(TEXT("Each full-width key component changes sample"), Copy.Equals(Pose, 0));
    }
    for (int32 Invalid = 0; Invalid < 7; ++Invalid)
    {
        auto BadKey = K; auto BadSettings = S; auto Copy = Original;
        switch (Invalid)
        {
        case 0: BadKey.StableSensorId = FGuid(); break;
        case 1: BadKey.LocalRayIndex = -1; break;
        case 2: BadKey.DivergenceSampleIndex = 1; break;
        case 3: BadSettings.HorizontalAngularStdDevDegrees = -1; break;
        case 4: BadSettings.VerticalAngularStdDevDegrees = std::numeric_limits<float>::infinity(); break;
        case 5: BadSettings.AngularMeanDegrees = std::numeric_limits<float>::quiet_NaN(); break;
        case 6: Copy.SetScale3D(FVector(2)); break;
        }
        const auto Before = Copy;
        TestFalse(TEXT("Invalid inputs rejected"), FRGLNoisePreprocessor::ApplyAngularRay(Copy, BadSettings, BadKey));
        TestTrue(TEXT("Rejection never mutates input"), Copy.Equals(Before, 0));
    }
    AddInfo(FString::Printf(TEXT("Key v1 sample H=%.17g V=%.17g"), Angles.HorizontalRadians, Angles.VerticalRadians));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLAngularRayDistributionTest, "RGL.Noise.AngularRay.Distribution",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLAngularRayDistributionTest::RunTest(const FString&)
{
    using namespace RGLNoiseTest;
    const FString Directory = RawDirectory();
    TUniquePtr<FArchive> Raw(IFileManager::Get().CreateFileWriter(*(Directory / TEXT("injected-angles.csv")), FILEWRITE_NoReplaceExisting));
    if (!TestTrue(TEXT("New raw file created without overwrite"), Raw.IsValid())) { return false; }
    auto Write = [&Raw](const FString& Text) { FTCHARToUTF8 U(*Text); Raw->Serialize((void*)U.Get(), U.Length()); };
    Write(TEXT("repeat,seed,sensor,guid,capture,ray,h_rad,v_rad\n"));
    FString Summary = TEXT("repeat,seed,sensor,axis,n,configured_mean_deg,configured_sigma_deg,mean_deg,std_deg\n");
    const uint64 Seeds[] = {104729, 130363, 155921};
    for (int32 Repeat = 0; Repeat < 3; ++Repeat)
    for (int32 Sensor = 0; Sensor < 10; ++Sensor)
    {
        auto K = Key(Sensor); K.ExperimentSeed = Seeds[Repeat];
        FRGLNoisePreprocessSettings S; S.AngularMeanDegrees = .015f * (Sensor - 4);
        S.HorizontalAngularStdDevDegrees = .05f + .01f * Sensor;
        S.VerticalAngularStdDevDegrees = .08f + .02f * Sensor;
        double Sum[2] = {}, Squares[2] = {};
        FString Chunk;
        for (int32 Ray = 0; Ray < 10000; ++Ray)
        {
            K.LocalRayIndex = Ray;
            FTransform Pose = FTransform::Identity;
            FRGLAngularRayNoiseSample A;
            if (!FRGLNoisePreprocessor::ApplyAngularRay(Pose, S, K, &A)) { AddError(TEXT("Valid statistical input rejected")); return false; }
            const double Degrees[] = {FMath::RadiansToDegrees(A.HorizontalRadians), FMath::RadiansToDegrees(A.VerticalRadians)};
            for (int32 Axis = 0; Axis < 2; ++Axis) { Sum[Axis] += Degrees[Axis]; Squares[Axis] += Degrees[Axis]*Degrees[Axis]; }
            Chunk += FString::Printf(TEXT("%d,%llu,%d,%s,%llu,%d,%.17g,%.17g\n"), Repeat, K.ExperimentSeed, Sensor,
                *K.StableSensorId.ToString(EGuidFormats::Digits), K.CaptureSequence, Ray, A.HorizontalRadians, A.VerticalRadians);
            if (Ray % 256 == 255) { Write(Chunk); Chunk.Reset(); }
        }
        Write(Chunk);
        for (int32 Axis = 0; Axis < 2; ++Axis)
        {
            const double Mean = Sum[Axis]/10000;
            const double Std = FMath::Sqrt((Squares[Axis] - Sum[Axis]*Sum[Axis]/10000)/9999);
            const double Sigma = Axis == 0 ? S.HorizontalAngularStdDevDegrees : S.VerticalAngularStdDevDegrees;
            TestTrue(TEXT("Protocol 7.3 mean error <= 5% sigma"), FMath::Abs(Mean-S.AngularMeanDegrees) <= .05*Sigma);
            TestTrue(TEXT("Protocol 7.2 stddev relative error <= 5%"), FMath::Abs(Std/Sigma-1) <= .05);
            Summary += FString::Printf(TEXT("%d,%llu,%d,%d,10000,%.9g,%.9g,%.12g,%.12g\n"), Repeat, Seeds[Repeat], Sensor, Axis,
                S.AngularMeanDegrees, Sigma, Mean, Std);
        }
    }
    Raw->Close();
    TestTrue(TEXT("Summary persisted"), FFileHelper::SaveStringToFile(Summary, *(Directory / TEXT("distribution-summary.csv"))));
    AddInfo(TEXT("10 sensors x 2 axes x 3 different fixed seeds x 10000 original rays/axis; replay excluded from N"));
    return !HasAnyErrors();
}
#endif
