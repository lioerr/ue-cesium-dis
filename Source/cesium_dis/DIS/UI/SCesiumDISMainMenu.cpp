#include "SCesiumDISMainMenu.h"

#include "CesiumDISStyle.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace CesiumDISMainMenuPrivate
{
	/** Fullscreen shell that consumes mouse input so glass/empty areas cannot reach Cesium. */
	class SMainMenuInputBlocker : public SBorder
	{
	public:
		SLATE_BEGIN_ARGS(SMainMenuInputBlocker) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			SBorder::Construct(
				SBorder::FArguments()
				.BorderImage(FCoreStyle::Get().GetBrush("NoBrush"))
				.Padding(0.f)
				[
					InArgs._Content.Widget
				]);
		}

		virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			return FReply::Handled();
		}

		virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			return FReply::Handled();
		}

		virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			return FReply::Handled();
		}

		virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			return FReply::Handled();
		}
	};

	enum class ECorner
	{
		TopLeft,
		TopRight,
		BottomLeft,
		BottomRight
	};

	static void ResolveLayoutMetrics(float& OutContentWidth, float& OutVerticalPadding)
	{
		OutContentWidth = CesiumDISStyle::MainMenuContentMaxWidth;
		OutVerticalPadding = 80.f;

		if (GEngine && GEngine->GameViewport)
		{
			FVector2D ViewportSize(0.f, 0.f);
			GEngine->GameViewport->GetViewportSize(ViewportSize);
			if (ViewportSize.X > 0.f)
			{
				OutContentWidth = FMath::Min(
					ViewportSize.X * CesiumDISStyle::MainMenuContentWidthFraction,
					CesiumDISStyle::MainMenuContentMaxWidth);
			}
			if (ViewportSize.Y > 0.f)
			{
				OutVerticalPadding = FMath::Max(80.f, ViewportSize.Y * 0.10f);
			}
		}
	}

	static TSharedRef<SWidget> MakeCornerOrnament(ECorner Corner)
	{
		const FLinearColor LineColor(
			CesiumDISStyle::MainMenuEyebrow.R,
			CesiumDISStyle::MainMenuEyebrow.G,
			CesiumDISStyle::MainMenuEyebrow.B,
			0.22f);

		const bool bTop = (Corner == ECorner::TopLeft || Corner == ECorner::TopRight);
		const bool bLeft = (Corner == ECorner::TopLeft || Corner == ECorner::BottomLeft);

		return SNew(SBox)
			.WidthOverride(48.f)
			.HeightOverride(48.f)
			[
				SNew(SOverlay)

				+ SOverlay::Slot()
				.HAlign(HAlign_Fill)
				.VAlign(bTop ? VAlign_Top : VAlign_Bottom)
				[
					SNew(SBox)
					.HeightOverride(1.f)
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor(LineColor)
						.Padding(0.f)
					]
				]

				+ SOverlay::Slot()
				.HAlign(bLeft ? HAlign_Left : HAlign_Right)
				.VAlign(VAlign_Fill)
				[
					SNew(SBox)
					.WidthOverride(1.f)
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor(LineColor)
						.Padding(0.f)
					]
				]
			];
	}

	static TSharedRef<SBorder> MakeHoverRowBorder(TSharedRef<SWidget> Content)
	{
		const TSharedRef<SBorder> RowBorder =
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor::Transparent)
			.Padding(FMargin(20.f, 18.f))
			[
				Content
			];

		RowBorder->SetBorderBackgroundColor(TAttribute<FSlateColor>::Create([RowBorder]()
		{
			return FSlateColor(RowBorder->IsHovered()
				? CesiumDISStyle::MainMenuRowHover
				: FLinearColor::Transparent);
		}));

		return RowBorder;
	}
}

