#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "DIS/Maps/CesiumDISMapWarmupController.h"

/**
 * 相机预热进度覆盖层。
 * 显示中文阶段、进度、错误和取消按钮。
 */
class CESIUM_DIS_API SCesiumDISCameraWarmupOverlay : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCesiumDISCameraWarmupOverlay)
		{}
		SLATE_ARGUMENT(TSharedPtr<FCesiumDISMapWarmupController>, Controller)
		SLATE_EVENT(FSimpleDelegate, OnCancel)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** 每帧刷新状态显示 */
	void Tick(const FGeometry& AllottedGeometry, double InCurrentTime, float InDeltaTime) override;

private:
	FText GetStageText() const;
	FText GetProgressText() const;
	TOptional<float> GetProgressFraction() const;
	EVisibility IsErrorVisible() const;
	FText GetErrorText() const;
	FReply OnCancelClicked();

	TSharedPtr<FCesiumDISMapWarmupController> WarmupController;
	FSimpleDelegate OnCancelDelegate;
	FCesiumDISMapWarmupStatus CachedStatus;
};
