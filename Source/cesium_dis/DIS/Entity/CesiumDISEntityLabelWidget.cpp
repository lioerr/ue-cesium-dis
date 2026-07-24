#include "CesiumDISEntityLabelWidget.h"
#include "CesiumDISStyle.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"

UCesiumDISEntityLabelWidget::UCesiumDISEntityLabelWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

TSharedRef<SWidget> UCesiumDISEntityLabelWidget::RebuildWidget()
{
	// Build UMG tree BEFORE Super so the first Slate pass already has RootWidget.
	// Building only in NativeConstruct is too late and leaves a blank widget until reconstruct
	// (e.g. after a Focus visibility toggle).
	EnsureWidgetTree();
	return Super::RebuildWidget();
}

void UCesiumDISEntityLabelWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureWidgetTree();
	if (LabelTextBlock)
	{
		LabelTextBlock->SetText(FText::FromString(LabelText));
	}
	ApplyForceColor();
}

void UCesiumDISEntityLabelWidget::EnsureWidgetTree()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("LabelWidgetTree"));
	}

	if (BackgroundBorder && LabelTextBlock && WidgetTree->RootWidget == BackgroundBorder)
	{
		return;
	}

	BackgroundBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BackgroundBorder"));
	BackgroundBorder->SetPadding(FMargin(LabelPaddingH, LabelPaddingV, LabelPaddingH, LabelPaddingV));
	BackgroundBorder->SetHorizontalAlignment(HAlign_Fill);
	BackgroundBorder->SetVerticalAlignment(VAlign_Fill);
	BackgroundBorder->Background.DrawAs = ESlateBrushDrawType::NoDrawType;
	BackgroundBorder->Background.Margin = FMargin(0.0f);

	LabelTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("LabelTextBlock"));
	LabelTextBlock->SetColorAndOpacity(CesiumDISStyle::White);
	LabelTextBlock->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 12, FName("Bold")));
	LabelTextBlock->SetJustification(ETextJustify::Center);
	LabelTextBlock->SetAutoWrapText(false);
	LabelTextBlock->SetShadowOffset(FVector2D(2.0f, 2.0f));
	LabelTextBlock->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.9f));
	LabelTextBlock->SetText(FText::FromString(LabelText));

	BackgroundBorder->AddChild(LabelTextBlock);
	WidgetTree->RootWidget = BackgroundBorder;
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
	if (!LabelTextBlock)
	{
		return;
	}

	LabelTextBlock->SetColorAndOpacity(CesiumDISStyle::GetForceTextColor(ForceIDRaw));
}

FVector2D UCesiumDISEntityLabelWidget::GetDesiredLabelSize() const
{
	const FSlateFontInfo FontInfo = FCoreStyle::GetDefaultFontStyle("Bold", 12);

	FVector2D TextSize(60.0f, 14.0f);

	if (FSlateApplication::IsInitialized())
	{
		TSharedPtr<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		if (FontMeasure.IsValid())
		{
			TextSize = FontMeasure->Measure(FStringView(*LabelText), FontInfo);
		}
	}

	const float DesiredWidth = FMath::Clamp(TextSize.X + LabelPaddingH * 2.0f, 10.0f, 400.0f);
	const float DesiredHeight = FMath::Max(TextSize.Y + LabelPaddingV * 2.0f, 12.0f);

	return FVector2D(DesiredWidth, DesiredHeight);
}
