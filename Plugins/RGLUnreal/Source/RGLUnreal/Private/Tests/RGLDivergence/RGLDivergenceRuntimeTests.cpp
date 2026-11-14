#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "RGLDivergenceRuntime.h"
#include "RGLUnrealModule.h"
#include "Misc/ScopeLock.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLDivergenceNativePostZero,"RGL.Divergence.Main.NativePostZero",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLDivergenceNativePostZero::RunTest(const FString&)
{
    TArray<rgl_vec3f> Positions={{{0,0,0}}};TArray<float> Distances={0};
    FRGLNoisePreprocessSettings HP,D;HP.bEnabled=true;HP.HorizontalAngularStdDevDegrees=HP.VerticalAngularStdDevDegrees=1;D.bEnabled=true;D.DistanceMeanMeters=1;
    FString Error;
    TestTrue(TEXT("zero-origin/zero-range entry bypasses native work"),FRGLDivergenceRuntime::NativePostNoise(Positions,Distances,HP,D,Error));
    TestEqual(TEXT("zero distance preserved"),Distances[0],0.f);TestEqual(TEXT("zero XYZ preserved"),Positions[0].value[0],0.f);
    if(!TestTrue(TEXT("native runtime for mixed-entry validation"),FRGLUnrealModule::Get().EnsureNativeLibraryLoaded())){return false;}
    FScopeLock Lock(&RGLNativeMutex());HP.bEnabled=false;Positions.Add({{2,0,0}});Distances.Add(2);
    TestTrue(TEXT("mixed zero and active return applies native deterministic distance to active entry"),FRGLDivergenceRuntime::NativePostNoise(Positions,Distances,HP,D,Error));
    TestEqual(TEXT("zero slot remains in its original position"),Distances[0],0.f);
    TestEqual(TEXT("active range is corrected"),Distances[1],3.f);TestEqual(TEXT("active XYZ is synchronized"),Positions[1].value[0],3.f);
    D.DistanceMeanMeters=-2;Positions[1]={{2,0,0}};Distances[1]=2;
    TestTrue(TEXT("newly corrected zero is delivered"),FRGLDivergenceRuntime::NativePostNoise(Positions,Distances,HP,D,Error));
    TestEqual(TEXT("corrected zero distance is not discarded"),Distances[1],0.f);TestEqual(TEXT("corrected zero XYZ is retained"),Positions[1].value[0],0.f);
    D.DistanceMeanMeters=-3;Positions[1]={{2,0,0}};Distances[1]=2;
    TestTrue(TEXT("negative native correction succeeds"),FRGLDivergenceRuntime::NativePostNoise(Positions,Distances,HP,D,Error));
    TestEqual(TEXT("signed negative distance is not clamped"),Distances[1],-1.f);TestEqual(TEXT("negative XYZ remains synchronized"),Positions[1].value[0],-1.f);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLDivergenceSampleBudget,"RGL.Divergence.Main.SampleBudget",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLDivergenceSampleBudget::RunTest(const FString&)
{
    TArray<FRGLDivergenceRay> Rays;Rays.SetNum(36000);
    for(auto& Ray:Rays){Ray.Settings.MaxSupplementalSamples=4096;}
    TestEqual(TEXT("large zero pattern uses one real sample per original, regardless of unused cap"),FRGLDivergenceRuntime::MaximumSampleCount(Rays),int64(36000));
    for(auto& Ray:Rays){Ray.Settings.HorizontalDegrees=Ray.Settings.VerticalDegrees=.1;}
    TestEqual(TEXT("native fixed layout remains 58 even with a larger allowed cap"),FRGLDivergenceRuntime::MaximumSampleCount(Rays),int64(36000)*58);
    Rays.SetNum(2);Rays[0].Settings.Method=ERGLDivergenceMethod::SpacingOnePass;Rays[0].Settings.MaxSupplementalSamples=7;Rays[1].Settings.bEnabled=false;
    TestEqual(TEXT("variable cap counts supplemental samples plus center; disabled neighbor counts once"),FRGLDivergenceRuntime::MaximumSampleCount(Rays),int64(9));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLDivergenceSidecarContract,"RGL.Divergence.Main.SidecarContract",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLDivergenceSidecarContract::RunTest(const FString&)
{
    TArray<FRGLDivergenceRay> Rays;FRGLDivergenceRay B;B.Capture.StableSensorId=FGuid(1,2,3,4);B.Capture.SensorId=7;B.Capture.Sequence=8;B.LocalRayIndex=0;
    B.Settings.Method=ERGLDivergenceMethod::MeshGuided;B.Settings.HorizontalDegrees=B.Settings.VerticalDegrees=.1;B.Settings.ReturnMode=ERGLLidarReturnMode::FirstLast;B.Settings.bNativeCenterAxisOutput=true;Rays.Add(B);
    FRGLDivergenceExecution Result;Result.CenterPoses.Add({{{1,0,0,0},{0,1,0,0},{0,0,1,0}}});
    auto Add=[&](int32 Sample,float Distance,FVector Position,bool Hit=true)
    {FRGLDivergenceHit H;H.Key={B.Capture.StableSensorId,7,0,Sample,0,0,8};H.Method=B.Settings.Method;H.bDivergenceActive=true;H.bHit=Hit;H.bIntensityValid=Hit;H.DistanceMeters=Distance;H.Intensity=10;H.ActualWorldMeters={{(float)Position.X,(float)Position.Y,(float)Position.Z}};Result.RawSamples.Add(H);};
    Add(0,0,FVector::ZeroVector,false);Add(1,10,FVector(1,0,9.94987437));Add(2,5,FVector(1,0,4.89897949));
    TestTrue(TEXT("variable-size real-candidate contract uses original key, not compact position"),FRGLDivergenceRuntime::Select(Rays,Result));
    TestEqual(TEXT("two policy slots"),Result.Returns.Num(),2);
    if(Result.Returns.Num()==2)
    {
        TestEqual(TEXT("FIRST selects minimum actual candidate range"),Result.Returns[0].Candidate.Key.SampleIndex,2);
        TestEqual(TEXT("LAST selects maximum actual candidate range"),Result.Returns[1].Candidate.Key.SampleIndex,1);
        TestEqual(TEXT("projection preserves raw actual X"),Result.Returns[0].Candidate.ActualWorldMeters.value[0],1.f);
        TestEqual(TEXT("native-style projection uses center Z axis"),Result.Returns[0].OutputWorldMeters.value[0],0.f);
    }
    Result.RawSamples[0].bDivergenceActive=false;
    TestFalse(TEXT("mixed applied feature path fails the capture"),FRGLDivergenceRuntime::Select(Rays,Result));
    Result.RawSamples[0].bDivergenceActive=true;
    Result.RawSamples[2].Key.CaptureSequence=999;
    TestFalse(TEXT("stale/mixed capture identity fails"),FRGLDivergenceRuntime::Select(Rays,Result));
    // No partially selected result may survive an identity failure.
    TestEqual(TEXT("failed capture returns empty"),Result.Returns.Num(),0);
    Result.RawSamples[2].Key.CaptureSequence=8;Result.RawSamples[2].Key.SampleIndex=1;
    TestFalse(TEXT("duplicate sample identity fails"),FRGLDivergenceRuntime::Select(Rays,Result));
    Result.RawSamples[2].Key.SampleIndex=2;Rays[0].Settings.Method=ERGLDivergenceMethod::NativeReference;Rays[0].Settings.HorizontalDegrees=Rays[0].Settings.VerticalDegrees=.1;
    for(auto& H:Result.RawSamples){H.Method=ERGLDivergenceMethod::NativeReference;}
    TestFalse(TEXT("partial native 58-slot group fails"),FRGLDivergenceRuntime::Select(Rays,Result));
    TestTrue(TEXT("completeness, not another error, rejected the partial group"),Result.Error.Contains(TEXT("incomplete native")));
    Rays[0].Settings.Method=ERGLDivergenceMethod::MeshGuided;Result.RawSamples.SetNum(2);Rays[0].Settings.ReturnMode=ERGLLidarReturnMode::FirstSecond;
    for(auto& H:Result.RawSamples){H.Method=ERGLDivergenceMethod::MeshGuided;}
    TestTrue(TEXT("single real candidate supports operational first"),FRGLDivergenceRuntime::Select(Rays,Result));
    TestEqual(TEXT("operational second is not fabricated"),Result.Returns.Num(),1);
    Rays[0].Settings.bNativeReturnCompatibility=true;
    TestTrue(TEXT("explicit native compatibility permits duplicate slots"),FRGLDivergenceRuntime::Select(Rays,Result));
    TestEqual(TEXT("native compatibility preserves source duplicate"),Result.Returns.Num(),2);
    auto Live=RGLSceneGeneration();FRGLDivergenceSceneSnapshot Snapshot;Snapshot.LiveGeneration=Live;Snapshot.Generation=Live->load()+1;
    FRGLDivergenceNativeNoise Native;FRGLDivergenceExecution Failed;
    TestFalse(TEXT("stale Scene rejected before native API call"),FRGLDivergenceRuntime::Execute(Rays,Snapshot,Native,Failed));
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLDivergenceOriginalKeyContract,"RGL.Divergence.Main.OriginalKeyContract",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLDivergenceOriginalKeyContract::RunTest(const FString&)
{
    auto Live = RGLSceneGeneration();
    FRGLDivergenceSceneSnapshot Scene; Scene.LiveGeneration = Live; Scene.Generation = Live->load();
    FRGLDivergenceRay Base; Base.Capture.StableSensorId = FGuid(1,2,3,4); Base.Capture.SensorId = 7;
    Base.Capture.Sequence = MAX_uint64; Base.LocalRayIndex = 0; Base.Range = {{0,100}};
    TArray<FRGLDivergenceRay> Rays = {Base, Base};
    FRGLDivergenceNativeNoise Native; FRGLDivergenceExecution Out;
    auto Expect = [&](const TCHAR* Message, const TCHAR* Error)
    {
        TestFalse(Message, FRGLDivergenceRuntime::Execute(Rays, Scene, Native, Out));
        TestEqual(Message, Out.Error, FString(Error));
        TestEqual(TEXT("failure exposes no selected returns"), Out.Returns.Num(), 0);
    };
    // Reject before any native call. A settings sentinel proves unique keys advanced past identity validation.
    Rays[1].Range.value[1] = 0;
    Expect(TEXT("same stable identity is duplicate"), TEXT("invalid/duplicate original RayKey"));
    Rays[1].Capture.SensorId = 8;
    Expect(TEXT("management id cannot hide a duplicate"), TEXT("invalid/duplicate original RayKey"));
    Rays[1].LocalRayIndex = MAX_int32;
    Expect(TEXT("different local ray is unique"), TEXT("invalid divergence settings/range"));
    Rays[1].LocalRayIndex = 0; Rays[1].Capture.Sequence = 0;
    Expect(TEXT("all 64 capture bits participate"), TEXT("invalid divergence settings/range"));
    Rays[1].Capture.Sequence = MAX_uint64; Rays[1].Capture.StableSensorId.D++;
    Expect(TEXT("all guid components participate"), TEXT("invalid divergence settings/range"));
    Rays[1].Capture.StableSensorId = FGuid();
    Expect(TEXT("invalid stable guid rejected"), TEXT("invalid/duplicate original RayKey"));
    Rays[1] = Base; Rays[1].LocalRayIndex = -1;
    Expect(TEXT("negative local ray rejected"), TEXT("invalid/duplicate original RayKey"));
    Rays[1] = Base; Rays[1].Capture.SensorId = -1;
    Expect(TEXT("negative management id rejected"), TEXT("invalid/duplicate original RayKey"));
    return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLDivergenceFirstSelectionContract,"RGL.Divergence.Main.FirstSelectionContract",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLDivergenceFirstSelectionContract::RunTest(const FString&)
{
    FRGLDivergenceRay B; B.Capture.StableSensorId=FGuid(1,2,3,4); B.Capture.SensorId=7; B.Capture.Sequence=8; B.LocalRayIndex=0;
    B.Settings.Method=ERGLDivergenceMethod::MeshGuided; B.Settings.HorizontalDegrees=B.Settings.VerticalDegrees=.15;
    B.Settings.ReturnMode=ERGLLidarReturnMode::First; B.Settings.bNativeCenterAxisOutput=true;
    TArray<FRGLDivergenceRay> Rays={B}; FRGLDivergenceExecution Out;
    Out.CenterPoses.Add({{{1,0,0,1},{0,1,0,2},{0,0,1,3}}});
    auto Add=[&](int32 Sample,bool bHit,float Distance,float Intensity)
    {
        FRGLDivergenceHit H; H.Key={B.Capture.StableSensorId,7,0,Sample,0,0,8};
        H.Method=B.Settings.Method; H.bDivergenceActive=true; H.bHit=bHit; H.bIntensityValid=bHit;
        H.DistanceMeters=Distance; H.Intensity=Intensity; H.ActualWorldMeters={{9,8,7}}; Out.RawSamples.Add(H);
    };
    Add(7,true,5,100); Add(0,false,0,0); Add(2,true,5,10); Add(9,true,8,1000);
    TestTrue(TEXT("FIRST accepts shuffled sparse sample group"),FRGLDivergenceRuntime::Select(Rays,Out));
    TestEqual(TEXT("one first return"),Out.Returns.Num(),1);
    if (!Out.Returns.IsEmpty())
    {
        TestEqual(TEXT("equal range uses lower sample id, independent of intensity"),Out.Returns[0].Candidate.Key.SampleIndex,2);
        TestEqual(TEXT("FIRST type"),Out.Returns[0].ReturnType,uint8(RGL_RETURN_TYPE_FIRST));
        TestEqual(TEXT("policy slot remains zero"),Out.Returns[0].ReturnOccurrence,0);
        TestEqual(TEXT("raw actual coordinate preserved"),Out.Returns[0].Candidate.ActualWorldMeters.value[0],9.f);
        TestEqual(TEXT("optional center projection preserved"),Out.Returns[0].OutputWorldMeters.value[2],8.f);
    }
    Out.RawSamples[3].bIntensityValid=false;
    TestFalse(TEXT("unselected candidate still requires valid intensity"),FRGLDivergenceRuntime::Select(Rays,Out));
    TestEqual(TEXT("invalid score clears selected returns"),Out.Returns.Num(),0);
    Out.RawSamples[3].bIntensityValid=true; Out.RawSamples[3].DistanceMeters=std::numeric_limits<float>::infinity();
    TestFalse(TEXT("unselected infinite range rejected"),FRGLDivergenceRuntime::Select(Rays,Out));
    Out.RawSamples[3].DistanceMeters=8; Out.RawSamples[3].Key.SampleIndex=2;
    TestFalse(TEXT("duplicate samples still rejected"),FRGLDivergenceRuntime::Select(Rays,Out));
    Out.RawSamples[3].Key.SampleIndex=9; Out.RawSamples[1].Key.SampleIndex=1;
    TestFalse(TEXT("missing center still rejected"),FRGLDivergenceRuntime::Select(Rays,Out));
    Out.RawSamples[1].Key.SampleIndex=0;
    for (auto& H : Out.RawSamples) {H.bHit=false; H.bIntensityValid=false;}
    TestTrue(TEXT("all misses complete successfully"),FRGLDivergenceRuntime::Select(Rays,Out));
    TestEqual(TEXT("all misses emit nothing"),Out.Returns.Num(),0);
    return !HasAnyErrors();
}
#endif
