#include "RGLFpsDisplaySubsystem.h"

#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "RGLFpsWidget.h"

bool FRGLFpsSampler::Tick(const float DeltaTime)
{
    AccumulatedSeconds += FMath::Max(0.0f, DeltaTime);
    ++AccumulatedFrames;
    if (AccumulatedSeconds < UpdateIntervalSeconds)
    {
        return false;
    }

    AverageFps = AccumulatedSeconds > 0.0 ?
        static_cast<float>(AccumulatedFrames / AccumulatedSeconds) : 0.0f;
    AccumulatedSeconds = 0.0;
    AccumulatedFrames = 0;
    return true;
}

void FRGLFpsSampler::Reset()
{
    AccumulatedSeconds = 0.0;
    AccumulatedFrames = 0;
    AverageFps = 0.0f;
}

bool URGLFpsDisplaySubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URGLFpsDisplaySubsystem::Deinitialize()
{
    if (FpsWidget != nullptr)
    {
        FpsWidget->RemoveFromParent();
        FpsWidget = nullptr;
    }
    Sampler.Reset();
    Super::Deinitialize();
}

void URGLFpsDisplaySubsystem::Tick(const float DeltaTime)
{
    TryCreateWidget();
    if (Sampler.Tick(DeltaTime) && FpsWidget != nullptr)
    {
        FpsWidget->SetAverageFps(Sampler.GetAverageFps());
    }
}

TStatId URGLFpsDisplaySubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(URGLFpsDisplaySubsystem, STATGROUP_Tickables);
}

bool URGLFpsDisplaySubsystem::TryCreateWidget()
{
    if (FpsWidget != nullptr)
    {
        return true;
    }
    UWorld* World = GetWorld();
    APlayerController* PlayerController = World != nullptr ? World->GetFirstPlayerController() : nullptr;
    if (PlayerController == nullptr || !PlayerController->IsLocalController())
    {
        return false;
    }

    FpsWidget = CreateWidget<URGLFpsWidget>(PlayerController, URGLFpsWidget::StaticClass());
    if (FpsWidget == nullptr)
    {
        return false;
    }
    FpsWidget->AddToViewport(10000);
    FpsWidget->SetPositionInViewport(FVector2D(20.0f, 20.0f), false);
    FpsWidget->SetAlignmentInViewport(FVector2D::ZeroVector);
    return true;
}
