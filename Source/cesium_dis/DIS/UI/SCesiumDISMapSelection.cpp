#include "SCesiumDISMapSelection.h"
#include "DIS/Maps/CesiumDISMapConfigRepository.h"
#include "DIS/Style/CesiumDISStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STableRow.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SVerticalBox.h"
#include "Widgets/Layout/SHorizontalBox.h"

TSharedRef<SWidget> SCesiumDISMapSelection::MakeMapRowWidget(const FMapItemPtr& Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	return
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor_Lambda([this, Item]()
		{
			return (SelectedItem == Item)
				? FLinearColor(0.15f, 0.25f, 0.12f, 1.0f)
				: FLinearColor(0.08f, 0.1f, 0.07f, 0.9f);
		})
		.Padding(FMargin(16.f, 12.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Text(FText::FromString(Item->DisplayName))
				.ColorAndOpacity(CesiumDISStyle::MainMenuTitle)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text_Lambda([Item]()
				{
					FString Type = Item->ImagerySource == ECesiumDISMapImagerySource::Tms
						? TEXT("TMS") : TEXT("WMTS");
					FString Coverage = FString::Printf(TEXT("%.2f, %.2f ~ %.2f, %.2f"),
						Item->Coverage.West, Item->Coverage.South,
						Item->Coverage.East, Item->Coverage.North);
					return FText::FromString(FString::Printf(TEXT("%s | %s"), *Type, *Coverage));
				})
				.ColorAndOpacity(CesiumDISStyle::DimText)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
			]
		];
}

void SCesiumDISMapSelection::Construct(const FArguments& InArgs)
{
	Repository = InArgs._Repository;
	OnOpenSettingsDelegate = InArgs._OnOpenSettings;
	OnLaunchGameDelegate = InArgs._OnLaunchGame;
	OnLaunchCameraDelegate = InArgs._OnLaunchCamera;

	RefreshMapList();

	ChildSlot
	[
		SNew(SVerticalBox)
		// 顶部栏：设置按钮
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.ButtonStyle(FCoreStyle::Get(), "NoBorder")
				.ToolTipText(FText::FromString(TEXT("设置")))
				.OnClicked(this, &SCesiumDISMapSelection::OnSettingsClicked)
				.Cursor(EMouseCursor::Hand)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("设置  ⚙")))
					.ColorAndOpacity(CesiumDISStyle::MainMenuTitle)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
				]
			]
		]
		// 地图列表
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SBox)
			[
				SNew(SVerticalBox)
				// 空状态提示
				+ SVerticalBox::Slot()
				[
					SNew(SBorder)
					.Visibility(this, &SCesiumDISMapSelection::IsEmptyStateVisible)
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(this, &SCesiumDISMapSelection::GetEmptyStateText)
						.ColorAndOpacity(CesiumDISStyle::DimText)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
					]
				]
				// 地图列表视图
				+ SVerticalBox::Slot().FillHeight(1.f)
				[
					SNew(SScrollBox)
					.Visibility_Lambda([this]()
					{
						return IsEmptyStateVisible() == EVisibility::Visible
							? EVisibility::Collapsed
							: EVisibility::Visible;
					})
					[
						SNew(SListView<FMapItemPtr>)
						.ListItemsSource(&MapItems)
						.OnGenerateRow(this, &SCesiumDISMapSelection::MakeMapRowWidget)
						.OnSelectionChanged(this, &SCesiumDISMapSelection::OnMapSelectionChanged)
						.SelectionMode(ESelectionMode::Single)
					]
				]
			]
		]
		// 选中地图详情和模式按钮
		+ SVerticalBox::Slot().AutoHeight().Padding(16.f, 12.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text(this, &SCesiumDISMapSelection::GetSelectedMapName)
				.ColorAndOpacity(CesiumDISStyle::MainMenuTitle)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text(this, &SCesiumDISMapSelection::GetSelectedMapDetails)
				.ColorAndOpacity(CesiumDISStyle::DimText)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SButton)
					.Text(FText::FromString(TEXT("游戏模式")))
					.Visibility(this, &SCesiumDISMapSelection::IsModeButtonVisible)
					.OnClicked(this, &SCesiumDISMapSelection::OnGameModeClicked)
					.Cursor(EMouseCursor::Hand)
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton)
					.Text(FText::FromString(TEXT("相机模式")))
					.Visibility(this, &SCesiumDISMapSelection::IsModeButtonVisible)
					.OnClicked(this, &SCesiumDISMapSelection::OnCameraModeClicked)
					.Cursor(EMouseCursor::Hand)
				]
			]
		]
	];
}

void SCesiumDISMapSelection::RefreshMapList()
{
	MapItems.Reset();
	if (!Repository.IsValid())
	{
		return;
	}

	const TArray<FCesiumDISMapProfile>& Maps = Repository->GetMaps();
	for (const FCesiumDISMapProfile& Map : Maps)
	{
		if (Map.bEnabled)
		{
			MapItems.Add(MakeShared<FCesiumDISMapProfile>(Map));
		}
	}

	// 默认选中第一个
	if (MapItems.Num() > 0)
	{
		SelectedItem = MapItems[0];
	}
	else
	{
		SelectedItem.Reset();
	}
}

FReply SCesiumDISMapSelection::OnSettingsClicked()
{
	if (OnOpenSettingsDelegate.IsBound())
	{
		OnOpenSettingsDelegate.Execute();
	}
	return FReply::Handled();
}

FReply SCesiumDISMapSelection::OnGameModeClicked()
{
	if (SelectedItem.IsValid() && OnLaunchGameDelegate.IsBound())
	{
		OnLaunchGameDelegate.Execute(SelectedItem->Id);
	}
	return FReply::Handled();
}

FReply SCesiumDISMapSelection::OnCameraModeClicked()
{
	if (SelectedItem.IsValid() && OnLaunchCameraDelegate.IsBound())
	{
		OnLaunchCameraDelegate.Execute(SelectedItem->Id);
	}
	return FReply::Handled();
}

void SCesiumDISMapSelection::OnMapSelectionChanged(FMapItemPtr Item, ESelectInfo::Type SelectInfo)
{
	SelectedItem = Item;
}

EVisibility SCesiumDISMapSelection::IsModeButtonVisible() const
{
	return SelectedItem.IsValid() ? EVisibility::Visible : EVisibility::Collapsed;
}

FText SCesiumDISMapSelection::GetSelectedMapName() const
{
	if (!SelectedItem.IsValid())
	{
		return FText::FromString(TEXT(""));
	}
	return FText::FromString(SelectedItem->DisplayName);
}

FText SCesiumDISMapSelection::GetSelectedMapDetails() const
{
	if (!SelectedItem.IsValid())
	{
		return FText::FromString(TEXT(""));
	}

	FString Type = SelectedItem->ImagerySource == ECesiumDISMapImagerySource::Tms
		? TEXT("TMS") : TEXT("WMTS");
	FString Coverage = FString::Printf(TEXT("范围: %.2f, %.2f ~ %.2f, %.2f"),
		SelectedItem->Coverage.West, SelectedItem->Coverage.South,
		SelectedItem->Coverage.East, SelectedItem->Coverage.North);
	return FText::FromString(FString::Printf(TEXT("%s 影像 | %s"), *Type, *Coverage));
}

FText SCesiumDISMapSelection::GetEmptyStateText() const
{
	return FText::FromString(TEXT("没有可用地图，请打开设置添加地图"));
}

EVisibility SCesiumDISMapSelection::IsEmptyStateVisible() const
{
	return MapItems.Num() == 0 ? EVisibility::Visible : EVisibility::Collapsed;
}
