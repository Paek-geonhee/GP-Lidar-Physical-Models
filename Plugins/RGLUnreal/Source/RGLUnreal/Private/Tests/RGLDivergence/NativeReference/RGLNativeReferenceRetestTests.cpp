#include "RGLDivergence/NativeReference/RGLNativeDivergenceReference.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// Synthetic values exercise selection rules only. They are not Scene hits or
// evidence of native parity; those require the separate real-scene test.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLNativeReferenceRetestStrictOrder,
    "RGL.Divergence.NativeReference.Retest.StrictOrder",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRGLNativeReferenceRetestStrictOrder::RunTest(const FString& Parameters)
{
    TArray<FRGLNativeReferenceHit> Slots;
    Slots.SetNum(FRGLNativeDivergenceReference::SamplesPerBeam);
    const auto Set = [&Slots](int32 I, double Distance, double Intensity)
    {
        Slots[I].bHit = true; Slots[I].bHasIntensity = true;
        Slots[I].DistanceMeters = Distance; Slots[I].Intensity = Intensity;
    };
    FRGLNativeReferenceSelection Out;
    Set(10, 16.2858887, 9.31342316);
    Set(11, 16.2858829, 28.5581589);
    TestTrue(TEXT("near tie accepted"), FRGLNativeDivergenceReference::Reduce(Slots, Out));
    TestEqual(TEXT("FIRST uses strict distance, not intensity or epsilon"), Out.First, 11);
    TestEqual(TEXT("SECOND retains previous first"), Out.Second, 10);
    TestEqual(TEXT("LAST is farther"), Out.Last, 10);
    TestEqual(TEXT("STRONGEST compares supplied score"), Out.Strongest, 11);
    Set(11, 16.2858887, 9.31342316);
    TestTrue(TEXT("exact tie accepted"), FRGLNativeDivergenceReference::Reduce(Slots, Out));
    TestEqual(TEXT("exact tie preserves earlier sample"), Out.First, 10);
    TestEqual(TEXT("native-compatible second may reuse first"), Out.Second, 10);
    TestEqual(TEXT("exact intensity tie preserves earlier sample"), Out.Strongest, 10);
    TestEqual(TEXT("native-compatible second strongest may reuse first"), Out.SecondStrongest, 10);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLNativeReferenceRetestMissingScore,
    "RGL.Divergence.NativeReference.Retest.MissingScore",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRGLNativeReferenceRetestMissingScore::RunTest(const FString& Parameters)
{
    TArray<FRGLNativeReferenceHit> Slots;
    Slots.SetNum(FRGLNativeDivergenceReference::SamplesPerBeam);
    Slots[0].bHit = true; Slots[0].bHasIntensity = true; Slots[0].DistanceMeters = 3; Slots[0].Intensity = 2;
    Slots[4].bHit = true; Slots[4].bHasIntensity = false; Slots[4].DistanceMeters = 2;
    FRGLNativeReferenceSelection Out;
    TestTrue(TEXT("distance selection accepts a missing score"), FRGLNativeDivergenceReference::Reduce(Slots, Out));
    TestEqual(TEXT("FIRST uses closer candidate"), Out.First, 4);
    TestFalse(TEXT("incomplete score is not authoritative"), Out.bIntensityComplete);
    TestEqual(TEXT("STRONGEST withheld"), Out.Strongest, INDEX_NONE);
    Slots.SetNum(57);
    TestFalse(TEXT("partial fixed pattern rejected"), FRGLNativeDivergenceReference::Reduce(Slots, Out));
    return true;
}
#endif