void SCesiumDISMainMenu::Construct(const FArguments& InArgs)
{
	Settings = InArgs._InitialSettings;
	bHasEnteredSimulation = InArgs._bHasEnteredSimulation;
	OnConfirm = InArgs._OnConfirm;
	ActiveCategory = ECesiumDISMainMenuCategory::Network;

	float ContentWidth = CesiumDISStyle::MainMenuContentMaxWidth;
	float VerticalPadding = 80.f;
	CesiumDISMainMenuPrivate::ResolveLayoutMetrics(ContentWidth, VerticalPadding);

	ChildSlot
	.HAlign(HAlign_Fill)
	.VAlign(VAlign_Fill)
	[
		SNew(CesiumDISMainMenuPrivate::SMainMenuInputBlocker)
		[
			SNew(SOverlay)

			+ SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				SNew(SBackgroundBlur)
				.BlurStrength(CesiumDISStyle::MainMenuBlurStrength)
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(CesiumDISStyle::MainMenuOverlay)
					.Padding(0.f)
				]
			]

			+ SOverlay::Slot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Top)
			.Padding(FMargin(36.f))
			[
				CesiumDISMainMenuPrivate::MakeCornerOrnament(CesiumDISMainMenuPrivate::ECorner::TopLeft)
			]

			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Top)
			.Padding(FMargin(36.f))
			[
				CesiumDISMainMenuPrivate::MakeCornerOrnament(CesiumDISMainMenuPrivate::ECorner::TopRight)
			]

			+ SOverlay::Slot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(36.f))
			[
				CesiumDISMainMenuPrivate::MakeCornerOrnament(CesiumDISMainMenuPrivate::ECorner::BottomLeft)
			]

			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(36.f))
			[
				CesiumDISMainMenuPrivate::MakeCornerOrnament(CesiumDISMainMenuPrivate::ECorner::BottomRight)
			]

			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Fill)
			.Padding(FMargin(0.f, VerticalPadding, 0.f, VerticalPadding))
			[
				SNew(SBox)
				.WidthOverride(ContentWidth)
				[
					SNew(SVerticalBox)

					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(8.f, 0.f, 0.f, 8.f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("CESIUM DIS")))
						.ColorAndOpacity(CesiumDISStyle::MainMenuEyebrow)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
					]

					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(4.f, 0.f, 0.f, 48.f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("作战指挥")))
						.ColorAndOpacity(CesiumDISStyle::MainMenuTitle)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 42))
					]

					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.f, 0.f, 0.f, 40.f))
					[
						BuildCategoryBar()
					]

					+ SVerticalBox::Slot()
					.FillHeight(1.f)
					.VAlign(VAlign_Fill)
					[
						SNew(SOverlay)

						+ SOverlay::Slot()
						[
							SNew(SBox)
							.Visibility(this, &SCesiumDISMainMenu::GetListVisibility, ECesiumDISMainMenuCategory::Network)
							[
								SNew(SScrollBox)
								+ SScrollBox::Slot()
								[
									BuildNetworkList()
								]
							]
						]

						+ SOverlay::Slot()
						[
							SNew(SBox)
							.Visibility(this, &SCesiumDISMainMenu::GetListVisibility, ECesiumDISMainMenuCategory::Camera)
							[
								SNew(SScrollBox)
								+ SScrollBox::Slot()
								[
									BuildCameraList()
								]
							]
						]

						+ SOverlay::Slot()
						[
							SNew(SBox)
							.Visibility(this, &SCesiumDISMainMenu::GetListVisibility, ECesiumDISMainMenuCategory::Visual)
							[
								SNew(SScrollBox)
								+ SScrollBox::Slot()
								[
									BuildVisualList()
								]
							]
						]

						+ SOverlay::Slot()
						[
							SNew(SBox)
							.Visibility(this, &SCesiumDISMainMenu::GetListVisibility, ECesiumDISMainMenuCategory::AircraftCamera)
							[
								SNew(SScrollBox)
								+ SScrollBox::Slot()
								[
									BuildAircraftCameraList()
								]
							]
						]
					]

					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Left)
					.Padding(FMargin(4.f, 48.f, 0.f, 0.f))
					[
						SNew(SButton)
						.ButtonStyle(FCoreStyle::Get(), "NoBorder")
						.ContentPadding(FMargin(0.f, 4.f))
						.OnClicked(this, &SCesiumDISMainMenu::OnConfirmClicked)
						.Cursor(EMouseCursor::Hand)
						[
							SNew(STextBlock)
							.Text(this, &SCesiumDISMainMenu::GetConfirmText)
							.ColorAndOpacity(CesiumDISStyle::MainMenuTitle)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 28))
						]
					]

					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Left)
					.Padding(FMargin(4.f, 12.f, 0.f, 0.f))
					[
						SNew(STextBlock)
						.Text(this, &SCesiumDISMainMenu::GetWarningText)
						.Visibility(this, &SCesiumDISMainMenu::GetWarningVisibility)
						.ColorAndOpacity(CesiumDISStyle::WarningRed)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
						.AutoWrapText(true)
					]

					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Left)
					.Padding(FMargin(4.f, 14.f, 0.f, 0.f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("ESC  关闭")))
						.ColorAndOpacity(CesiumDISStyle::MainMenuHint)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
					]
				]
			]
		]
	];
}

