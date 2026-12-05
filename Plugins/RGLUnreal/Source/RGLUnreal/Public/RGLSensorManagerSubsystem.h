#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RGLCaptureRuntime.h"
#include "RGLSensorManagerSubsystem.generated.h"
class URGLidarSensorComponent;

/** World-owned identity and request history. All methods run on the Game Thread. */
UCLASS()
class RGLUNREAL_API URGLSensorManagerSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    int32 RegisterSensor(URGLidarSensorComponent* Sensor);
    void UnregisterSensor(URGLidarSensorComponent* Sensor);
    FRGLCaptureContext Request(URGLidarSensorComponent* Sensor,const FString& Path);
    void Accept(const FRGLCaptureContext& Context);
    void Finish(const FRGLCaptureContext& Context,bool Succeeded,const FRGLCaptureTiming& Timing);
    void Drop(const FRGLCaptureContext& Context, double AdmissionCheckSeconds=0);
    const FRGLCaptureCounts* GetCounts(int32 Id) const;
    const TArray<FRGLCaptureMetric>& GetMetrics() const {return Metrics;}
    FGuid GetWorldIdentity() const {return WorldIdentity;}
    bool bRecordCaptures=false;
    FString MeasurementTag;
private:
    struct FEntry {TWeakObjectPtr<URGLidarSensorComponent> Sensor;FGuid Guid;uint64 Next=0;FRGLCaptureCounts Counts;};
    TMap<int32,FEntry> Entries;
    TArray<FRGLCaptureMetric> Metrics;
    int32 NextId=1;
    FGuid WorldIdentity;
};
