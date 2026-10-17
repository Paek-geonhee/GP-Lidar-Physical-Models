#pragma once

#include "GameFramework/Actor.h"
#include "RGLidarSensorActor.generated.h"

class URGLidarSensorComponent;

/** Convenience actor with no visual geometry; its root is an RGL LiDAR sensor component. */
UCLASS(BlueprintType)
class RGLUNREAL_API ARGLidarSensorActor : public AActor
{
    GENERATED_BODY()

public:
    ARGLidarSensorActor();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="RGL|LiDAR")
    TObjectPtr<URGLidarSensorComponent> LidarSensor;
};

