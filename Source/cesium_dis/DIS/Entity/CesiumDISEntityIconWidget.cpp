#include "CesiumDISEntityIconWidget.h"

#include "CesiumDISStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"

UCesiumDISEntityIconWidget::UCesiumDISEntityIconWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

TSharedRef<SWidget> UCesiumDISEntityIconWidget::RebuildWidget()
{
	EnsureWidgetTree();
	return Super::RebuildWidget();
}

void UCesiumDISEntityIconWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureWidgetTree();
	ApplyAppearance();
}

void UCesiumDISEntityIconWidget::EnsureWidgetTree()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("IconWidgetTree"));
	}

	if (BackgroundBorder && IconImage && WidgetTree->RootWidget == BackgroundBorder)
	{
		return;
	}

	BackgroundBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("IconBackground"));
	BackgroundBorder->SetPadding(FMargin(2.0f));
	BackgroundBorder->SetHorizontalAlignment(HAlign_Fill);
	BackgroundBorder->SetVerticalAlignment(VAlign_Fill);

	IconImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IconImage"));
	IconImage->SetDesiredSizeOverride(FVector2D(28.0f, 28.0f));

	BackgroundBorder->AddChild(IconImage);
	WidgetTree->RootWidget = BackgroundBorder;
	ApplyAppearance();
}

void UCesiumDISEntityIconWidget::SetIconTexture(UTexture2D* Texture)
{
	IconTexture = Texture;
	ApplyAppearance();
}

void UCesiumDISEntityIconWidget::SetForceID(uint8 InForceID)
{
	ForceIDRaw = InForceID;
	ApplyAppearance();
}

void UCesiumDISEntityIconWidget::ApplyAppearance()
{
	if (!BackgroundBorder || !IconImage)
	{
		return;
	}

	const FLinearColor ForceColor = CesiumDISStyle::GetForceTextColor(ForceIDRaw);
	BackgroundBorder->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f));

	if (IconTexture)
	{
		IconImage->SetBrushFromTexture(IconTexture, true);
		IconImage->SetColorAndOpacity(ForceColor);
		IconImage->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::Box;
		Brush.TintColor = FSlateColor(ForceColor);
		Brush.ImageSize = FVector2D(28.0f, 28.0f);
		IconImage->SetBrush(Brush);
		IconImage->SetVisibility(ESlateVisibility::Visible);
	}
}
