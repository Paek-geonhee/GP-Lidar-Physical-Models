#include "RGLCaptureRuntime.h"
#include "RGLCoordinateConverter.h"
FCriticalSection& RGLNativeMutex(){static FCriticalSection Mutex;return Mutex;}
rgl_mat3x4f FRGLRuntimeRays::Pose(const FTransform& T)
{
    auto C=[](FVector V){return FVector(V.X,-V.Y,V.Z);};
    const auto X=C(T.TransformVectorNoScale(-FVector::YAxisVector));
    const auto Y=C(T.TransformVectorNoScale(FVector::ZAxisVector));
    const auto Z=C(T.TransformVectorNoScale(FVector::XAxisVector));
    const auto P=FRGLCoordinateConverter::Position(FVector3f(T.GetTranslation()));
    return {{{(float)X.X,(float)Y.X,(float)Z.X,P.value[0]},
             {(float)X.Y,(float)Y.Y,(float)Z.Y,P.value[1]},
             {(float)X.Z,(float)Y.Z,(float)Z.Z,P.value[2]}}};
}
bool FRGLRuntimeRays::Build(const TArray<FTransform>& Pattern,const FTransform& Body,
    const FRGLNoisePreprocessSettings& Settings,const FRGLCaptureContext& Context,
    TArray<rgl_mat3x4f>& Rays,TArray<FRGLAngularRayNoiseSample>* Samples)
{
    Rays.Reset(Pattern.Num());if(Samples){Samples->Reset(Pattern.Num());}
    const auto Cache=FRGLNoisePreprocessor::MakeCaptureCache(Context.ExperimentSeed,Context.StableSensorId,Context.Sequence);
    for(int32 R=0;R<Pattern.Num();++R)
    {
        FTransform Local=Pattern[R];FRGLAngularRayNoiseSample Sample;
        const FRGLAngularRayNoiseKey Key{Context.ExperimentSeed,Context.StableSensorId,Context.Sequence,R,0};
        if(!FRGLNoisePreprocessor::ApplyAngularRay(Local,Settings,Key,&Sample,&Cache)){return false;}
        Rays.Add(Pose(Local*Body));if(Samples){Samples->Add(Sample);}
    }
    return true;
}
