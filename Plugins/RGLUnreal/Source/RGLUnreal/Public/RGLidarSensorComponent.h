#pragma once

#include "Async/Future.h"
#include "Components/SceneComponent.h"
#include "RGLAPI.h"
#include "RGLLidarReturnMode.h"
#include "RGLCaptureRuntime.h"
#include "RGLidarSensorComponent.generated.h"

UENUM(BlueprintType)
enum class ERGLSensorExecutionMode : uint8
{
    Synchronous UMETA(DisplayName="Synchronous"),
    Asynchronous UMETA(DisplayName="Asynchronous"),
    Unified UMETA(DisplayName="Unified")
};

UENUM(BlueprintType)
enum class ERGLSensorPublicationState : uint8
{
    NotRun,
    InProgress,
    Confirmed,
    Unverified
};

/**
 * GPU LiDAR sensor backed by RGL's default scene.
 * Attach to an otherwise empty Actor; the component transform is the sensor pose.
 */
UCLASS(ClassGroup=(RGL), meta=(BlueprintSpawnableComponent), BlueprintType)
class RGLUNREAL_API URGLidarSensorComponent : public USceneComponent
{
    GENERATED_BODY()

public:
    URGLidarSensorComponent();
    virtual void OnComponentCreated() override;
    virtual void PostLoad() override;
    virtual void PostDuplicate(EDuplicateMode::Type DuplicateMode) override;
    void EnsureStableSensorId();

