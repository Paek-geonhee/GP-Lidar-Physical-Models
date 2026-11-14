#pragma once

#include "CoreMinimal.h"
#include "RGLCaptureRuntime.h"
#include "RGLLidarReturnMode.h"
#include "RGLDivergence/MeshGuided/RGLMeshGuided.h"
#include <atomic>

RGLUNREAL_API TSharedPtr<std::atomic<uint64>,ESPMode::ThreadSafe> RGLSceneGeneration();

enum class ERGLDivergenceMethod : uint8 { NativeReference, MeshGuided, SpacingOnePass, SpacingResultGuided };
struct FRGLDivergenceSettings
{
    bool bEnabled=true;
    ERGLDivergenceMethod Method=ERGLDivergenceMethod::NativeReference;
    EMeshGuidedPath MeshPath=EMeshGuidedPath::Legacy;
    double HorizontalDegrees=0,VerticalDegrees=0,ReferenceRangeMeters=50,CellDiameterMeters=.1,RangeDiscontinuityMeters=.5;
    int32 MaxSupplementalSamples=57,MaxRefinementRounds=3;
    ERGLLidarReturnMode ReturnMode=ERGLLidarReturnMode::First;
    // Explicit comparison mode; raw actual intersection is always retained.
    bool bNativeCenterAxisOutput=false;
    bool bNativeReturnCompatibility=false;
};
struct FRGLDivergenceEntitySnapshot
{
    FTransform LocalToWorld=FTransform::Identity;
    FString MeshAssetPath;
    TSharedPtr<const FMeshGuidedMesh,ESPMode::ThreadSafe> Mesh;
};
struct FRGLDivergenceSceneSnapshot
{
    uint64 Generation=0;
    TSharedPtr<std::atomic<uint64>,ESPMode::ThreadSafe> LiveGeneration;
    TMap<int32,FRGLDivergenceEntitySnapshot> Entities;
    bool IsCurrent() const {return LiveGeneration.IsValid() && LiveGeneration->load()==Generation;}
};
struct FRGLDivergenceRay
{
    FRGLCaptureContext Capture;
    int32 LocalRayIndex=INDEX_NONE,SensorIndex=INDEX_NONE;
    rgl_mat3x4f Pose{};
    rgl_vec2f Range{};
    int32 RingId=0;
    FRGLDivergenceSettings Settings;
};
struct FRGLDivergenceSampleKey
{
    FGuid StableSensorId;
    int32 SensorId=INDEX_NONE,LocalRayIndex=INDEX_NONE,SampleIndex=0,Round=0,OriginalGlobalIndex=INDEX_NONE;
    uint64 CaptureSequence=0;
};
struct FRGLDivergenceHit
{
    FRGLDivergenceSampleKey Key;
    ERGLDivergenceMethod Method=ERGLDivergenceMethod::NativeReference;
    bool bDivergenceActive=false;
    const TCHAR* GetDivergenceFeaturePath() const {return bDivergenceActive?TEXT("sensor-cpu"):TEXT("zero");}
    bool bHit=false,bIntensityValid=false;
    rgl_vec3f ActualWorldMeters{},Normal{};
    float DistanceMeters=0,Intensity=0;
    int32 EntityId=INDEX_NONE;
    // Proposal provenance is distinct from the actual closest intersection.
    rgl_mat3x4f SubmittedPose{};
    FString TargetMeshAssetPath;
    uint64 TargetMeshGeneration=0;
    int32 TargetTriangleIndex=INDEX_NONE;
    FVector TargetWorldCm=FVector::ZeroVector;
    FVector2D SamplingPlaneMeters=FVector2D::ZeroVector;
};
struct FRGLDivergenceReturn
{
    FRGLDivergenceHit Candidate;
    rgl_vec3f OutputWorldMeters{};
    uint8 ReturnType=0;
    int32 ReturnOccurrence=0;
};
struct FRGLDivergenceExecution
{
    TArray<FRGLDivergenceHit> RawSamples; // includes misses, stable keys; never projected
    TArray<FRGLDivergenceReturn> Returns;
    TArray<rgl_mat3x4f> CenterPoses;
    int32 QueryCount=0,EmittedRays=0;
    bool bCapReached=false,bSpacingUnresolved=false;
    bool bTargetBudgetFilled=false; // does not prove additional triangles were truncated
    double TraceReadbackMs=0,SampleBuildMs=0,SelectionMs=0;
    double ValidateMs=0,ProbePrepareMs=0,ProbeIndexMs=0;
    double QueryInputMs=0,GraphPrepareMs=0,SubmitMs=0,WaitMs=0,FieldReadbackMs=0,MappingMs=0,GraphDestroyMs=0;
    // User-defined GPU service span: graph_run entry through final field copy, not kernel occupancy.
    double QueryGpuSpanMs=0,QueryCpuMs=0,ProbeGpuSpanMs=0,SupplementalGpuSpanMs=0;
    FMeshGuidedProfile MeshProfile;
    FString Error;
};
struct FRGLDivergenceNativeNoise
{
    bool bAngular=false;
    bool bDetailedTiming=false;
    float MeanRadians=0,HorizontalStdRadians=0,VerticalStdRadians=0;
    float DefaultIntensity=100,ReflectivityAlpha=.1f;
};
/** Caller holds RGLNativeMutex for the entire multi-query capture. No UObject reads. */
class RGLUNREAL_API FRGLDivergenceRuntime
{
public:
    /** Upper bound after settings validation; zero/off emits one, fixed native emits 58. */
    static int64 MaximumSampleCount(const TArray<FRGLDivergenceRay>& Rays);
    static bool Execute(const TArray<FRGLDivergenceRay>& Rays,const FRGLDivergenceSceneSnapshot& Scene,
        const FRGLDivergenceNativeNoise& Native,FRGLDivergenceExecution& Out);
    static bool Select(const TArray<FRGLDivergenceRay>& Rays,FRGLDivergenceExecution& Out);
    /** Origin-relative sensor-frame RGL metres. Caller retains signal and provenance. */
    static bool NativePostNoise(TArray<rgl_vec3f>& Positions,TArray<float>& Distances,
        const FRGLNoisePreprocessSettings& Hitpoint,const FRGLNoisePreprocessSettings& Distance,FString& Error);
};
