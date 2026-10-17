#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "RGLBlueprintLibrary.generated.h"

UCLASS()
class RGLUNREAL_API URGLBlueprintLibrary final : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category = "Robotec GPU Lidar")
    static bool IsRGLAvailable();

    UFUNCTION(BlueprintCallable, Category = "Robotec GPU Lidar")
    static bool GetRGLVersion(FString& OutVersion, FString& OutError);

    UFUNCTION(BlueprintPure, Category = "Robotec GPU Lidar")
    static FString GetRGLNativeLibraryPath();
};
