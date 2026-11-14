#include "RGLDivergence/NativeReference/RGLNativeDivergenceReference.h"
#include "Misc/AutomationTest.h"
#include <cmath>

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
// Frozen pre-optimization arithmetic, independent of the new pattern builder.
// This oracle checks bit preservation, including float staging and FMA order.
void LegacySamples(const FRGLNativeReferencePose& P,double H,double V,TArray<FRGLNativeReferenceSample>& Out)
{
    Out.Reset();Out.Add({0,P.OriginMeters,P.AxisZ});if(H==0){return;}
    const float HalfH=static_cast<float>(FMath::DegreesToRadians(H))*.5f;
    const float HalfV=static_cast<float>(FMath::DegreesToRadians(V))*.5f;
    for(int32 L=0;L<3;++L)
    {
        const float Scale=1.f-static_cast<float>(L)/3.f;
        for(int32 I=0;I<19;++I)
        {
            const float Phi=static_cast<float>(I)*(2.f*static_cast<float>(PI)/19.f);
            const float A=(HalfH*Scale)*FMath::Cos(Phi),B=(HalfV*Scale)*FMath::Sin(Phi);
            const float X=FMath::Sin(A),Y=-FMath::Sin(B)*FMath::Cos(A),Z=FMath::Cos(B)*FMath::Cos(A);
            const auto C=[&](double AX,double AY,double AZ){return std::fma(static_cast<float>(AZ),Z,std::fma(static_cast<float>(AY),Y,static_cast<float>(AX)*X));};
            Out.Add({1+L*19+I,P.OriginMeters,FVector(C(P.AxisX.X,P.AxisY.X,P.AxisZ.X),C(P.AxisX.Y,P.AxisY.Y,P.AxisZ.Y),C(P.AxisX.Z,P.AxisY.Z,P.AxisZ.Z))});
        }
    }
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLNativeReferencePatternReuse,
    "RGL.Divergence.NativeReference.PatternReuse",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLNativeReferencePatternReuse::RunTest(const FString&)
{
    const double Angles[][2]={{0,0},{.05,.05},{.15,.15},{.5,.5},{6,3},{3,6},{170,120}};
    int32 Compared=0;
    for(const auto& A:Angles)
    {
        FRGLNativeReferencePattern Pattern;
        if(!TestTrue(TEXT("pattern built"),FRGLNativeDivergenceReference::BuildPattern(A[0],A[1],Pattern))){return false;}
        for(int32 I=0;I<12;++I)
        {
            const FQuat Rotation=FRotator(I*13.-60,I*29.-180,I*7.-30).Quaternion();
            FRGLNativeReferencePose P;P.OriginMeters=FVector(I*1.234-20,I*.321+2,1+I*.09);
            P.AxisX=Rotation.GetAxisX();P.AxisY=Rotation.GetAxisY();P.AxisZ=Rotation.GetAxisZ();
            TArray<FRGLNativeReferenceSample> Old,New;LegacySamples(P,A[0],A[1],Old);
            if(!TestTrue(TEXT("cached pattern accepts changed pose"),FRGLNativeDivergenceReference::BuildSamples(P,Pattern,New)) || !TestEqual(TEXT("sample count exact"),New.Num(),Old.Num())){return false;}
            for(int32 J=0;J<Old.Num();++J)
            {
                const auto& X=Old[J];const auto& Y=New[J];
                if(X.SampleIndex!=Y.SampleIndex || FMemory::Memcmp(&X.OriginMeters,&Y.OriginMeters,sizeof(FVector))!=0 || FMemory::Memcmp(&X.Direction,&Y.Direction,sizeof(FVector))!=0)
                {AddError(FString::Printf(TEXT("legacy bit mismatch angles %.17g/%.17g pose %d sample %d"),A[0],A[1],I,J));return false;}
                ++Compared;
            }
        }
    }
    TestEqual(TEXT("legacy samples compared"),Compared,4188);
    FRGLNativeReferencePattern Invalid;FRGLNativeReferencePose Pose;TArray<FRGLNativeReferenceSample> Out;
    TestFalse(TEXT("default pattern rejected"),FRGLNativeDivergenceReference::BuildSamples(Pose,Invalid,Out));
    TestFalse(TEXT("one zero angle rejected"),FRGLNativeDivergenceReference::BuildPattern(1,0,Invalid));
    TestEqual(TEXT("failed pattern invalidated"),Invalid.Num(),0);
    return true;
}
#endif
