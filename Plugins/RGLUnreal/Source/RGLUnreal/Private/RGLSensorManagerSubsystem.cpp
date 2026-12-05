#include "RGLSensorManagerSubsystem.h"
#include "RGLidarSensorComponent.h"
#include "HAL/PlatformTime.h"
void URGLSensorManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{Super::Initialize(Collection);WorldIdentity=FGuid::NewGuid();}
void URGLSensorManagerSubsystem::Deinitialize()
{Entries.Reset();Metrics.Reset();Super::Deinitialize();}
int32 URGLSensorManagerSubsystem::RegisterSensor(URGLidarSensorComponent* Sensor)
{
    check(IsInGameThread());if(!IsValid(Sensor) || Sensor->GetWorld()!=GetWorld()){return INDEX_NONE;}
    Sensor->EnsureStableSensorId();
    for(auto& Pair:Entries)
    {
        if(Pair.Value.Sensor==Sensor){return Pair.Key;}
        if(Pair.Value.Sensor.IsValid() && Pair.Value.Guid==Sensor->StableSensorId)
        {UE_LOG(LogTemp,Error,TEXT("RGL manager duplicate StableSensorId %s"),*Sensor->StableSensorId.ToString());return INDEX_NONE;}
    }
    const int32 Id=NextId++;FEntry& E=Entries.Add(Id);E.Sensor=Sensor;E.Guid=Sensor->StableSensorId;return Id;
}
void URGLSensorManagerSubsystem::UnregisterSensor(URGLidarSensorComponent* Sensor)
{check(IsInGameThread());for(auto& Pair:Entries){if(Pair.Value.Sensor==Sensor){Pair.Value.Sensor.Reset();return;}}}
FRGLCaptureContext URGLSensorManagerSubsystem::Request(URGLidarSensorComponent* Sensor,const FString& Path)
{
    check(IsInGameThread());FRGLCaptureContext C;C.SensorId=RegisterSensor(Sensor);
    if(FEntry* E=Entries.Find(C.SensorId))
    {
        checkf(E->Next<MAX_uint64,TEXT("RGL CaptureSequence exhausted"));
        C.StableSensorId=E->Guid;C.Sequence=E->Next++;C.ExperimentSeed=Sensor->ExperimentSeed;
        C.RequestedSeconds=FPlatformTime::Seconds();C.Path=Path;C.Tag=MeasurementTag;C.WorldId=WorldIdentity;++E->Counts.Requests;
    }
    return C;
}
void URGLSensorManagerSubsystem::Accept(const FRGLCaptureContext& C)
{check(IsInGameThread());if(auto* E=Entries.Find(C.SensorId)){++E->Counts.Accepted;}}
void URGLSensorManagerSubsystem::Finish(const FRGLCaptureContext& C,bool OK,const FRGLCaptureTiming& T)
{
    check(IsInGameThread());if(auto* E=Entries.Find(C.SensorId)){if(OK){++E->Counts.Completed;}else{++E->Counts.Failed;}}
    if(bRecordCaptures){Metrics.Add({C,T,OK?TEXT("completed"):TEXT("failed")});}
}
void URGLSensorManagerSubsystem::Drop(const FRGLCaptureContext& C, double AdmissionCheckSeconds)
{
    check(IsInGameThread());
    if (auto* E = Entries.Find(C.SensorId)) { ++E->Counts.BusyDropped; }
    if (bRecordCaptures)
    {
        FRGLCaptureTiming Timing;
        Timing.AdmissionCheckSeconds = AdmissionCheckSeconds;
        Metrics.Add({C, Timing, TEXT("busy_drop")});
    }
}
const FRGLCaptureCounts* URGLSensorManagerSubsystem::GetCounts(int32 Id) const
{const auto* E=Entries.Find(Id);return E?&E->Counts:nullptr;}
