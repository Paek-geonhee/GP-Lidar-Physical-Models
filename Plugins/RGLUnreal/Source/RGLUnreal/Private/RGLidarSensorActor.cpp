#include "RGLidarSensorActor.h"

#include "RGLidarSensorComponent.h"

ARGLidarSensorActor::ARGLidarSensorActor()
{
    PrimaryActorTick.bCanEverTick = false;
    LidarSensor = CreateDefaultSubobject<URGLidarSensorComponent>(TEXT("LidarSensor"));
    SetRootComponent(LidarSensor);
}