void SCesiumDISMainMenu::SetHasEnteredSimulation(bool bEntered)
{
	bHasEnteredSimulation = bEntered;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SCesiumDISMainMenu::SetWarningText(const FString& InWarning)
{
	WarningText = InWarning;
	Invalidate(EInvalidateWidgetReason::Layout | EInvalidateWidgetReason::Paint);
}

TSharedRef<SWidget> SCesiumDISMainMenu::BuildCategoryBar()
{
	auto MakeCategoryButton = [this](const FText& Label, ECesiumDISMainMenuCategory Cat) -> TSharedRef<SWidget>
	{
		return SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.ContentPadding(FMargin(0.f, 4.f, 0.f, 8.f))
			.OnClicked(this, &SCesiumDISMainMenu::OnCategoryClicked, Cat)
			.Cursor(EMouseCursor::Hand)
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(Label)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
					.ColorAndOpacity_Lambda([this, Cat]()
					{
						return FSlateColor(ActiveCategory == Cat
							? CesiumDISStyle::MainMenuCategoryOn
							: CesiumDISStyle::MainMenuCategoryDim);
					})
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.f, 8.f, 0.f, 0.f))
				[
					SNew(SBox)
					.HeightOverride(1.f)
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor_Lambda([this, Cat]()
						{
							return ActiveCategory == Cat
								? CesiumDISStyle::Amber
								: FLinearColor(0.f, 0.f, 0.f, 0.f);
						})
					]
				]
			];
	};

	return SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(FMargin(0.f, 0.f, 64.f, 0.f))
		[
			MakeCategoryButton(FText::FromString(TEXT("网络接收")), ECesiumDISMainMenuCategory::Network)
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(FMargin(0.f, 0.f, 64.f, 0.f))
		[
			MakeCategoryButton(FText::FromString(TEXT("相机控制")), ECesiumDISMainMenuCategory::Camera)
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(FMargin(0.f, 0.f, 64.f, 0.f))
		[
			MakeCategoryButton(FText::FromString(TEXT("可视化")), ECesiumDISMainMenuCategory::Visual)
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			MakeCategoryButton(FText::FromString(TEXT("机载相机")), ECesiumDISMainMenuCategory::AircraftCamera)
		];
}

TSharedRef<SWidget> SCesiumDISMainMenu::BuildNetworkList()
{
	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("监听地址")),
				BuildEditableValue(ListenAddressEdit, Settings.ListenAddress))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("监听端口")),
				BuildEditableValue(UDPPortEdit, FString::FromInt(Settings.UDPPort)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("演习编号")),
				BuildEditableValue(ExerciseIDEdit, FString::FromInt(Settings.ExerciseID)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("实体超时")),
				BuildEditableValue(TimeoutEdit, FString::SanitizeFloat(Settings.EntityTimeoutSeconds)))
		];
}