    UPROPERTY(EditAnywhere, Category="RGL|LiDAR|Identity") FGuid StableSensorId;
    UPROPERTY(EditAnywhere, Category="RGL|LiDAR|Noise") uint64 ExperimentSeed=104729;
    UFUNCTION(BlueprintCallable, Category="RGL|LiDAR|Execution") void SetExecutionMode(ERGLSensorExecutionMode Mode);
    int32 GetManagedSensorId() const {return ManagedSensorId;}
    /** Sensor-local post-hit angular settings; distinct from emitted-ray angular noise. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Hitpoint Noise") bool bEnableAngularHitpointNoise=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Hitpoint Noise") float HitpointAngularMeanDegrees=0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Hitpoint Noise", meta=(ClampMin="0.0")) float HorizontalHitpointStdDevDegrees=0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Hitpoint Noise", meta=(ClampMin="0.0")) float VerticalHitpointStdDevDegrees=0;
    void BuildRuntimePattern(TArray<FTransform>& Pattern) const;
    const TArray<FTransform>& GetCapturePattern() const {return RuntimePattern;}
    bool bCaptureDiagnostics=false;
    UPROPERTY(EditAnywhere, Category="RGL|LiDAR|ROS2") bool bPublishWorldCoordinates=false;
    bool bAutomaticCaptureScheduling=true;
    const FRGLRuntimeCloud& GetLastDiagnosticCloud() const {return LastCloud;}

    /** Horizontal field of view centered on the sensor forward axis. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Scan Pattern", meta=(ClampMin="0.1", ClampMax="360.0"))
    float HorizontalFieldOfViewDegrees = 360.0f;

    /** Horizontal angular step. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Scan Pattern", meta=(ClampMin="0.1", ClampMax="360.0"))
    float HorizontalResolutionDegrees = 1.0f;

    /** Elevation angles in degrees. The default is one horizontal 360-degree ring. */
    /** Vertical field of view centered on the sensor forward axis. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Scan Pattern", meta=(ClampMin="0.1", ClampMax="180.0"))
    float VerticalFieldOfViewDegrees = 180.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Scan Pattern", meta=(ClampMin="0.1", ClampMax="360.0"))
    float VerticalResolutionDegrees = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR", meta=(ClampMin="0.0"))
    float MinimumRangeMeters = 0.1f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR", meta=(ClampMin="0.01"))
    float MaximumRangeMeters = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR", meta=(ClampMin="0.1"))
    float ScanRateHz = 10.0f;

    /** Apply Gaussian angular and distance noise to approximate a physical sensor. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real")
    bool bEnableNoise = true;

    /** Mean angular error applied to every ray, in degrees. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Noise")
    float AngularNoiseMeanDegrees = 0.0f;

    /** Horizontal (azimuth) angular standard deviation, in degrees. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Noise", meta=(ClampMin="0.0"))
    float HorizontalAngularNoiseStdDevDegrees = 0.10f;

    /** Vertical (elevation) angular standard deviation, in degrees. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Noise", meta=(ClampMin="0.0"))
    float VerticalAngularNoiseStdDevDegrees = 0.10f;

    /** Constant distance bias, in meters. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Noise")
    float DistanceNoiseMeanMeters = 0.0f;

    /** Distance noise standard deviation at the sensor origin, in meters. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Noise", meta=(ClampMin="0.0"))
    float DistanceNoiseStdDevBaseMeters = 0.03f;

    /** Additional distance standard deviation per meter of measured range. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Noise", meta=(ClampMin="0.0"))
    float DistanceNoiseStdDevRisePerMeter = 0.002f;

    /** Horizontal laser beam divergence, in degrees. Zero disables divergence. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Optics", meta=(ClampMin="0.0"))
    float HorizontalBeamDivergenceDegrees = 0.5f;

    /** Vertical laser beam divergence, in degrees. Zero disables divergence. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Optics", meta=(ClampMin="0.0"))
    float VerticalBeamDivergenceDegrees = 0.5f;

    /** Selects which reflection candidate(s) each ray emits. Dual modes require non-zero beam divergence. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Optics")
    ERGLLidarReturnMode ReturnMode = ERGLLidarReturnMode::FirstLast;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Divergence") bool bEnableDivergence=true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Divergence", meta=(ClampMin="0")) int32 DivergenceMaxSupplementalSamples=57;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Divergence", meta=(ClampMin="0",ClampMax="24")) int32 DivergenceMaxRefinementRounds=3;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Divergence", meta=(ClampMin="0.0001")) float DivergenceReferenceRangeMeters=50;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Divergence", meta=(ClampMin="0.0001")) float DivergenceCellDiameterMeters=.1f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Divergence", meta=(ClampMin="0.0")) float DivergenceRangeDiscontinuityMeters=.5f;

    /** Intensity assigned when a hit entity has no RGL intensity texture. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Intensity", meta=(ClampMin="0.0"))
    float DefaultIntensity = 100.0f;

    /** Constant used by RGL when calculating hit-point reflectivity. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Sim To Real|Intensity", meta=(ClampMin="0.0"))
    float ReflectivityAlpha = 0.1f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|ROS2")
    FString TopicName = TEXT("/rgl/lidar/points");

    /** Prefix TopicName with the owning actor's unique runtime name. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|ROS2")
    bool bUseOwnerActorNameAsNamespace = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|ROS2")
    FString FrameId = TEXT("lidar");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR")
    bool bAutoStart = true;

    /**
     * Synchronous performs and waits for the complete graph on the Game Thread.
     * Asynchronous snapshots Game Thread state and performs graph execution, result
     * collection, and native ROS 2 publication completion on a worker thread.
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RGL|LiDAR|Execution")
    ERGLSensorExecutionMode ExecutionMode = ERGLSensorExecutionMode::Synchronous;

    UFUNCTION(BlueprintCallable, Category="RGL|LiDAR")
    bool StartSensor();

    UFUNCTION(BlueprintCallable, Category="RGL|LiDAR")
    void StopSensor();

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR")
    bool IsSensorRunning() const { return bSensorRunning; }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR")
    int32 GetRayCount() const { return RayCount; }

    /** Fully resolved ROS 2 topic used by the currently built sensor graph. */
    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|ROS2")
    FString GetResolvedTopicName() const { return ResolvedTopicName; }

    /** Builds the effective scan angles shared by individual and Unified execution. */
    void BuildHorizontalAnglesDegrees(TArray<float>& OutAngles) const;
    void BuildVerticalAnglesDegrees(TArray<float>& OutAngles) const;

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Execution")
    ERGLSensorPublicationState GetLastPublicationState() const { return LastPublicationState; }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Execution")
    int32 GetLastCompletedPointCount() const { return LastCompletedPointCount; }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Execution")
    double GetLastGameThreadScanMilliseconds() const { return LastGameThreadScanMilliseconds; }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Execution")
    double GetLastWorkerScanMilliseconds() const { return LastWorkerScanMilliseconds; }

