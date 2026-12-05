#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "RGLNoisePreprocessor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Async/Async.h"
#include <limits>

namespace RGLHitCalculation
{
FRGLHitNoiseKey Key()
{
    FRGLHitNoiseKey K;
    K.ExperimentSeed = 104729;
    K.StableSensorId = FGuid(0x10203040, 0x50607080, 0x90abcdef, 0xfedcba09);
    K.CaptureSequence = 17; K.LocalRayIndex = 23;
    return K;
}
FRGLPhysicalHit Hit(double Range = 20)
{
    FRGLPhysicalHit H;
    H.bIsHit = true; H.OriginSensorLocal = FVector(123, -456, 78);
    H.DirectionSensorLocal = FVector(2, -1, 3).GetSafeNormal();
    H.PositionSensorLocal = H.OriginSensorLocal + H.DirectionSensorLocal * (100 * Range);
    H.DistanceMeters = static_cast<float>(Range);
    H.SensorId = 9; H.CaptureSequence = 17; H.LocalRayIndex = 23; H.Intensity = 42;
    return H;
}
bool Same(const FRGLPhysicalHit& A, const FRGLPhysicalHit& B)
{
    return A.bIsHit == B.bIsHit && A.OriginSensorLocal.Equals(B.OriginSensorLocal, 0) &&
        A.PositionSensorLocal.Equals(B.PositionSensorLocal, 0) && A.DirectionSensorLocal.Equals(B.DirectionSensorLocal, 0) &&
        A.DistanceMeters == B.DistanceMeters && A.Intensity == B.Intensity && A.SensorId == B.SensorId &&
        A.LocalRayIndex == B.LocalRayIndex && A.CaptureSequence == B.CaptureSequence && A.DivergenceSampleIndex == B.DivergenceSampleIndex;
}
// Component equations independently check reflection and Y -> X order.
FVector Rotate(FVector P, double H, double V)
{
    P.Y = -P.Y;
    FVector Y(FMath::Cos(H)*P.X + FMath::Sin(H)*P.Z, P.Y, -FMath::Sin(H)*P.X + FMath::Cos(H)*P.Z);
    return FVector(Y.X, -(FMath::Cos(V)*Y.Y-FMath::Sin(V)*Y.Z), FMath::Sin(V)*Y.Y+FMath::Cos(V)*Y.Z);
}
struct Moments
{
    double Sum = 0, Squares = 0;
    void Add(double Z) { Sum += Z; Squares += Z*Z; }
    double Mean() const { return Sum/10000; }
    double Std() const { return FMath::Sqrt((Squares-Sum*Sum/10000)/9999); }
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLHitCalculationContract, "RGL.Noise.HitCalculation.Contract",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLHitCalculationContract::RunTest(const FString&)
{
    using namespace RGLHitCalculation;
    FRGLNoisePreprocessSettings S;
    S.HorizontalAngularStdDevDegrees = 1; S.VerticalAngularStdDevDegrees = 1;
    S.DistanceStdDevBaseMeters = .1f;
    const auto K = Key(); const auto Original = Hit();
    auto A = Original, D = Original;
    FRGLAngularHitpointNoiseSample AS; FRGLDistanceNoiseSample DS;
    TestTrue(TEXT("Angular valid"), FRGLNoisePreprocessor::ApplyAngularHitpoint(A, S, K, &AS));
    TestTrue(TEXT("Distance valid"), FRGLNoisePreprocessor::ApplyDistance(D, S, K, &DS));
    TestTrue(TEXT("Frozen LE v1 hitpoint H vector"), FMath::Abs(FMath::RadiansToDegrees(AS.HorizontalRadians)+1.6663543367717792)<1.e-13);
    TestTrue(TEXT("Frozen LE v1 hitpoint V vector"), FMath::Abs(FMath::RadiansToDegrees(AS.VerticalRadians)-.24101542152407138)<1.e-13);
    TestTrue(TEXT("Frozen LE v1 distance vector"), FMath::Abs(DS.StandardNormal-.44721495300697117)<1.e-13);
    TestTrue(TEXT("Independent axis/order/origin equation"), A.PositionSensorLocal.Equals(Original.OriginSensorLocal +
        Rotate(Original.PositionSensorLocal-Original.OriginSensorLocal, AS.HorizontalRadians, AS.VerticalRadians), 1.e-10));
    for (int32 AxisCase=0; AxisCase<3; ++AxisCase)
    {
        FRGLNoisePreprocessSettings AxisSettings;
        AxisSettings.HorizontalAngularStdDevDegrees=AxisCase==0 ? 1 : 0;
        AxisSettings.VerticalAngularStdDevDegrees=AxisCase==1 ? 1 : 0;
        AxisSettings.AngularMeanDegrees=AxisCase==2 ? 190 : 0;
        auto H=Original; FRGLAngularHitpointNoiseSample Sample;
        TestTrue(TEXT("Single axis or mean-only accepted"),FRGLNoisePreprocessor::ApplyAngularHitpoint(H,AxisSettings,K,&Sample));
        if(AxisCase==0) TestTrue(TEXT("Horizontal only has exact zero vertical draw"),Sample.VerticalRadians==0);
        if(AxisCase==1) TestTrue(TEXT("Vertical only has exact zero horizontal draw"),Sample.HorizontalRadians==0);
        if(AxisCase==2) TestTrue(TEXT("Mean-only rotation is not clamped"),FMath::Abs(Sample.HorizontalRadians-FMath::DegreesToRadians(190.0))<1.e-14 && Sample.HorizontalRadians==Sample.VerticalRadians);
        TestTrue(TEXT("Axis and mean-only geometry"),H.PositionSensorLocal.Equals(Original.OriginSensorLocal+
            Rotate(Original.PositionSensorLocal-Original.OriginSensorLocal,Sample.HorizontalRadians,Sample.VerticalRadians),1.e-10));
    }
    for (int32 Field=0; Field<10; ++Field)
    {
        auto Changed=K;
        switch(Field)
        {
        case 0: Changed.ExperimentSeed ^= 0x100000000ull; break;
        case 1: Changed.StableSensorId.A ^= 1; break;
        case 2: Changed.StableSensorId.B ^= 1; break;
        case 3: Changed.StableSensorId.C ^= 1; break;
        case 4: Changed.StableSensorId.D ^= 1; break;
        case 5: Changed.CaptureSequence ^= 0x100000000ull; break;
        case 6: ++Changed.LocalRayIndex; break;
        case 7: ++Changed.DivergenceSampleIndex; break;
        case 8: ++Changed.ReturnOccurrence; break;
        case 9: ++Changed.ExperimentSeed; break;
        }
        auto AH=Original, DH=Original;
        FRGLAngularHitpointNoiseSample AX; FRGLDistanceNoiseSample DX;
        TestTrue(TEXT("Changed angular key accepted"), FRGLNoisePreprocessor::ApplyAngularHitpoint(AH,S,Changed,&AX));
        TestTrue(TEXT("Changed distance key accepted"), FRGLNoisePreprocessor::ApplyDistance(DH,S,Changed,&DX));
        TestTrue(TEXT("Every key component changes both angular axes"), AX.HorizontalRadians!=AS.HorizontalRadians && AX.VerticalRadians!=AS.VerticalRadians);
        TestTrue(TEXT("Every key component changes distance stream"), DX.StandardNormal!=DS.StandardNormal);
    }
    auto Worker=Async(EAsyncExecution::ThreadPool,[Original,S,K]() mutable {
        auto Copy=Original; FRGLNoisePreprocessor::ApplyAngularHitpoint(Copy,S,K); FRGLNoisePreprocessor::ApplyDistance(Copy,S,K); return Copy;
    });
    auto Combined=A;
    TestTrue(TEXT("Combined accepted"), FRGLNoisePreprocessor::ApplyDistance(Combined,S,K));
    TestTrue(TEXT("Value-only worker exact replay"), Same(Combined,Worker.Get()));
    TestTrue(TEXT("Distance preserves angular-hitpoint direction"), Combined.DirectionSensorLocal.Equals(A.DirectionSensorLocal,1.e-12));
    for (double Bias : {-1.0, -.5, .25})
    {
        auto H=Hit(.5); FRGLNoisePreprocessSettings MeanOnly; MeanOnly.DistanceMeanMeters=Bias;
        TestTrue(TEXT("Deterministic bias accepted"), FRGLNoisePreprocessor::ApplyDistance(H,MeanOnly,K));
        TestTrue(TEXT("Negative, zero, positive signed distance kept"), FMath::Abs(H.DistanceMeters-(.5+Bias))<1.e-7);
        TestTrue(TEXT("Signed geometry"), H.PositionSensorLocal.Equals(H.OriginSensorLocal+H.DirectionSensorLocal*(100*(.5+Bias)),1.e-10));
    }
    for (int32 Model=0; Model<2; ++Model)
    {
        auto Apply=[Model](FRGLPhysicalHit& H,const FRGLNoisePreprocessSettings& Settings,const FRGLHitNoiseKey& Id) {
            return Model==0 ? FRGLNoisePreprocessor::ApplyAngularHitpoint(H,Settings,Id) : FRGLNoisePreprocessor::ApplyDistance(H,Settings,Id);
        };
        auto Zero=Hit(0); const auto Before=Zero;
        TestTrue(TEXT("Zero range exact bypass even without a usable key"), Apply(Zero,S,FRGLHitNoiseKey()));
        TestTrue(TEXT("Zero range preserved"), Same(Zero,Before));
        auto Disabled=S; Disabled.bEnabled=false; auto Identity=Original;
        TestTrue(TEXT("Disabled accepts"),Apply(Identity,Disabled,FRGLHitNoiseKey()));
        TestTrue(TEXT("Disabled exact identity"),Same(Identity,Original));
        for (int32 Invalid=0;Invalid<8;++Invalid)
        {
            auto H=Original; auto Bad=S; auto Id=K;
            switch(Invalid) {
            case 0: Id.StableSensorId=FGuid(); break;
            case 1: Id.LocalRayIndex=-1; break;
            case 2: Id.DivergenceSampleIndex=-1; break;
            case 3: Id.ReturnOccurrence=-1; break;
            case 4: H.DistanceMeters=-1; break;
            case 5: H.PositionSensorLocal=H.OriginSensorLocal; break;
            case 6: Bad.AngularMeanDegrees=Bad.DistanceMeanMeters=std::numeric_limits<float>::quiet_NaN(); break;
            case 7: Bad.HorizontalAngularStdDevDegrees=Bad.DistanceStdDevBaseMeters=-1; break;
            }
            const auto BeforeBad=H;
            TestFalse(TEXT("Invalid active input rejected"),Apply(H,Bad,Id));
            TestTrue(TEXT("Rejected input preserved"),Same(H,BeforeBad));
        }
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLHitCalculationDistribution, "RGL.Noise.HitCalculation.Distribution",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLHitCalculationDistribution::RunTest(const FString&)
{
    using namespace RGLHitCalculation;
    FString Directory;
    FParse::Value(FCommandLine::Get(),TEXT("RGLNoiseRaw="),Directory);
    if (Directory.IsEmpty()) { Directory=FPaths::ProjectSavedDir()/TEXT("HitCalculation")/FDateTime::UtcNow().ToString(TEXT("%Y%m%dT%H%M%S")); }
    IFileManager::Get().MakeDirectory(*Directory,true);
    TUniquePtr<FArchive> Raw(IFileManager::Get().CreateFileWriter(*(Directory/TEXT("hit-calculation-raw.csv")),FILEWRITE_NoReplaceExisting));
    if (!TestTrue(TEXT("Create new raw, never overwrite"),Raw.IsValid())) return false;
    auto Write=[&Raw](const FString& Text) { FTCHARToUTF8 U(*Text); Raw->Serialize((void*)U.Get(),U.Length()); };
    Write(TEXT("repeat,seed,sensor,guid,capture,ray,input_m,h_rad,v_rad,slot0_sample,slot1_sample,z0,z1,d0_m,d1_m,x0_cm,y0_cm,z0_cm,x1_cm,y1_cm,z1_cm\n"));
    FString Summary=TEXT("repeat,seed,sensor,range_m,axis,n,normalized_mean,normalized_std,pair_r,negative_count\n");
    const uint64 Seeds[]={104729,130363,155921};
    double MaxGeometryError=0;
    for(int32 Repeat=0;Repeat<3;++Repeat)
    for(int32 Sensor=0;Sensor<4;++Sensor)
    for(int32 Bin=0;Bin<2;++Bin)
    {
        const double Range=Bin==0 ? .02 : 50;
        FRGLNoisePreprocessSettings S;
        S.AngularMeanDegrees=.015f*(Sensor-2); S.HorizontalAngularStdDevDegrees=.05f+.01f*Sensor; S.VerticalAngularStdDevDegrees=.08f+.02f*Sensor;
        S.DistanceMeanMeters=.01f*(Sensor-2); S.DistanceStdDevBaseMeters=.03f+.01f*Sensor; S.DistanceStdDevRisePerMeter=.002f;
        auto K=Key(); K.ExperimentSeed=Seeds[Repeat]; K.StableSensorId.A+=Sensor; K.CaptureSequence=17+Bin;
        Moments Stats[4]; double Cross=0; int32 Negative[2]={}; FString Chunk;
        for(int32 Ray=0;Ray<10000;++Ray)
        {
            K.LocalRayIndex=Ray;
            auto H=Hit(Range); H.SensorId=Sensor; H.LocalRayIndex=Ray; H.CaptureSequence=K.CaptureSequence;
            FRGLAngularHitpointNoiseSample A;
            if(!FRGLNoisePreprocessor::ApplyAngularHitpoint(H,S,K,&A)) { AddError(TEXT("Valid angular statistical input rejected")); return false; }
            Stats[0].Add((FMath::RadiansToDegrees(A.HorizontalRadians)-S.AngularMeanDegrees)/S.HorizontalAngularStdDevDegrees);
            Stats[1].Add((FMath::RadiansToDegrees(A.VerticalRadians)-S.AngularMeanDegrees)/S.VerticalAngularStdDevDegrees);
            double Z[2]; FRGLPhysicalHit Outputs[2];
            for(int32 Slot=0;Slot<2;++Slot)
            {
                auto Id=K; Id.ReturnOccurrence=Slot; Id.DivergenceSampleIndex=Slot;
                Outputs[Slot]=H; Outputs[Slot].DivergenceSampleIndex=Slot;
                const double InputRange=(H.PositionSensorLocal-H.OriginSensorLocal).Length()*.01;
                if(!FRGLNoisePreprocessor::ApplyDistance(Outputs[Slot],S,Id)) { AddError(TEXT("Valid distance statistical input rejected")); return false; }
                Z[Slot]=(Outputs[Slot].DistanceMeters-InputRange-S.DistanceMeanMeters)/(S.DistanceStdDevBaseMeters+S.DistanceStdDevRisePerMeter*InputRange);
                Stats[2+Slot].Add(Z[Slot]); Negative[Slot]+=Outputs[Slot].DistanceMeters<0;
                MaxGeometryError=FMath::Max(MaxGeometryError, (Outputs[Slot].PositionSensorLocal-H.OriginSensorLocal-H.DirectionSensorLocal*(100*Outputs[Slot].DistanceMeters)).Length()*.01);
            }
            Cross+=Z[0]*Z[1];
            Chunk+=FString::Printf(TEXT("%d,%llu,%d,%s,%llu,%d,%.17g,%.17g,%.17g,0,1,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g\n"),Repeat,K.ExperimentSeed,Sensor,
                *K.StableSensorId.ToString(EGuidFormats::Digits),K.CaptureSequence,Ray,Range,A.HorizontalRadians,A.VerticalRadians,Z[0],Z[1],
                Outputs[0].DistanceMeters,Outputs[1].DistanceMeters,Outputs[0].PositionSensorLocal.X,Outputs[0].PositionSensorLocal.Y,Outputs[0].PositionSensorLocal.Z,
                Outputs[1].PositionSensorLocal.X,Outputs[1].PositionSensorLocal.Y,Outputs[1].PositionSensorLocal.Z);
            if(Ray%256==255) { Write(Chunk); Chunk.Reset(); }
        }
        Write(Chunk);
        const double R=(Cross-Stats[2].Sum*Stats[3].Sum/10000)/(9999*Stats[2].Std()*Stats[3].Std());
        TestTrue(TEXT("Protocol 7.6 return-pair abs(r)<=.05"),FMath::IsFinite(R)&&FMath::Abs(R)<=.05);
        for(int32 Axis=0;Axis<4;++Axis)
        {
            TestTrue(TEXT("Protocol 7.3 normalized mean <=.05"),FMath::Abs(Stats[Axis].Mean())<=.05);
            TestTrue(TEXT("Protocol 7.2 normalized std within 5%"),FMath::Abs(Stats[Axis].Std()-1)<=.05);
            Summary+=FString::Printf(TEXT("%d,%llu,%d,%.17g,%d,10000,%.17g,%.17g,%.17g,%d\n"),Repeat,Seeds[Repeat],Sensor,Range,Axis,Stats[Axis].Mean(),Stats[Axis].Std(),R,Axis>=2?Negative[Axis-2]:0);
        }
    }
    Raw->Close();
    TestTrue(TEXT("Combined geometry error <=1e-5m (float distance boundary)"),MaxGeometryError<1.e-5);
    TestTrue(TEXT("Summary saved"),FFileHelper::SaveStringToFile(Summary,*(Directory/TEXT("hit-calculation-summary.csv"))));
    AddInfo(FString::Printf(TEXT("4 sensors x 2 ranges x 3 fixed seeds x 10000 unique rays; 2 angular axes, 2 return slots; max geometry error %.12g m; pure snapshots only, no native/async claim"),MaxGeometryError));
    return !HasAnyErrors();
}
#endif
