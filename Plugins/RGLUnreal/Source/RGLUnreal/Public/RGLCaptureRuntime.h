#pragma once
#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "RGLAPI.h"
#include "RGLPhysicalFeatureTypes.h"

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
    // Monotonic boundaries; full latency is ReadySeconds - Context.RequestedSeconds.
    double SnapshotStartSeconds=0,SnapshotEndSeconds=0,WorkerStartSeconds=0,NativeAcquiredSeconds=0;
    double GraphPrepareMs=0,QueryInputMs=0,QuerySubmitMs=0,QueryWaitMs=0,QueryReadbackMs=0,QueryMapMs=0,QueryDestroyMs=0;
    double DivergenceBuildMs=0,DivergenceSelectMs=0,NativePostNoiseMs=0;
    double DivergenceValidateMs=0,DivergenceProbePrepareMs=0,DivergenceProbeIndexMs=0;
    double DivergenceSceneClockMs=0,DivergenceResultPackMs=0,PublishLockWaitMs=0;
    // Wall-clock partitions, enabled by detailed timing. Native calls may execute CPU work internally.
    double QueryGpuSpanMs=0,QueryCpuMs=0,ProbeGpuSpanMs=0,SupplementalGpuSpanMs=0;
    double PublishGpuSpanMs=0,PublishCpuMs=0;
    int32 QueryBatches=0,SubmittedRays=0;
    double MeshValidateMs=0,MeshBoundsMs=0,MeshTraverseMs=0,MeshSortMs=0,MeshClipMs=0,MeshEmitMs=0;
    int64 MeshVisitedNodes=0,MeshVisitedTriangles=0,MeshClippedTriangles=0,MeshNonemptyClips=0,MeshProposals=0;
    int32 Points=0;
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
    TArray<int32> DivergenceSampleIndices,ReturnOccurrences;
    TArray<uint8> ReturnTypes;
};
/** Shared, value-only construction used by both CPU adapters. UE cm in, RGL m out. */
struct RGLUNREAL_API FRGLRuntimeRays
{
    static rgl_mat3x4f Pose(const FTransform& UETransform);
};
