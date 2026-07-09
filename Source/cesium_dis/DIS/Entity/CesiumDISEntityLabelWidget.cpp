#include "CesiumDISEntityLabelWidget.h"
#include "CesiumDISStyle.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"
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
    BackgroundBorder->Background.DrawAs = ESlateBrushDrawType::NoDrawType; // ponytail: text-only label, no background
    BackgroundBorder->Background.Margin = FMargin(0.0f);

    LabelTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("LabelTextBlock"));
    LabelTextBlock->SetColorAndOpacity(CesiumDISStyle::White); // updated by ApplyForceColor
    // Use mono font for tactical style
    LabelTextBlock->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 12, FName("Bold")));
    LabelTextBlock->SetJustification(ETextJustify::Center);
    LabelTextBlock->SetAutoWrapText(false);
    LabelTextBlock->SetShadowOffset(FVector2D(2.0f, 2.0f));
    LabelTextBlock->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.9f));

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

    // Text: faction color (blue/red/yellow/white)
    LabelTextBlock->SetColorAndOpacity(CesiumDISStyle::GetForceTextColor(ForceIDRaw));
}

FVector2D UCesiumDISEntityLabelWidget::GetDesiredLabelSize() const
{
    // Measure text using the Slate font measure service for accurate pixel dimensions
    const FSlateFontInfo FontInfo = FCoreStyle::GetDefaultFontStyle("Bold", 12);

    FVector2D TextSize(60.0f, 14.0f); // fallback defaults

    if (FSlateApplication::IsInitialized())
    {
        TSharedPtr<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        if (FontMeasure.IsValid())
        {
            TextSize = FontMeasure->Measure(FStringView(*LabelText), FontInfo);
        }
    }

    // Add border padding and clamp to reasonable bounds
    const float DesiredWidth = FMath::Clamp(TextSize.X + LabelPaddingH * 2.0f, 10.0f, 400.0f);
    const float DesiredHeight = FMath::Max(TextSize.Y + LabelPaddingV * 2.0f, 12.0f);

    return FVector2D(DesiredWidth, DesiredHeight);
}