    /** Number of scheduled asynchronous captures discarded because the previous capture was still active. */
    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Execution")
    int32 GetDroppedAsyncScanCount() const { return DroppedAsyncScanCount; }

    UFUNCTION(BlueprintPure, Category="RGL|LiDAR|Unified")
    int32 GetLastUnifiedPointCount() const { return LastUnifiedPointCount; }

    void HandleUnifiedScanResult(int32 PointCount) { LastUnifiedPointCount = PointCount; }

    /** Blocks the caller until this sensor's pending worker scan completes. Intended for shutdown and tests. */
    bool WaitForPendingScan();
    bool PollCaptureCompletion() {return ConsumeAsyncScan(false);}

#if WITH_DEV_AUTOMATION_TESTS
    bool RunSingleScanForAutomationTest() { return RunScan(); }
    bool WaitForAsyncScanForAutomationTest() { return WaitForPendingScan(); }
#endif

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

private:
    struct FScanSnapshot
    {
        FRGLCaptureContext Context;
        TArray<rgl_mat3x4f> Rays;
        double PrepareMs=0;
        rgl_mat3x4f SensorTransform;
        rgl_mat3x4f SensorInverse;
        uint64 SceneTimeNanoseconds = 0;
    };

    struct FScanResult
    {
        FRGLCaptureContext Context;
        FRGLCaptureTiming Timing;
        FRGLRuntimeCloud Cloud;
        bool bSucceeded = false;
        int32 PointCount = 0;
        double WorkerMilliseconds = 0.0;
        TArray<uint8> ResultBuffer;
    };

    bool BuildGraph();
    bool RunScan();
    FScanSnapshot CaptureScanSnapshot(const FRGLCaptureContext& Context) const;
    FScanResult ExecuteScan(const FScanSnapshot& Snapshot);
    bool ConsumeAsyncScan(bool bWait);
    void ApplyScanResult(FScanResult&& Result);
    void DestroyGraph();
    FString ResolveTopicName() const;
    static bool CheckRGL(rgl_status_t Status, const TCHAR* Operation);

    rgl_node_t RaysNode = nullptr;
    rgl_node_t RingNode = nullptr;
    rgl_node_t RangeNode = nullptr;
    rgl_node_t HorizontalAngularNoiseNode = nullptr;
    rgl_node_t VerticalAngularNoiseNode = nullptr;
    rgl_node_t RayTransformNode = nullptr;
    rgl_node_t RaytraceNode = nullptr;
    rgl_node_t CompactNode = nullptr;
    rgl_node_t DistanceNoiseNode = nullptr;
    rgl_node_t PointTransformNode = nullptr;
    rgl_node_t FormatNode = nullptr;
    rgl_node_t PublisherNode = nullptr;
    rgl_node_t CompletionYieldNode = nullptr;
    rgl_node_t DiagnosticYieldNode=nullptr,AllRayYieldNode=nullptr;
    int32 ManagedSensorId=INDEX_NONE;
    bool bGraphDiagnostics=false;
    ERGLSensorExecutionMode RunningExecutionMode=ERGLSensorExecutionMode::Synchronous;
    TArray<FTransform> RuntimePattern;
    TArray<rgl_mat3x4f> NativeLocalRays;
    FRGLRuntimeCloud LastCloud;

    float TimeUntilNextScan = 0.0f;
    int32 RayCount = 0;
    bool bSensorRunning = false;
    FString ResolvedTopicName;
    TArray<uint8> ProfilingResultBuffer;
    ERGLSensorPublicationState LastPublicationState = ERGLSensorPublicationState::NotRun;
    int32 LastCompletedPointCount = 0;
    double LastGameThreadScanMilliseconds = 0.0;
    double LastWorkerScanMilliseconds = 0.0;
    int32 DroppedAsyncScanCount = 0;
    int32 LastUnifiedPointCount = 0;
    TFuture<FScanResult> PendingScan;
};
