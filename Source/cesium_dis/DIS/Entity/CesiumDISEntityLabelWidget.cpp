#include "CesiumDISEntityLabelWidget.h"
#include "CesiumDISStyle.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"

UCesiumDISEntityLabelWidget::UCesiumDISEntityLabelWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
}

void UCesiumDISEntityLabelWidget::NativeConstruct()
{
    Super::NativeConstruct();
    RebuildWidgetTree();
}

void UCesiumDISEntityLabelWidget::RebuildWidgetTree()
{
    if (!WidgetTree)
    {
        WidgetTree = NewObject<UWidgetTree>(this, TEXT("LabelWidgetTree"));
    }

    // Build: UBorder > UTextBlock
    BackgroundBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BackgroundBorder"));
    BackgroundBorder->SetPadding(FMargin(LabelPaddingH, LabelPaddingV, LabelPaddingH, LabelPaddingV));
    BackgroundBorder->SetHorizontalAlignment(HAlign_Fill);
    BackgroundBorder->SetVerticalAlignment(VAlign_Fill);

    LabelTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("LabelTextBlock"));
    LabelTextBlock->SetColorAndOpacity(CesiumDISStyle::White); // updated by ApplyForceColor
    // Use mono font for tactical style
    LabelTextBlock->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 11, FName("Mono")));
    LabelTextBlock->SetJustification(ETextJustify::Center);
    LabelTextBlock->SetAutoWrapText(false);

    BackgroundBorder->AddChild(LabelTextBlock);
    WidgetTree->RootWidget = BackgroundBorder;

    // Apply initial state
    LabelTextBlock->SetText(FText::FromString(LabelText));
    ApplyForceColor();
}

void UCesiumDISEntityLabelWidget::SetLabelText(const FString& Text)
{
    LabelText = Text;
    if (LabelTextBlock)
    {
        LabelTextBlock->SetText(FText::FromString(Text));
    }
}

void UCesiumDISEntityLabelWidget::SetForceID(uint8 InForceID)
{
    ForceIDRaw = InForceID;
    ApplyForceColor();
}

void UCesiumDISEntityLabelWidget::ApplyForceColor()
{
    if (!BackgroundBorder || !LabelTextBlock)
    {
        return;
    }

    // Background: black semi-transparent (same for all factions)
    BackgroundBorder->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.65f));

    // Text: faction color (blue/red/yellow/white)
    LabelTextBlock->SetColorAndOpacity(CesiumDISStyle::GetForceTextColor(ForceIDRaw));
}

FVector2D UCesiumDISEntityLabelWidget::GetDesiredLabelSize() const
{
    // Measure text using the Slate font measure service for accurate pixel dimensions
    const FSlateFontInfo FontInfo = FCoreStyle::GetDefaultFontStyle("Mono", 11);

    FVector2D TextSize(60.0f, 14.0f); // fallback defaults

    if (FSlateApplication::IsInitialized())
    {
        TSharedPtr<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        if (FontMeasure.IsValid())
        {
            TextSize = FontMeasure->Measure(FText::FromString(LabelText), FontInfo);
        }
    }

    // Add border padding and clamp to reasonable bounds
    const float DesiredWidth = FMath::Clamp(TextSize.X + LabelPaddingH * 2.0f, 10.0f, 400.0f);
    const float DesiredHeight = FMath::Max(TextSize.Y + LabelPaddingV * 2.0f, 12.0f);

    return FVector2D(DesiredWidth, DesiredHeight);
}