TSharedRef<SWidget> SCesiumDISMainMenu::BuildCameraList()
{
	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("环绕旋转灵敏度")),
				BuildEditableValue(OrbitEdit, FString::SanitizeFloat(Settings.OrbitSensitivity)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("缩放灵敏度")),
				BuildEditableValue(ZoomEdit, FString::SanitizeFloat(Settings.ZoomSensitivity)))
		];
}

TSharedRef<SWidget> SCesiumDISMainMenu::BuildAircraftCameraList()
{
	const FCesiumDISAircraftCameraSettings& Camera = Settings.AircraftCamera;
	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("相对位置 X（米）")),
				BuildEditableValue(AircraftLocationXEdit, FString::SanitizeFloat(Camera.RelativeLocationMeters.X)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("相对位置 Y（米）")),
				BuildEditableValue(AircraftLocationYEdit, FString::SanitizeFloat(Camera.RelativeLocationMeters.Y)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("相对位置 Z（米）")),
				BuildEditableValue(AircraftLocationZEdit, FString::SanitizeFloat(Camera.RelativeLocationMeters.Z)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("俯仰角 Pitch")),
				BuildEditableValue(AircraftPitchEdit, FString::SanitizeFloat(Camera.RelativeRotation.Pitch)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("偏航角 Yaw")),
				BuildEditableValue(AircraftYawEdit, FString::SanitizeFloat(Camera.RelativeRotation.Yaw)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("横滚角 Roll")),
				BuildEditableValue(AircraftRollEdit, FString::SanitizeFloat(Camera.RelativeRotation.Roll)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("画面宽度")),
				BuildEditableValue(AircraftWidthEdit, FString::FromInt(Camera.Width)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("画面高度")),
				BuildEditableValue(AircraftHeightEdit, FString::FromInt(Camera.Height)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("帧率")),
				BuildEditableValue(AircraftFrameRateEdit, FString::FromInt(Camera.FrameRate)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("水平视场角")),
				BuildEditableValue(AircraftFovEdit, FString::SanitizeFloat(Camera.HorizontalFovDegrees)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("码率（Kbps）")),
				BuildEditableValue(AircraftBitrateEdit, FString::FromInt(Camera.BitrateKbps)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("最大启用相机数")),
				BuildEditableValue(AircraftMaxActiveEdit, FString::FromInt(Camera.MaxActiveCameras)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("最大流订阅数")),
				BuildEditableValue(AircraftMaxSubscribersEdit, FString::FromInt(Camera.MaxStreamSubscribers)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("信令地址")),
				BuildEditableValue(AircraftSignallingAddressEdit, Camera.SignallingAddress))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("信令端口")),
				BuildEditableValue(AircraftSignallingPortEdit, FString::FromInt(Camera.SignallingPort)))
		];
}

