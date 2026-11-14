#include "RGLDivergence/SpacingAdaptive/RGLSpacingAdaptive.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLSpacingCalculationTest, "RGL.Divergence.SpacingAdaptive.Calculation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRGLSpacingCalculationTest::RunTest(const FString&)
{
    FRGLPhysicalRay Base;
    Base.SensorId = 7;
    Base.LocalRayIndex = 12;
    Base.CaptureSequence = 34;
    FRGLSpacingSettings S;
    FRGLSpacingBatch Identity;
    TestTrue(TEXT("zero accepted"), FRGLSpacingAdaptive::BuildOnePass(Base, S, Identity));
    TestEqual(TEXT("zero center only"), Identity.Samples.Num(), 1);
    TestTrue(TEXT("zero ray unchanged"), Identity.Samples[0].Ray.DirectionSensorLocal == Base.DirectionSensorLocal);
    S.HorizontalFullDegrees = 2;
    S.VerticalFullDegrees = 2;
    S.ReferenceRangeMeters = 10;
    S.MaxCellDiameterMeters = 0.2;
    S.MaxSupplementalSamples = 1000;
    S.MaxRefinementRounds = 4;
    FRGLSpacingBatch One, Repeat, Initial, Refined;
    TestTrue(TEXT("one pass"), FRGLSpacingAdaptive::BuildOnePass(Base, S, One));
    TestTrue(TEXT("repeat"), FRGLSpacingAdaptive::BuildOnePass(Base, S, Repeat));
    TestEqual(TEXT("repeat sample count"), One.Samples.Num(), Repeat.Samples.Num());
    TestFalse(TEXT("spacing resolved"), One.bSpacingUnresolved);
    for (int32 I = 0; I < One.Samples.Num(); ++I)
    {
        TestEqual(TEXT("stable index"), One.Samples[I].Ray.DivergenceSampleIndex, I);
        TestEqual(TEXT("sensor retained"), One.Samples[I].Ray.SensorId, Base.SensorId);
        TestTrue(TEXT("repeat direction"), One.Samples[I].Ray.DirectionSensorLocal == Repeat.Samples[I].Ray.DirectionSensorLocal);
    }
    TestTrue(TEXT("initial"), FRGLSpacingAdaptive::BuildInitial(Base, S, Initial));
    TArray<FRGLSpacingObservation> Observations;
    for (const auto& Cell : Initial.Frontier)
    {
        FRGLSpacingObservation O; O.SampleIndex = Cell.SampleIndex;
        O.bHit = Observations.Num() == 0; O.EntityId = O.bHit ? 1 : INDEX_NONE; O.DistanceMeters = 5;
        Observations.Add(O);
    }
    TestTrue(TEXT("result refinement"), FRGLSpacingAdaptive::RefineFromResults(Base, S, Initial, Observations, Refined));
    TestTrue(TEXT("additional samples"), Refined.Samples.Num() > Initial.Samples.Num());
    Observations.Empty();
    TestFalse(TEXT("missing result rejected"), FRGLSpacingAdaptive::RefineFromResults(Base, S, Initial, Observations, Refined));
    S.MaxSupplementalSamples = 2;
    TestTrue(TEXT("capped build"), FRGLSpacingAdaptive::BuildOnePass(Base, S, One));
    TestEqual(TEXT("atomic cap"), One.Samples.Num(), 1);
    TestTrue(TEXT("cap reported"), One.bCapReached && One.bSpacingUnresolved);
    S.MaxSupplementalSamples = 1000;
    S.VerticalFullDegrees = 0;
    TestTrue(TEXT("horizontal only"), FRGLSpacingAdaptive::BuildOnePass(Base, S, One));
    TestTrue(TEXT("horizontal yields rays"), One.Samples.Num() > 1);
    for (const auto& Sample : One.Samples) TestEqual(TEXT("zero vertical displacement"), Sample.PlaneY, 0.0);
    S.HorizontalFullDegrees = 0;
    S.VerticalFullDegrees = 2;
    TestTrue(TEXT("vertical only"), FRGLSpacingAdaptive::BuildOnePass(Base, S, One));
    for (const auto& Sample : One.Samples) TestEqual(TEXT("zero horizontal displacement"), Sample.PlaneX, 0.0);
    S.HorizontalFullDegrees = -1;
    TestFalse(TEXT("invalid angle rejected"), FRGLSpacingAdaptive::BuildOnePass(Base, S, One));
    return true;
}
#endif
