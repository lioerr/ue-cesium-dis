#include "SCesiumDISCameraWarmupOverlay.h"
#include "DIS/Style/CesiumDISStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SVerticalBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Notifications/SProgressBar.h"

void SCesiumDISCameraWarmupOverlay::Construct(const FArguments& InArgs)
{
	WarmupController = InArgs._Controller;
	OnCancelDelegate = InArgs._OnCancel;

	if (WarmupController.IsValid())
	{
		CachedStatus = WarmupController->GetStatus();
	}

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.02f, 0.03f, 0.02f, 0.95f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(400.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
				[
					SNew(STextBlock)
					.Text(this, &SCesiumDISCameraWarmupOverlay::GetStageText)
					.ColorAndOpacity(CesiumDISStyle::MainMenuTitle)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 24))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
				[
					SNew(SProgressBar)
					.Percent(this, &SCesiumDISCameraWarmupOverlay::GetProgressFraction)
					.FillColorAndOpacity(CesiumDISStyle::TacticalGreen)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
				[
					SNew(STextBlock)
					.Text(this, &SCesiumDISCameraWarmupOverlay::GetProgressText)
					.ColorAndOpacity(CesiumDISStyle::DimText)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
				[
					SNew(STextBlock)
					.Text(this, &SCesiumDISCameraWarmupOverlay::GetErrorText)
					.Visibility(this, &SCesiumDISCameraWarmupOverlay::IsErrorVisible)
					.ColorAndOpacity(CesiumDISStyle::WarningRed)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 16.f, 0.f, 0.f)
				.HAlign(HAlign_Center)
				[
					SNew(SButton)
					.Text(FText::FromString(TEXT("返回地图选择")))
					.OnClicked(this, &SCesiumDISCameraWarmupOverlay::OnCancelClicked)
					.Cursor(EMouseCursor::Hand)
				]
			]
		]
	];
}

void SCesiumDISCameraWarmupOverlay::Tick(const FGeometry& AllottedGeometry, double InCurrentTime, float InDeltaTime)
{
	if (WarmupController.IsValid())
	{
		CachedStatus = WarmupController->GetStatus();
	}
}

FText SCesiumDISCameraWarmupOverlay::GetStageText() const
{
	return FText::FromString(CachedStatus.Stage);
}

FText SCesiumDISCameraWarmupOverlay::GetProgressText() const
{
	return FText::FromString(FString::Printf(TEXT("%.0f%%"), CachedStatus.Progress * 100.f));
}

TOptional<float> SCesiumDISCameraWarmupOverlay::GetProgressFraction() const
{
	return CachedStatus.Progress;
}

EVisibility SCesiumDISCameraWarmupOverlay::IsErrorVisible() const
{
	return CachedStatus.ErrorMessage.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;
}

FText SCesiumDISCameraWarmupOverlay::GetErrorText() const
{
	return FText::FromString(CachedStatus.ErrorMessage);
}

FReply SCesiumDISCameraWarmupOverlay::OnCancelClicked()
{
	if (WarmupController.IsValid())
	{
		WarmupController->Cancel();
	}
	if (OnCancelDelegate.IsBound())
	{
		OnCancelDelegate.Execute();
	}
	return FReply::Handled();
}
