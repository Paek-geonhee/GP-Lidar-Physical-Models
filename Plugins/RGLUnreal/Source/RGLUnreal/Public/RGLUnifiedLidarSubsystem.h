#pragma once

#include "Async/Future.h"
#include "HAL/Event.h"
#include "Misc/QueuedThreadPool.h"
#include "CoreMinimal.h"
#include "RGLAPI.h"
#include "RGLUnifiedLidarSettings.h"
#include "RGLCaptureRuntime.h"
#include "RGLDivergenceRuntime.h"
#include "Subsystems/WorldSubsystem.h"
#include "RGLUnifiedLidarSubsystem.generated.h"

class URGLidarSensorComponent;

USTRUCT(BlueprintType)
struct RGLUNREAL_API FRGLUnifiedSensorRegistration
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) int32 SensorId = INDEX_NONE;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<URGLidarSensorComponent> Sensor = nullptr;
    UPROPERTY(BlueprintReadOnly) int32 FirstRayIndex = 0;
    UPROPERTY(BlueprintReadOnly) int32 RayCount = 0;
    UPROPERTY(BlueprintReadOnly) FString TopicName;
    UPROPERTY(BlueprintReadOnly) FString FrameId;
};

/** Owns the registry and the single RGL raytrace graph used by Unified sensors in one World. */
UCLASS()
class RGLUNREAL_API URGLUnifiedLidarSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    const FRGLDivergenceExecution& GetLastDivergenceExecution() const {return LastDivergence;}
    void ReloadSettings();
    void SetCaptureDiagnostics(bool Enabled);
    const TMap<int32,FRGLRuntimeCloud>& GetLastDiagnosticClouds() const {return LastClouds;}
    void CaptureNowForTest();
    bool PollCaptureCompletion() {return ConsumePendingScan(false);}
    bool bAutomaticCaptureScheduling=true;
    /** Coarse timing remains enabled; extra stage clocks are opt-in for profiling. */
    bool bDivergenceDetailedTiming=false;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

    bool RegisterSensor(URGLidarSensorComponent* Sensor);
    void UnregisterSensor(URGLidarSensorComponent* Sensor);


    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    bool IsUnifiedScanInProgress() const { return !PendingScans.IsEmpty(); }

    /** Admission on the Game Thread. A previous publication may still be in flight. */
    bool IsUnifiedCaptureBusy() const;

    /** Waits for the current worker capture. Primarily used during controlled shutdown and tests. */
    bool WaitForPendingScan() { return ConsumePendingScan(true); }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    int32 GetRegisteredSensorCount() const { return Registry.Num(); }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    double GetLastExecutionMilliseconds() const { return LastExecutionMilliseconds; }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    int32 GetLastTotalRayCount() const { return LastTotalRayCount; }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    int32 GetLastPublishedPointCount() const { return LastPublishedPointCount; }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    int32 GetDroppedAsyncScanCount() const { return DroppedAsyncScanCount; }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    int32 GetPerSensorPublisherCount() const;

    const TArray<FRGLUnifiedSensorRegistration>& GetRegistry() const { return Registry; }

