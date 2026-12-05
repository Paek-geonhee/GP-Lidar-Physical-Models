#pragma once

#include "CoreMinimal.h"
#include "RGLCaptureRuntime.h"
#include "RGLLidarReturnMode.h"
#include "RGLDivergence/MeshGuided/RGLMeshGuided.h"
#include <atomic>

RGLUNREAL_API TSharedPtr<std::atomic<uint64>,ESPMode::ThreadSafe> RGLSceneGeneration();

struct FRGLDivergenceSettings
{
    bool bEnabled=true;
    double HorizontalDegrees=0,VerticalDegrees=0;
    int32 MaxSupplementalSamples=1;
    ERGLLidarReturnMode ReturnMode=ERGLLidarReturnMode::First;
};
struct FRGLDivergenceEntitySnapshot
{
    FTransform LocalToWorld=FTransform::Identity;
    FString MeshAssetPath;
    TSharedPtr<const FMeshGuidedMesh,ESPMode::ThreadSafe> Mesh;
    FBox WorldBounds=FBox(ForceInit);
    uint64 AppliedPoseRevision = 0;
};
class FRGLBeamWorldCache;
struct FRGLDivergenceSceneSnapshot
{
    uint64 Generation=0;
    TSharedPtr<std::atomic<uint64>,ESPMode::ThreadSafe> LiveGeneration;
    TMap<int32,FRGLDivergenceEntitySnapshot> Entities;
    TSharedPtr<FRGLBeamWorldCache,ESPMode::ThreadSafe> WorldCache;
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
    bool bDivergenceActive=false;
    const TCHAR* GetDivergenceFeaturePath() const {return bDivergenceActive?TEXT("sensor-cpu"):TEXT("zero");}
    bool bHit=false,bIntensityValid=false;
    bool bMirroredSurface=false; // The native world-space winding reverses under a reflected entity transform.
    rgl_vec3f ActualWorldMeters{},Normal{};
    float DistanceMeters=0,Intensity=0;
    int32 EntityId=INDEX_NONE;
    // Proposal provenance is distinct from the actual closest intersection.
    rgl_mat3x4f SubmittedPose{};
    FString TargetMeshAssetPath;
    uint64 TargetMeshGeneration=0;
    int32 TargetTriangleIndex=INDEX_NONE;
    FVector TargetWorldCm=FVector::ZeroVector;
    int32 TargetEntityId=INDEX_NONE, TargetSurfaceIndex=INDEX_NONE;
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
    int32 QueryCount=0,EmittedRays=0;
    double TraceReadbackMs=0,SampleBuildMs=0,SelectionMs=0;
    double QueryInputMs=0,GraphPrepareMs=0,SubmitMs=0,WaitMs=0,FieldReadbackMs=0,MappingMs=0,GraphDestroyMs=0;
    // User-defined GPU service span: graph_run entry through final field copy, not kernel occupancy.
    double QueryGpuSpanMs=0,QueryCpuMs=0;
    FMeshGuidedProfile MeshProfile;
    FString Error;
};
struct FRGLBeamQueryOptions
{
    bool bDetailedTiming=false;
    uint64 SubmitSceneStampNs=0;
    float DefaultIntensity=100,ReflectivityAlpha=.1f;
};
/** Caller holds RGLNativeMutex for the entire multi-query capture. No UObject reads. */
class RGLUNREAL_API FRGLDivergenceRuntime
{
public:
    static bool Execute(const TArray<FRGLDivergenceRay>& Rays,const FRGLDivergenceSceneSnapshot& Scene,
        const FRGLBeamQueryOptions& Native,FRGLDivergenceExecution& Out);
};
