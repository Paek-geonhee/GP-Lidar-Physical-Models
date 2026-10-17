#pragma once

#include "Blueprint/UserWidget.h"
#include "RGLFpsWidget.generated.h"

class STextBlock;

/** Minimal always-on-top overlay displaying the latest 0.25-second average FPS. */
UCLASS()
class RGLUNREAL_API URGLFpsWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetAverageFps(float AverageFps);

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void ReleaseSlateResources(bool bReleaseChildren) override;

private:
    TSharedPtr<STextBlock> FpsTextBlock;
};
