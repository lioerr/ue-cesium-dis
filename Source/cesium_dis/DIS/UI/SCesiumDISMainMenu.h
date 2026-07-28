// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含 Slate 复合控件基类头文件
#include "Widgets/SCompoundWidget.h"
// 包含主菜单类型定义头文件（设置结构体等）
#include "CesiumDISMainMenuTypes.h"

// 前置声明：可编辑文本控件
class SEditableText;

// 声明委托：主菜单确认事件，参数为用户设置的配置
DECLARE_DELEGATE_OneParam(FOnCesiumDISMainMenuConfirm, const FCesiumDISMainMenuSettings&);

/**
 * Cesium DIS 主菜单 Slate 控件
 * 继承自 SCompoundWidget，是全屏战术风格的主菜单 UI
 * 包含网络、相机、可视化、机载相机四个设置分类
 * 用户在此配置 DIS 仿真参数后点击确认进入仿真
 */
class SCesiumDISMainMenu : public SCompoundWidget
{
public:
	// Slate 宏：开始声明参数
	SLATE_BEGIN_ARGS(SCesiumDISMainMenu) {}
		SLATE_ARGUMENT(FCesiumDISMainMenuSettings, InitialSettings)   // 初始设置数据
		SLATE_ARGUMENT(bool, bHasEnteredSimulation)                    // 是否已进入仿真
		SLATE_EVENT(FOnCesiumDISMainMenuConfirm, OnConfirm)            // 确认回调事件
	SLATE_END_ARGS()

	// 构建控件
	void Construct(const FArguments& InArgs);
	// 设置是否已进入仿真状态
	void SetHasEnteredSimulation(bool bEntered);
	// 设置警告文本
	void SetWarningText(const FString& InWarning);
	// 获取当前设置
	FCesiumDISMainMenuSettings GetSettings() const { return Settings; }

private:
	// 构建分类标签栏
	TSharedRef<SWidget> BuildCategoryBar();
	// 构建网络设置列表
	TSharedRef<SWidget> BuildNetworkList();
	// 构建相机设置列表
	TSharedRef<SWidget> BuildCameraList();
	// 构建可视化设置列表
	TSharedRef<SWidget> BuildVisualList();
	// 构建机载相机设置列表
	TSharedRef<SWidget> BuildAircraftCameraList();
	// 构建设置行（标签 + 右侧控件）
	TSharedRef<SWidget> BuildSettingsRow(const FText& Label, TSharedRef<SWidget> Right);
	// 构建可编辑文本值控件
	TSharedRef<SWidget> BuildEditableValue(TSharedPtr<SEditableText>& OutBox, const FString& Initial);
	// 分类按钮点击回调
	FReply OnCategoryClicked(ECesiumDISMainMenuCategory Cat);
	// 图标开关切换回调
	FReply OnToggleIcons();
	// 运动模式循环切换回调
	FReply OnCycleMovement();
	// 确认按钮点击回调
	FReply OnConfirmClicked();
	// 获取确认按钮文本
	FText GetConfirmText() const;
	// 获取警告文本
	FText GetWarningText() const;
	// 获取指定分类列表的可见性
	EVisibility GetListVisibility(ECesiumDISMainMenuCategory Cat) const;
	// 获取警告文本的可见性
	EVisibility GetWarningVisibility() const;

	// 当前主菜单设置数据
	FCesiumDISMainMenuSettings Settings;
	// 是否已进入仿真
	bool bHasEnteredSimulation = false;
	// 当前激活的分类标签
	ECesiumDISMainMenuCategory ActiveCategory = ECesiumDISMainMenuCategory::Network;
	// 确认回调委托
	FOnCesiumDISMainMenuConfirm OnConfirm;
	// 警告文本
	FString WarningText;

	// 以下为各设置项的可编辑文本控件指针
	TSharedPtr<SEditableText> ListenAddressEdit;             // 监听地址
	TSharedPtr<SEditableText> UDPPortEdit;                   // UDP 端口
	TSharedPtr<SEditableText> ExerciseIDEdit;                // 演习编号
	TSharedPtr<SEditableText> TimeoutEdit;                   // 实体超时
	TSharedPtr<SEditableText> OrbitEdit;                     // 环绕灵敏度
	TSharedPtr<SEditableText> ZoomEdit;                      // 缩放灵敏度
	TSharedPtr<SEditableText> IconDistanceEdit;              // 图标距离阈值
	TSharedPtr<SEditableText> AircraftLocationXEdit;         // 机载相机相对位置 X
	TSharedPtr<SEditableText> AircraftLocationYEdit;         // 机载相机相对位置 Y
	TSharedPtr<SEditableText> AircraftLocationZEdit;         // 机载相机相对位置 Z
	TSharedPtr<SEditableText> AircraftPitchEdit;             // 机载相机俯仰角
	TSharedPtr<SEditableText> AircraftYawEdit;               // 机载相机偏航角
	TSharedPtr<SEditableText> AircraftRollEdit;              // 机载相机横滚角
	TSharedPtr<SEditableText> AircraftWidthEdit;             // 画面宽度
	TSharedPtr<SEditableText> AircraftHeightEdit;            // 画面高度
	TSharedPtr<SEditableText> AircraftFrameRateEdit;         // 帧率
	TSharedPtr<SEditableText> AircraftFovEdit;               // 水平视场角
	TSharedPtr<SEditableText> AircraftBitrateEdit;           // 码率
	TSharedPtr<SEditableText> AircraftMaxActiveEdit;         // 最大启用相机数
	TSharedPtr<SEditableText> AircraftMaxSubscribersEdit;    // 最大流订阅数
	TSharedPtr<SEditableText> AircraftSignallingAddressEdit; // 信令地址
	TSharedPtr<SEditableText> AircraftSignallingPortEdit;    // 信令端口
};
