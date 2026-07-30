#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "DIS/Maps/CesiumDISMapTypes.h"

class FCesiumDISMapConfigRepository;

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

	/** 地图启动委托类型 */
	DECLARE_DELEGATE_OneParam(FOnMapLaunch, const FGuid&);

	void Construct(const FArguments& InArgs);

	/** 刷新地图列表 */
	void RefreshMapList();

private:
	typedef TSharedPtr<FCesiumDISMapProfile> FMapItemPtr;

	TSharedRef<SWidget> MakeMapRowWidget(const FMapItemPtr& Item, const TSharedRef<STableViewBase>& OwnerTable);
	FReply OnSettingsClicked();
	FReply OnGameModeClicked();
	FReply OnCameraModeClicked();
	void OnMapSelectionChanged(FMapItemPtr Item, ESelectInfo::Type SelectInfo);
	EVisibility IsModeButtonVisible() const;
	FText GetSelectedMapName() const;
	FText GetSelectedMapDetails() const;
	FText GetEmptyStateText() const;
	EVisibility IsEmptyStateVisible() const;

	TSharedPtr<FCesiumDISMapConfigRepository> Repository;
	TArray<FMapItemPtr> MapItems;
	FMapItemPtr SelectedItem;

	FSimpleDelegate OnOpenSettingsDelegate;
	FOnMapLaunch OnLaunchGameDelegate;
	FOnMapLaunch OnLaunchCameraDelegate;
};
