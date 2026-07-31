#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/STableRow.h"
#include "DIS/Maps/CesiumDISMapTypes.h"

class FCesiumDISMapConfigRepository;

/** 地图启动委托类型 */
DECLARE_DELEGATE_OneParam(FOnMapLaunch, const FGuid&);

/**
 * 中文地图选择主屏幕。
 * 列出已启用的地图，选择后可进入游戏模式或相机模式。
 */
class CESIUM_DIS_API SCesiumDISMapSelection : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCesiumDISMapSelection)
		{}
		SLATE_ARGUMENT(TSharedPtr<FCesiumDISMapConfigRepository>, Repository)
		SLATE_EVENT(FSimpleDelegate, OnOpenSettings)
		SLATE_EVENT(FOnMapLaunch, OnLaunchGame)
		SLATE_EVENT(FOnMapLaunch, OnLaunchCamera)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** 刷新地图列表 */
	void RefreshMapList();

	// 以下方法公开以便测试访问
	EVisibility IsModeButtonVisible() const;
	FText GetSelectedMapName() const;
	FText GetSelectedMapDetails() const;
	FText GetEmptyStateText() const;
	EVisibility IsEmptyStateVisible() const;

private:
	typedef TSharedPtr<FCesiumDISMapProfile> FMapItemPtr;

	TSharedRef<ITableRow> MakeMapRowWidget(FMapItemPtr Item, const TSharedRef<STableViewBase>& OwnerTable);
	FReply OnSettingsClicked();
	FReply OnGameModeClicked();
	FReply OnCameraModeClicked();
	void OnMapSelectionChanged(FMapItemPtr Item, ESelectInfo::Type SelectInfo);

	TSharedPtr<FCesiumDISMapConfigRepository> Repository;
	TArray<FMapItemPtr> MapItems;
	FMapItemPtr SelectedItem;

	FSimpleDelegate OnOpenSettingsDelegate;
	FOnMapLaunch OnLaunchGameDelegate;
	FOnMapLaunch OnLaunchCameraDelegate;
};