TSharedRef<SWidget> SCesiumDISMainMenu::BuildVisualList()
{
	const TSharedRef<SWidget> IconsValue =
		SNew(STextBlock)
		.Justification(ETextJustify::Right)
		.MinDesiredWidth(140.f)
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
		.ColorAndOpacity(CesiumDISStyle::MainMenuValue)
		.Text_Lambda([this]()
		{
			return FText::FromString(Settings.bShowIcons
				? TEXT("开启  ›")
				: TEXT("关闭  ›"));
		});

	const TSharedRef<SWidget> MovementValue =
		SNew(STextBlock)
		.Justification(ETextJustify::Right)
		.MinDesiredWidth(140.f)
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
		.ColorAndOpacity(CesiumDISStyle::MainMenuValue)
		.Text_Lambda([this]()
		{
			return FText::FromString(
				FCesiumDISMainMenuSettings::MovementModeDisplayText(Settings.MovementMode) + TEXT("  ›"));
		});

	auto MakeToggleRow = [](const FText& Label, TSharedRef<SWidget> Right, FOnClicked OnClicked) -> TSharedRef<SWidget>
	{
		const TSharedRef<SWidget> RowContent =
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(Label)
				.ColorAndOpacity(CesiumDISStyle::DimText)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				Right
			];

		return SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.ContentPadding(0.f)
			.OnClicked(OnClicked)
			.Cursor(EMouseCursor::Hand)
			[
				CesiumDISMainMenuPrivate::MakeHoverRowBorder(RowContent)
			];
	};

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeToggleRow(
				FText::FromString(TEXT("远距显示图标")),
				IconsValue,
				FOnClicked::CreateSP(this, &SCesiumDISMainMenu::OnToggleIcons))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("图标切换距离")),
				BuildEditableValue(IconDistanceEdit, FString::SanitizeFloat(Settings.IconDistanceThresholdMeters)))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeToggleRow(
				FText::FromString(TEXT("运动模式")),
				MovementValue,
				FOnClicked::CreateSP(this, &SCesiumDISMainMenu::OnCycleMovement))
		];
}

TSharedRef<SWidget> SCesiumDISMainMenu::BuildSettingsRow(const FText& Label, TSharedRef<SWidget> Right)
{
	const TSharedRef<SWidget> RowContent =
		SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(Label)
			.ColorAndOpacity(CesiumDISStyle::DimText)
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			Right
		];

	return CesiumDISMainMenuPrivate::MakeHoverRowBorder(RowContent);
}

TSharedRef<SWidget> SCesiumDISMainMenu::BuildEditableValue(TSharedPtr<SEditableText>& OutBox, const FString& Initial)
{
	return SAssignNew(OutBox, SEditableText)
		.Text(FText::FromString(Initial))
		.ColorAndOpacity(CesiumDISStyle::MainMenuValue)
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
		.Justification(ETextJustify::Right)
		.MinDesiredWidth(140.f)
		.SelectAllTextWhenFocused(true);
}

FReply SCesiumDISMainMenu::OnCategoryClicked(ECesiumDISMainMenuCategory Cat)
{
	ActiveCategory = Cat;
	Invalidate(EInvalidateWidgetReason::Layout | EInvalidateWidgetReason::Paint);
	return FReply::Handled();
}

FReply SCesiumDISMainMenu::OnToggleIcons()
{
	Settings.bShowIcons = !Settings.bShowIcons;
	Invalidate(EInvalidateWidgetReason::Paint);
	return FReply::Handled();
}

FReply SCesiumDISMainMenu::OnCycleMovement()
{
	Settings.MovementMode = FCesiumDISMainMenuSettings::CycleMovementMode(Settings.MovementMode);
	Invalidate(EInvalidateWidgetReason::Paint);
	return FReply::Handled();
}

