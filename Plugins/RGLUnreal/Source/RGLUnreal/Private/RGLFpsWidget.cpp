#include "RGLFpsWidget.h"

#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

TSharedRef<SWidget> URGLFpsWidget::RebuildWidget()
{
    return SNew(SBorder)
        .Padding(FMargin(10.0f, 6.0f))
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.72f))
        [
            SAssignNew(FpsTextBlock, STextBlock)
            .Text(FText::FromString(TEXT("Average FPS: --")))
            .ColorAndOpacity(FLinearColor(0.2f, 1.0f, 0.35f, 1.0f))
            .Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
        ];
}

void URGLFpsWidget::SetAverageFps(const float AverageFps)
{
    if (FpsTextBlock.IsValid())
    {
        FpsTextBlock->SetText(FText::FromString(
            FString::Printf(TEXT("Average FPS: %.1f"), AverageFps)));
    }
}

void URGLFpsWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
    Super::ReleaseSlateResources(bReleaseChildren);
    FpsTextBlock.Reset();
}
