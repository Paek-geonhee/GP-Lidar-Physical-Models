#pragma once
#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "RGLAPI.h"
#include "RGLNoisePreprocessor.h"

/** Process-wide execution/update/destruction boundary for the default RGL scene. */
RGLUNREAL_API FCriticalSection& RGLNativeMutex();

struct FRGLCaptureContext
{
    int32 SensorId=INDEX_NONE;
    FGuid StableSensorId,WorldId;
    uint64 Sequence=0,ExperimentSeed=0;
    double RequestedSeconds=0;
    FString Path,Tag;
};
struct FRGLCaptureTiming
{
    double PrepareMs=0,QueueMs=0,ExecuteMs=0,SubmitMs=0,CompletionMs=0,ReadySeconds=0;
    double NativeWaitMs=0,ReadbackMs=0,PostprocessMs=0,PublishMs=0;
    double AngularPrepareMs=0,AngularPublishStartSeconds=0,AngularPublishEndSeconds=0;
    // Monotonic boundaries; full latency is ReadySeconds - Context.RequestedSeconds.
    double SnapshotStartSeconds=0,SnapshotEndSeconds=0,WorkerStartSeconds=0,NativeAcquiredSeconds=0;
    double HarvestEndSeconds=0,BusyReleasedSeconds=0,PublicationWorkerStartSeconds=0;
    double PublicationNativeAcquiredSeconds=0,ResultCollectedSeconds=0,AdmissionCheckSeconds=0;
    uint32 CaptureWorkerId=0,PublicationWorkerId=0;
    double GraphPrepareMs=0,QueryInputMs=0,QuerySubmitMs=0,QueryWaitMs=0,QueryReadbackMs=0,QueryMapMs=0,QueryDestroyMs=0;
    double DivergenceBuildMs=0,DivergenceSelectMs=0,NativePostNoiseMs=0;
    double DivergenceSceneClockMs=0,DivergenceResultPackMs=0,PublishLockWaitMs=0;
    // Wall-clock partitions, enabled by detailed timing. Native calls may execute CPU work internally.
    double QueryGpuSpanMs=0,QueryCpuMs=0;
    double PublishGpuSpanMs=0,PublishCpuMs=0;
    int32 QueryBatches=0,SubmittedRays=0;
    double MeshValidateMs=0,MeshBoundsMs=0,MeshTraverseMs=0,MeshSortMs=0,MeshClipMs=0,MeshEmitMs=0;
    int64 MeshVisitedNodes=0,MeshVisitedTriangles=0,MeshClippedTriangles=0,MeshNonemptyClips=0,MeshProposals=0;
    int32 Points=0;
    uint64 SceneStampNanoseconds=0;
    int32 PublicationSubmissions=0;
};
struct FRGLCaptureMetric
{
    FRGLCaptureContext Context;
    FRGLCaptureTiming Timing;
    FString Status;
};
struct FRGLCaptureCounts
{
    uint64 Requests=0,Accepted=0,Completed=0,Failed=0,BusyDropped=0;
};
struct FRGLRuntimeCloud
{
    FRGLCaptureContext Context;
    TArray<rgl_vec3f> WorldPoints;
    TArray<float> Distances;
    // Optional immutable diagnostic snapshots, never used to re-evaluate native signal.
    TArray<float> Intensities,NativeDistances;
    TArray<rgl_vec3f> NativeWorldPoints,HitpointWorldPoints;
    TArray<uint32> LocalRayIndices;
    TArray<rgl_mat3x4f> RayPoses;
    TArray<FRGLAngularRayNoiseSample> Injected;
    TArray<int32> DivergenceSampleIndices,ReturnOccurrences;
    TArray<uint8> ReturnTypes;
};
/** Shared, value-only construction used by both CPU adapters. UE cm in, RGL m out. */
struct RGLUNREAL_API FRGLRuntimeRays
{
    static rgl_mat3x4f Pose(const FTransform& UETransform);
    static bool Build(const TArray<FTransform>& Pattern,const FTransform& Body,
        const FRGLNoisePreprocessSettings& Settings,const FRGLCaptureContext& Context,
        TArray<rgl_mat3x4f>& Rays,TArray<FRGLAngularRayNoiseSample>* Samples=nullptr);
};
