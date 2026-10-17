#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "RGLFpsDisplaySubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLFpsDisplaySamplingTest,
    "RGL.Performance.FpsWidgetSampling",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRGLFpsDisplaySamplingTest::RunTest(const FString& Parameters)
{
    FRGLFpsSampler Sampler;

    TestTrue(TEXT("FPS widget update interval is exactly 0.25 seconds"),
        FMath::IsNearlyEqual(FRGLFpsSampler::UpdateIntervalSeconds, 0.25f));
    TestFalse(TEXT("The first 0.10 second frame does not publish an average"),
        Sampler.Tick(0.10f));
    TestFalse(TEXT("The second 0.10 second frame does not publish an average"),
        Sampler.Tick(0.10f));
    TestTrue(TEXT("The sample is published when the accumulated window reaches 0.25 seconds"),
        Sampler.Tick(0.05f));
    TestTrue(TEXT("Three frames over 0.25 seconds produce a 12 FPS average"),
        FMath::IsNearlyEqual(Sampler.GetAverageFps(), 12.0f, 0.01f));

    TestFalse(TEXT("A new measurement window starts after publication"),
        Sampler.Tick(0.125f));
    TestTrue(TEXT("The next independent 0.25 second window publishes"),
        Sampler.Tick(0.125f));
    TestTrue(TEXT("Two frames over the next 0.25 seconds produce an 8 FPS average"),
        FMath::IsNearlyEqual(Sampler.GetAverageFps(), 8.0f, 0.01f));

    Sampler.Reset();
    TestEqual(TEXT("Reset clears the last average"), Sampler.GetAverageFps(), 0.0f);
    return true;
}

#endif
