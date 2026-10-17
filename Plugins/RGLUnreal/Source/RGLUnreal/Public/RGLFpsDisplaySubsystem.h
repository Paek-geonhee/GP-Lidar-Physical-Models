#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RGLFpsDisplaySubsystem.generated.h"

class URGLFpsWidget;

/** Accumulates frame deltas and produces a windowed average at a fixed interval. */
class RGLUNREAL_API FRGLFpsSampler
{
public:
    static constexpr float UpdateIntervalSeconds = 0.25f;

    bool Tick(float DeltaTime);
    void Reset();
    float GetAverageFps() const { return AverageFps; }

private:
    double AccumulatedSeconds = 0.0;
    int32 AccumulatedFrames = 0;
    float AverageFps = 0.0f;
};

/** Creates and updates the in-game average FPS overlay for Game and PIE worlds. */
UCLASS()
class RGLUNREAL_API URGLFpsDisplaySubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

    UFUNCTION(BlueprintPure, Category="RGL|Performance")
    float GetAverageFps() const { return Sampler.GetAverageFps(); }

    UFUNCTION(BlueprintPure, Category="RGL|Performance")
    float GetUpdateIntervalSeconds() const { return FRGLFpsSampler::UpdateIntervalSeconds; }

private:
    bool TryCreateWidget();

    UPROPERTY(Transient)
    TObjectPtr<URGLFpsWidget> FpsWidget = nullptr;

    FRGLFpsSampler Sampler;
};