private:
    struct FUnifiedPoint
    {
        rgl_vec3f Position{};
        float Intensity = 0.0f;
        float Distance=0;
        uint32 RayIndex=0;
    };

    struct FSensorWork
    {
        FRGLCaptureContext Context;
        TArray<FRGLAngularRayNoiseSample> Injected;
        int32 SensorId = INDEX_NONE;
        int32 FirstRayIndex = 0;
        int32 RayCount = 0;
        bool bWorldOutput=false;
        rgl_mat3x4f SensorInverse{},SensorBody{};
        FRGLNoisePreprocessSettings HitpointNoise,DistanceNoise;
        FRGLNoiseCaptureCache NoiseCache;
        TArray<FVector> RayOrigins; // immutable sensor-local UE cm, indexed by original local ray
        FString TopicName;
        FString FrameId;
    };

    struct FUnifiedWork
    {
        struct FConfig
        {
            bool bDetailedTiming=false,bDiagnostics=false;
            float Intensity=100,Alpha=.1f;
        } Config;
        double PrepareMs=0,SnapshotStartSeconds=0,SnapshotEndSeconds=0,AdmissionCheckSeconds=0;
        double AngularPrepareMs=0;
        bool bValid=true;
        TArray<int32> RayOwners; // original global RAY_IDX -> Work.Sensors index
        TArray<FSensorWork> Sensors;
        TArray<FRGLDivergenceRay> DivergenceRays;
        FRGLDivergenceSceneSnapshot SceneSnapshot;
        uint64 SceneTime = 0;
        int32 TotalRayCount = 0;
    };

    struct FUnifiedResult
    {
        TArray<FRGLCaptureContext> Contexts;
        FRGLCaptureTiming Timing;
        TMap<int32,FRGLRuntimeCloud> Clouds;
        bool bSucceeded = false;
        double ExecutionMilliseconds = 0.0;
        int32 TotalRayCount = 0;
        int32 PublishedPointCount = 0;
        TMap<int32, int32> HitCounts;
        FRGLDivergenceExecution Divergence;
    };

    struct FSensorPublisherGraph
    {
        rgl_node_t InputNode = nullptr;
        rgl_node_t FormatNode = nullptr;
        rgl_node_t PublisherNode = nullptr;
        rgl_node_t CompletionNode = nullptr;
    };

    struct FHarvestedFields
    {
        TArray<rgl_vec3f> Positions;
        TArray<uint32> RayIndices;
        TArray<float> Intensities, Distances;
    };
    struct FPublicationWork
    {
        FUnifiedWork::FConfig Config;
        TArray<FSensorWork> Sensors;
        TArray<int32> RayOwners;
        TArray<rgl_vec3f> NativeSnapshot, HitpointSnapshot;
        TArray<float> NativeDistances;
        uint64 SceneTime = 0;
        double SubmittedSeconds = 0;
    };
    struct FPublicationHandoff
    {
        TAtomic<double> ReleasedSeconds{0.0};
        TFuture<FUnifiedResult> Publication;
    };
    struct FPendingCapture
    {
        TSharedPtr<FPublicationHandoff, ESPMode::ThreadSafe> Handoff;
        TFuture<FUnifiedResult> Harvest;
    };
    bool EnsurePublicationWorker();
    FUnifiedWork PrepareUnifiedWork();
    FUnifiedResult ExecuteUnifiedWork(FUnifiedWork Work, FPublicationHandoff* Handoff);
    FUnifiedResult PublishHarvested(const FPublicationWork& Work, FUnifiedResult Result, const FHarvestedFields& Fields);
    void ApplyUnifiedResult(FUnifiedResult&& Result);
    bool ConsumePendingScan(bool bWait);
    bool PublishSensorBatch(const TArray<FSensorWork>& Sensors, const TArray<TArray<FUnifiedPoint>>& PointsBySensor,
        double* PublishServiceMs, int32& PublicationSubmissions, uint64 SceneStampNs);
    bool PrepareSensorPublisher(const FSensorWork& Entry, const TArray<FUnifiedPoint>& Points, FSensorPublisherGraph& Graph);
    bool UpdateSensorPublisherBatch(const TArray<int32>& SensorIds);
    void DestroySensorPublisherBatch();
    void DestroyPublisherGraph(FSensorPublisherGraph& Graph);
    void DestroyGraph();
    static bool CheckRGL(rgl_status_t Status, const TCHAR* Operation);

    TArray<FRGLUnifiedSensorRegistration> Registry;
    int32 NextSensorId = 1;
    float TimeUntilNextScan = 0.0f;
    double LastExecutionMilliseconds = 0.0;
    int32 LastTotalRayCount = 0;
    int32 LastPublishedPointCount = 0;
    int32 DroppedAsyncScanCount = 0;

    FHarvestedFields CaptureFields, PublicationFields;
    bool bCaptureDiagnostics=false;
    FRGLDivergenceExecution LastDivergence;
    TMap<int32,FRGLRuntimeCloud> LastClouds;
    TArray<FRGLCaptureContext> ScheduledRequests;
    bool bForceCapture=false;
    TArray<TArray<FUnifiedPoint>> PublishScratch;
    TMap<int32, FSensorPublisherGraph> PublisherGraphs;
    rgl_node_t SensorPublisherCompletion = nullptr;
    TArray<int32> AttachedSensorPublishers;
    TArray<FPendingCapture> PendingScans;
    TUniquePtr<FQueuedThreadPool> PublicationPool;
    FEventRef PublicationSlot;
    FCriticalSection PublicationTransfer;
    float ScanRateOverrideHz = 0.0f;
    bool bEnableNoise = true;
    float DefaultIntensity = 100.0f;
    float ReflectivityAlpha = 0.1f;
};