FReply SCesiumDISMainMenu::OnConfirmClicked()
{
	if (ListenAddressEdit.IsValid())
	{
		Settings.ListenAddress = ListenAddressEdit->GetText().ToString();
	}
	if (UDPPortEdit.IsValid())
	{
		Settings.UDPPort = FCString::Atoi(*UDPPortEdit->GetText().ToString());
	}
	if (ExerciseIDEdit.IsValid())
	{
		Settings.ExerciseID = FCString::Atoi(*ExerciseIDEdit->GetText().ToString());
	}
	if (TimeoutEdit.IsValid())
	{
		Settings.EntityTimeoutSeconds = FCString::Atof(*TimeoutEdit->GetText().ToString());
	}
	if (OrbitEdit.IsValid())
	{
		Settings.OrbitSensitivity = FCString::Atof(*OrbitEdit->GetText().ToString());
	}
	if (ZoomEdit.IsValid())
	{
		Settings.ZoomSensitivity = FCString::Atof(*ZoomEdit->GetText().ToString());
	}
	if (IconDistanceEdit.IsValid())
	{
		Settings.IconDistanceThresholdMeters = FCString::Atof(*IconDistanceEdit->GetText().ToString());
	}
	if (AircraftLocationXEdit.IsValid())
	{
		Settings.AircraftCamera.RelativeLocationMeters.X =
			FCString::Atof(*AircraftLocationXEdit->GetText().ToString());
	}
	if (AircraftLocationYEdit.IsValid())
	{
		Settings.AircraftCamera.RelativeLocationMeters.Y =
			FCString::Atof(*AircraftLocationYEdit->GetText().ToString());
	}
	if (AircraftLocationZEdit.IsValid())
	{
		Settings.AircraftCamera.RelativeLocationMeters.Z =
			FCString::Atof(*AircraftLocationZEdit->GetText().ToString());
	}
	if (AircraftPitchEdit.IsValid())
	{
		Settings.AircraftCamera.RelativeRotation.Pitch =
			FCString::Atof(*AircraftPitchEdit->GetText().ToString());
	}
	if (AircraftYawEdit.IsValid())
	{
		Settings.AircraftCamera.RelativeRotation.Yaw =
			FCString::Atof(*AircraftYawEdit->GetText().ToString());
	}
	if (AircraftRollEdit.IsValid())
	{
		Settings.AircraftCamera.RelativeRotation.Roll =
			FCString::Atof(*AircraftRollEdit->GetText().ToString());
	}
	if (AircraftWidthEdit.IsValid())
	{
		Settings.AircraftCamera.Width = FCString::Atoi(*AircraftWidthEdit->GetText().ToString());
	}
	if (AircraftHeightEdit.IsValid())
	{
		Settings.AircraftCamera.Height = FCString::Atoi(*AircraftHeightEdit->GetText().ToString());
	}
	if (AircraftFrameRateEdit.IsValid())
	{
		Settings.AircraftCamera.FrameRate =
			FCString::Atoi(*AircraftFrameRateEdit->GetText().ToString());
	}
	if (AircraftFovEdit.IsValid())
	{
		Settings.AircraftCamera.HorizontalFovDegrees =
			FCString::Atof(*AircraftFovEdit->GetText().ToString());
	}
	if (AircraftBitrateEdit.IsValid())
	{
		Settings.AircraftCamera.BitrateKbps =
			FCString::Atoi(*AircraftBitrateEdit->GetText().ToString());
	}
	if (AircraftMaxActiveEdit.IsValid())
	{
		Settings.AircraftCamera.MaxActiveCameras =
			FCString::Atoi(*AircraftMaxActiveEdit->GetText().ToString());
	}
	if (AircraftMaxSubscribersEdit.IsValid())
	{
		Settings.AircraftCamera.MaxStreamSubscribers =
			FCString::Atoi(*AircraftMaxSubscribersEdit->GetText().ToString());
	}
	if (AircraftSignallingAddressEdit.IsValid())
	{
		Settings.AircraftCamera.SignallingAddress =
			AircraftSignallingAddressEdit->GetText().ToString();
	}
	if (AircraftSignallingPortEdit.IsValid())
	{
		Settings.AircraftCamera.SignallingPort =
			FCString::Atoi(*AircraftSignallingPortEdit->GetText().ToString());
	}

	Settings.AircraftCamera.Sanitize();
	Settings.Sanitize();
	OnConfirm.ExecuteIfBound(Settings);
	return FReply::Handled();
}

FText SCesiumDISMainMenu::GetConfirmText() const
{
	return FText::FromString(bHasEnteredSimulation
		? TEXT("返回仿真 →")
		: TEXT("进入仿真 →"));
}

FText SCesiumDISMainMenu::GetWarningText() const
{
	return FText::FromString(WarningText);
}

EVisibility SCesiumDISMainMenu::GetListVisibility(ECesiumDISMainMenuCategory Cat) const
{
	return ActiveCategory == Cat ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility SCesiumDISMainMenu::GetWarningVisibility() const
{
	return WarningText.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;
}
