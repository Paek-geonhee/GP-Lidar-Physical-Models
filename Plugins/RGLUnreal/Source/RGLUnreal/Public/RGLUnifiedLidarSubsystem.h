#pragma once

#include "Async/Future.h"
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
    void SetDivergencePreprocessor(bool Enabled,ERGLDivergenceMethod Method=ERGLDivergenceMethod::NativeReference,
        EMeshGuidedPath MeshPath=EMeshGuidedPath::Legacy);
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

    UFUNCTION(BlueprintCallable, Category="RGL|LiDAR|Unified")
    void SetSubsystemExecutionMode(ERGLUnifiedSubsystemExecutionMode NewMode);

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    ERGLUnifiedSubsystemExecutionMode GetSubsystemExecutionMode() const { return SubsystemExecutionMode; }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    ERGLUnifiedPublicationMode GetPublicationMode() const { return PublicationMode; }

    UFUNCTION(BlueprintCallable, Category="RGL|LiDAR|Unified")
    void SetPublicationMode(ERGLUnifiedPublicationMode NewMode);

    /** Rebuilds the Unified graph on the next capture with the selected return policy. */
    UFUNCTION(BlueprintCallable, Category="RGL|LiDAR|Unified")
    void SetReturnMode(ERGLLidarReturnMode NewMode);

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    ERGLLidarReturnMode GetReturnMode() const { return ReturnMode; }

    /** Single-topic Unified output is always expressed in the global map frame. */
    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    FString GetUnifiedFixedFrameId() const { return TEXT("map"); }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    bool IsUnifiedScanInProgress() const { return PendingScan.IsValid(); }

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
    int32 GetPerSensorPublisherCount() const { return PublisherGraphs.Num(); }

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
        int32 SensorId = INDEX_NONE;
        int32 FirstRayIndex = 0;
        int32 RayCount = 0;
        bool bWorldOutput=false;
        rgl_mat3x4f SensorInverse{},SensorBody{};
        FRGLNoisePreprocessSettings HitpointNoise;
        FString TopicName;
        FString FrameId;
    };

    struct FUnifiedWork
    {
        struct FConfig
        {
            bool bEnableNoise=false,bDiagnostics=false;
            bool bDivergenceCPU=false,bCenterAxisOutput=false,bDetailedTiming=false;
            ERGLDivergenceMethod DivergenceMethod=ERGLDivergenceMethod::NativeReference;
            float Mean=0,HStd=0,VStd=0,DMean=0,DBase=0,DRise=0,HDiv=0,VDiv=0,Intensity=100,Alpha=.1f;
            ERGLLidarReturnMode Return=ERGLLidarReturnMode::First;
            ERGLUnifiedPublicationMode Publication=ERGLUnifiedPublicationMode::SingleTopic;
            FString Topic;
        } Config;
        double PrepareMs=0,SnapshotStartSeconds=0,SnapshotEndSeconds=0;
        TArray<rgl_mat3x4f> Rays;
        TArray<int32> RingIds;
        TArray<rgl_vec2f> Ranges;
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

    FUnifiedWork PrepareUnifiedWork();
    FUnifiedResult ExecuteUnifiedWork(FUnifiedWork Work);
    void ApplyUnifiedResult(FUnifiedResult&& Result);
    bool ConsumePendingScan(bool bWait);
    bool PublishSensorResult(const FSensorWork& Entry, const TArray<FUnifiedPoint>& Points,double* GpuSpanMs=nullptr);
    bool PrepareSensorPublisher(const FSensorWork& Entry, const TArray<FUnifiedPoint>& Points, FSensorPublisherGraph& Graph,
        rgl_field_t CompletionField = RGL_FIELD_XYZ_VEC3_F32);
    bool PublishUnifiedResult(const TArray<FUnifiedPoint>& Points,const FString& Topic,double* GpuSpanMs=nullptr);
    void DestroyPublisherGraph(FSensorPublisherGraph& Graph);
    void DestroyGraph();
    static bool CheckRGL(rgl_status_t Status, const TCHAR* Operation);

    TArray<FRGLUnifiedSensorRegistration> Registry;
    float TimeUntilNextScan = 0.0f;
    double LastExecutionMilliseconds = 0.0;
    int32 LastTotalRayCount = 0;
    int32 LastPublishedPointCount = 0;
    int32 DroppedAsyncScanCount = 0;

    rgl_node_t RaysNode = nullptr;
    rgl_node_t RingNode = nullptr;
    rgl_node_t RangeNode = nullptr;
    rgl_node_t HorizontalAngularNoiseNode = nullptr;
    rgl_node_t VerticalAngularNoiseNode = nullptr;
    rgl_node_t RaytraceNode = nullptr;
    rgl_node_t CompactNode = nullptr;
    rgl_node_t DistanceNoiseNode = nullptr;
    rgl_node_t YieldNode = nullptr;
    TArray<rgl_vec3f> ResultPositions;
    TArray<uint32> ResultRayIndices;
    TArray<float> ResultIntensities;
    TArray<float> ResultDistances;
    rgl_node_t AllRayYieldNode=nullptr;
    bool bCaptureDiagnostics=false;
    bool bUseDivergencePreprocessor=false,bDivergenceNativeCenterAxisOutput=false;
    ERGLDivergenceMethod DivergenceMethod=ERGLDivergenceMethod::NativeReference;
    EMeshGuidedPath MeshGuidedPath=EMeshGuidedPath::Legacy;
    FRGLDivergenceExecution LastDivergence;
    TMap<int32,FRGLRuntimeCloud> LastClouds;
    TArray<FRGLCaptureContext> ScheduledRequests;
    bool bForceCapture=false;
    TMap<int32, FSensorPublisherGraph> PublisherGraphs;
    FSensorPublisherGraph UnifiedPublisherGraph;
    TFuture<FUnifiedResult> PendingScan;
    ERGLUnifiedSubsystemExecutionMode SubsystemExecutionMode = ERGLUnifiedSubsystemExecutionMode::Asynchronous;
    ERGLUnifiedPublicationMode PublicationMode = ERGLUnifiedPublicationMode::SingleTopic;
    FString UnifiedTopicName = TEXT("/rgl/unified/points");
    float ScanRateOverrideHz = 0.0f;
    bool bEnableNoise = true;
    float AngularNoiseMeanDegrees = 0.0f;
    float HorizontalAngularNoiseStdDevDegrees = 0.10f;
    float VerticalAngularNoiseStdDevDegrees = 0.10f;
    float DistanceNoiseMeanMeters = 0.0f;
    float DistanceNoiseStdDevBaseMeters = 0.03f;
    float DistanceNoiseStdDevRisePerMeter = 0.002f;
    float HorizontalBeamDivergenceDegrees = 0.5f;
    float VerticalBeamDivergenceDegrees = 0.5f;
    ERGLLidarReturnMode ReturnMode = ERGLLidarReturnMode::FirstLast;
    float DefaultIntensity = 100.0f;
    float ReflectivityAlpha = 0.1f;
};
