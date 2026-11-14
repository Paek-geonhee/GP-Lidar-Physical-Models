#include "RGLDivergence/NativeReference/RGLNativeDivergenceReference.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLNativeReferencePatternTest, "RGL.Divergence.NativeReference.Pattern",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRGLNativeReferencePatternTest::RunTest(const FString& Parameters)
{
    FRGLNativeReferencePose Pose;
    Pose.OriginMeters = FVector(1, 2, 3);
    TArray<FRGLNativeReferenceSample> Samples;
    TestTrue(TEXT("zero input accepted"), FRGLNativeDivergenceReference::BuildSamples(Pose, 0, 0, Samples));
    TestEqual(TEXT("zero emits center only"), Samples.Num(), 1);
    TestTrue(TEXT("zero direction preserved"), Samples[0].Direction.Equals(Pose.AxisZ, 1.e-9));
    TestFalse(TEXT("one zero axis rejected"), FRGLNativeDivergenceReference::BuildSamples(Pose, 2, 0, Samples));
    TestEqual(TEXT("failure leaves no partial samples"), Samples.Num(), 0);
    TestTrue(TEXT("positive angles accepted"), FRGLNativeDivergenceReference::BuildSamples(Pose, 6, 3, Samples));
    if (!TestEqual(TEXT("center plus 57"), Samples.Num(), 58)) { return false; }
    for (int32 I = 0; I < Samples.Num(); ++I)
    {
        TestEqual(TEXT("ordered sample identity"), Samples[I].SampleIndex, I);
        TestTrue(TEXT("origin preserved"), Samples[I].OriginMeters.Equals(Pose.OriginMeters, 1.e-9));
        TestTrue(TEXT("unit direction"), FMath::IsNearlyEqual(Samples[I].Direction.Size(), 1.0, 1.e-6));
    }
    for (int32 Layer = 0; Layer < 3; ++Layer)
    {
        const double Angle = FMath::DegreesToRadians(3.0 * (1.0 - Layer / 3.0));
        TestTrue(TEXT("ring first vertex uses half angle and scale"),
            Samples[1 + 19 * Layer].Direction.Equals(FVector(FMath::Sin(Angle), 0, FMath::Cos(Angle)), 1.e-6));
    }
    const int32 Vertex = 5;
    const double Phi = 2.0 * PI * Vertex / 19.0;
    const double H = FMath::DegreesToRadians(3.0) * FMath::Cos(Phi);
    const double V = FMath::DegreesToRadians(1.5) * FMath::Sin(Phi);
    TestTrue(TEXT("Rx(v) Ry(h) order"), Samples[1 + Vertex].Direction.Equals(
        FVector(FMath::Sin(H), -FMath::Sin(V) * FMath::Cos(H), FMath::Cos(V) * FMath::Cos(H)), 1.e-6));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLNativeReferenceReducerTest, "RGL.Divergence.NativeReference.Reducer",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRGLNativeReferenceReducerTest::RunTest(const FString& Parameters)
{
    TArray<FRGLNativeReferenceHit> Slots;
    Slots.SetNum(58);
    FRGLNativeReferenceSelection Result;
    TestTrue(TEXT("all miss is valid"), FRGLNativeDivergenceReference::Reduce(Slots, Result));
    TestEqual(TEXT("all miss has no first"), Result.First, INDEX_NONE);
    Slots[2].bHit = true; Slots[2].bHasIntensity = true; Slots[2].DistanceMeters = 5; Slots[2].Intensity = 9;
    TestTrue(TEXT("single hit"), FRGLNativeDivergenceReference::Reduce(Slots, Result));
    TestEqual(TEXT("single second remains first"), Result.Second, 2);
    Slots[3].bHit = true; Slots[3].bHasIntensity = true; Slots[3].DistanceMeters = 5; Slots[3].Intensity = 9;
    Slots[4].bHit = true; Slots[4].bHasIntensity = true; Slots[4].DistanceMeters = 3; Slots[4].Intensity = 10;
    TestTrue(TEXT("multiple hits"), FRGLNativeDivergenceReference::Reduce(Slots, Result));
    TestEqual(TEXT("first"), Result.First, 4); TestEqual(TEXT("second"), Result.Second, 2);
    TestEqual(TEXT("last ties retain earliest"), Result.Last, 2);
    TestEqual(TEXT("strongest"), Result.Strongest, 4); TestEqual(TEXT("second strongest"), Result.SecondStrongest, 2);
    Slots[3].bHasIntensity = false;
    TestTrue(TEXT("distance remains usable without complete intensity"), FRGLNativeDivergenceReference::Reduce(Slots, Result));
    TestFalse(TEXT("incomplete intensity cannot select strongest"), Result.bIntensityComplete);
    TestEqual(TEXT("strongest unavailable"), Result.Strongest, INDEX_NONE);
    FRGLNativeReferencePose Pose; Pose.OriginMeters = FVector(10, 20, 30);
    Slots[4].ActualPositionMeters = FVector(13, 20, 30);
    TestTrue(TEXT("center projection differs from actual hit"),
        !FRGLNativeDivergenceReference::CenterAxisPosition(Pose, 3).Equals(Slots[4].ActualPositionMeters));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLNativeReferenceRecoveryTest, "RGL.Divergence.NativeReference.Recovery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRGLNativeReferenceRecoveryTest::RunTest(const FString& Parameters)
{
    TArray<FRGLNativeReferenceKey> Keys;
    for (int32 I = 0; I < 3; ++I) { Keys.Add({FGuid(1, 2, 3, 4), 7, 11, 20, I}); }
    TArray<uint32> Indices = {2, 0};
    TArray<FRGLNativeReferenceHit> Hits; Hits.SetNum(2); Hits[0].bHit = Hits[1].bHit = true;
    TArray<FRGLNativeReferenceRecoveredHit> Out;
    TestTrue(TEXT("compact indices restore provenance independent of order"), FRGLNativeDivergenceReference::Recover(Keys, Indices, Hits, Out));
    if (!TestEqual(TEXT("two recovered hits"), Out.Num(), 2)) { return false; }
    TestEqual(TEXT("first is sample 2"), Out[0].Key.SampleIndex, 2);
    TestEqual(TEXT("second is sample 0"), Out[1].Key.SampleIndex, 0);
    Indices[1] = 2;
    TestFalse(TEXT("duplicate explicit query index rejected"), FRGLNativeDivergenceReference::Recover(Keys, Indices, Hits, Out));
    TestEqual(TEXT("failure clears partial output"), Out.Num(), 0);
    Indices[1] = 99;
    TestFalse(TEXT("out of range rejected"), FRGLNativeDivergenceReference::Recover(Keys, Indices, Hits, Out));
    return true;
}
#endif
