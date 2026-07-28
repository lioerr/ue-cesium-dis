// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含 Actor 基类头文件，DemoManager 本身是一个 Actor
#include "GameFramework/Actor.h"
// 包含实体 HUD 数据头文件，用于存储实体的 HUD 显示信息
#include "CesiumDISEntityHudData.h"
// 包含主菜单类型定义头文件，用于主菜单设置
#include "CesiumDISMainMenuTypes.h"
// 包含状态类型头文件，用于状态快照
#include "CesiumDISStatusTypes.h"
// 包含视觉配置头文件，其中定义了运动模式枚举
#include "CesiumDISVisualProfile.h"
// 包含 DIS PDU 主包含文件，包含所有 DIS 协议数据单元的定义
#include "PDUMasterInclude.h"
// 包含 Slate 表格视图基类头文件，用于实体列表 UI
#include "Widgets/Views/STableViewBase.h"
// 包含生成的反射代码头文件
#include "CesiumDISDemoManager.generated.h"

// 前置声明：DIS 实体 Actor 类
class ACesiumDISEntityActor;
// 前置声明：飞机相机服务类
class UCesiumDISAircraftCameraService;
// 前置声明：相机控制组件类
class UCesiumDISCameraRigComponent;
// 前置声明：网络子系统类
class UCesiumDISNetworkSubsystem;
// 前置声明：DIS 游戏管理器类（来自 GRILL DIS 插件）
class ADISGameManager;
// 前置声明：DIS 类别枚举映射类（来自 GRILL DIS 插件）
class UDISClassEnumMappings;
// 前置声明：PDU 处理器类（来自 GRILL DIS 插件）
class UPDUProcessor;
// 前置声明：Slate 控件基类
class SWidget;
// 前置声明：主菜单 Slate 控件类
class SCesiumDISMainMenu;
// 前置声明：表格行接口类
class ITableRow;
// 前置声明：表格视图基类
class STableViewBase;

// 模板前置声明：列表视图控件模板
template <typename ItemType> class SListView;

/**
 * 实体列表项数据结构体
 * 用于在 UI 实体列表中显示每个实体的信息
 */
struct FEntityListItemData
{
	FEntityID EntityID;                     // DIS 实体唯一标识符
	FString Marking;                        // 实体标记文本（如飞机编号 "F-16-01"）
	FString DisIdText;                      // DIS ID 的文本表示（用于显示）
	float SpeedMps = 0.0f;                  // 实体移动速度（米/秒）
	FString MovementModeText;               // 当前运动模式的文本描述
	float SecondsSinceUpdate = 0.0f;        // 距上次收到该实体 PDU 的秒数
	FString MappedClassName;                // 映射到的 UE 类名（如 "F16" -> "BP_F16_C"）
	bool bIsSelected = false;               // 是否在列表中被选中

	uint8 ForceIDRaw = 0;                   // 原始势力 ID（0=其他, 1=友军, 2=敌军, 3=中立）
	FString ForceText;                      // 势力文本描述（如 "友军"、"敌军"）
	FString EntityTypeText;                 // 实体类型文本描述（如 "战斗机"、"运输机"）
};

/**
 * Cesium DIS 演示管理器类
 * 这是整个 DIS 仿真系统的核心管理器，负责：
 * - 管理 DIS 网络监听与数据接收
 * - 管理实体 Actor 的创建、更新和销毁
 * - 管理主菜单和状态面板 UI
 * - 管理相机控制和实体选择
 * - 管理自由飞行模式
 */
UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISDemoManager : public AActor
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	// 构造函数，初始化组件和默认值
	ACesiumDISDemoManager();
	// 游戏开始时调用，初始化子系统、UI 等
	virtual void BeginPlay() override;
	// 游戏结束时调用，清理资源
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// 每帧更新函数，处理实体超时、UI 刷新等
	virtual void Tick(float DeltaTime) override;

	/**
	 * 获取当前世界的 DemoManager 实例（静态方法）
	 * @param WorldContextObject - 世界上下文对象（通常是任意 Actor）
	 * @return 返回当前世界中的 ACesiumDISDemoManager 实例
	 */
	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Demo", meta = (WorldContext = "WorldContextObject"))
	static ACesiumDISDemoManager* Get(UObject* WorldContextObject);

	/**
	 * 开始监听 DIS 网络（启动 PDU 接收）
	 * @return 成功启动返回 true
	 */
	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	bool StartListening();

	/**
	 * 停止监听 DIS 网络
	 */
	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	void StopListening();

	/**
	 * 清除所有已创建的实体 Actor
	 */
	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	void ClearEntities();

	/**
	 * 获取当前 DIS 仿真状态快照（用于状态面板显示）
	 * @return 返回包含连接状态、实体数量等信息的快照
	 */
	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Demo")
	FCesiumDISStatusSnapshot GetStatusSnapshot() const;

	// 注册实体到管理器（当新实体 PDU 到达时调用）
	void RegisterEntity(FEntityID ID, ACesiumDISEntityActor* Actor);
	// 注销实体（当实体被移除或超时时调用）
	void UnregisterEntity(FEntityID ID);
	// 通知管理器收到了 PDU（用于更新最后接收时间）
	void NotifyPduReceived();

	// DIS 网络监听地址，默认 "0.0.0.0"（监听所有网卡）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Network")
	FString ListenAddress = TEXT("0.0.0.0");

	// DIS UDP 监听端口，范围 1024~65535，默认 3001
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Network", meta = (ClampMin = "1024", ClampMax = "65535"))
	int32 UDPPort = 3001;

	// 是否在 BeginPlay 时自动开始监听
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Network")
	bool bStartListeningOnBeginPlay = false;

	// DIS 演习 ID，范围 0~255，默认 1
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|DIS", meta = (ClampMin = "0", ClampMax = "255"))
	int32 ExerciseID = 1;

	// 实体运动模式（原始 PDU / 航位推算 / 航位推算平滑）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	// 实体超时时间（秒），超过此时间未收到 PDU 则移除实体
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Entity", meta = (ClampMin = "1.0"))
	float EntityTimeoutSeconds = 30.0f;

	// 实体 Actor 的蓝图类（用于在收到实体 PDU 时生成对应的 Actor）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Entity")
	TSubclassOf<ACesiumDISEntityActor> EntityActorClass;

	// DIS 类别枚举映射对象（软引用，用于将 DIS 实体类型映射到 UE 类）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<UDISClassEnumMappings> DISClassEnumMappings;

	// 是否显示状态面板 UI
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|UI")
	bool bShowStatusPanel = true;

	// 是否在 BeginPlay 时自动显示主菜单
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|UI")
	bool bShowMainMenuOnBeginPlay = true;

private:
	// 设置警告信息（显示在状态面板上）
	void SetWarning(const FString& Warning);
	// 显示主菜单 UI
	void ShowMainMenu();
	// 隐藏主菜单 UI
	void HideMainMenu();
	// 处理主菜单确认事件（用户点击确认后应用设置）
	void HandleMainMenuConfirm(const FCesiumDISMainMenuSettings& InSettings);
	// 处理切换主菜单显示/隐藏的快捷键事件
	void HandleToggleMainMenu();
	// 确保战斗 HUD 已创建
	void EnsureCombatHudCreated();
	// 从当前配置生成主菜单设置数据
	FCesiumDISMainMenuSettings MakeMainMenuSettings() const;
	// 创建状态面板 UI
	void CreateStatusPanel();
	// 销毁状态面板 UI
	void DestroyStatusPanel();
	// 创建实体列表面板 UI
	void CreateEntitiesPanel();
	// 销毁实体列表面板 UI
	void DestroyEntitiesPanel();
	// 切换到 UI 输入模式（允许鼠标点击 UI）
	void EnableUiInputMode();
	// 恢复游戏输入模式（恢复游戏操作）
	void RestoreGameInputMode();
	// 应用游戏和 UI 共存的输入模式
	void ApplyGameAndUIInputMode();
	// 绑定键盘快捷键
	void BindKeyboardShortcuts();
	// 处理自由视角快捷键（切换到自由飞行模式）
	void HandleFreeViewShortcut();
	// 处理切换到下一个直接视角快捷键（循环切换实体视角）
	void HandleNextDirectViewShortcut();
	// 处理聚焦选中实体的快捷键
	void HandleFocusShortcut();
	// 获取当前选中实体的 HUD 显示数据
	FCesiumDISEntityHudData GetSelectedEntityHudData() const;
	// 根据 DIS 实体类型解析映射到的 UE 类名
	FString ResolveMappedClassName(const FEntityType& EntityType) const;
	// 将当前运动模式应用到所有实体
	void ApplyMovementModeToEntities();
	// 处理"选择下一个实体"按钮点击事件
	FReply HandleSelectNextEntityClicked();
	// 处理"自由视角"按钮点击事件
	FReply HandleFreeViewClicked();
	// 处理"聚焦选中实体"按钮点击事件
	FReply HandleFocusSelectedEntityClicked();
	// 处理"取消选择实体"按钮点击事件
	FReply HandleDeselectEntityClicked();
	// 处理"停止监听"按钮点击事件
	FReply HandleStopListeningClicked();
	// 处理"清除所有实体"按钮点击事件
	FReply HandleClearEntitiesClicked();
	// 应用相机灵敏度值到相机控制组件
	void ApplySensitivityValues();
	// 应用可视化设置（图标、标签等）到所有实体
	void ApplyVisualizationSettingsToEntities();

	// PDU 处理器对象（来自 GRILL DIS 插件，负责解析 DIS PDU 数据）
	UPROPERTY(Transient)
	TObjectPtr<UPDUProcessor> PduProcessor = nullptr;

	// 网络子系统对象（负责 UDP 网络通信）
	UPROPERTY(Transient)
	TObjectPtr<UCesiumDISNetworkSubsystem> NetworkSubsystem = nullptr;

	// DIS 游戏管理器对象（来自 GRILL DIS 插件，管理 DIS 仿真核心逻辑）
	UPROPERTY(Transient)
	TObjectPtr<ADISGameManager> DISGameManager = nullptr;

	// 相机控制组件（用于环绕、缩放等相机操作）
	UPROPERTY(VisibleAnywhere, Category = "Cesium DIS|Camera")
	TObjectPtr<UCesiumDISCameraRigComponent> CameraRig = nullptr;

	// 飞机相机服务对象（用于跟随特定飞机实体的相机）
	UPROPERTY(Transient)
	TObjectPtr<UCesiumDISAircraftCameraService> AircraftCameraService = nullptr;

	// 实体 Actor 映射表（DIS 实体 ID -> Actor 对象）
	UPROPERTY(Transient)
	TMap<FEntityID, TObjectPtr<ACesiumDISEntityActor>> EntityActors;

	// 主菜单 Slate 控件的智能指针
	TSharedPtr<SCesiumDISMainMenu> MainMenuWidget;
	// 状态面板 Slate 控件的智能指针
	TSharedPtr<SWidget> StatusPanelWidget;
	// 实体列表面板 Slate 控件的智能指针
	TSharedPtr<SWidget> EntitiesPanelWidget;
	// 选中实体详情面板 Slate 控件的智能指针
	TSharedPtr<SWidget> SelectedEntityPanelWidget;

	// 实体列表项数据数组（用于 UI 列表显示）
	TArray<TSharedPtr<FEntityListItemData>> EntityListItems;
	// 实体列表视图控件的智能指针
	TSharedPtr<SListView<TSharedPtr<FEntityListItemData>>> EntityListViewWidget;
	// 上次刷新时的实体键集合（用于检测实体列表是否需要刷新）
	TSet<FString> LastEntityKeySet;

	/**
	 * 生成实体列表行的回调函数（Slate 列表视图需要）
	 * @param Item - 当前列表项数据
	 * @param OwnerTable - 所属的表格视图
	 * @return 返回生成的表格行控件
	 */
	TSharedRef<ITableRow> HandleGenerateEntityListRow(
		TSharedPtr<FEntityListItemData> Item,
		const TSharedRef<STableViewBase>& OwnerTable);
	// 实体列表选中项变化回调
	void HandleEntityListSelectionChanged(TSharedPtr<FEntityListItemData> NewSelection, ESelectInfo::Type SelectInfo);
	// 实体列表项双击回调
	void HandleEntityListDoubleClicked(TSharedPtr<FEntityListItemData> Item);
	// 刷新实体列表项数据
	void RefreshEntityListItems();

	// 显示选中实体详情面板
	void ShowSelectedEntityPanel();
	// 隐藏选中实体详情面板
	void HideSelectedEntityPanel();
	// 清除飞机相机预览
	void ClearAircraftCameraPreview();
	// 请求飞机相机预览（跟随指定实体）
	void RequestAircraftCameraPreview(const FEntityID& EntityID);

	/** 关闭 Cesium 瓦片集的物理网格（粗糙 LOD 会阻挡自由飞行） */
	void DisableTilesetPhysicsMeshes();

	/** 使被操控的 DynamicPawn 忽略世界碰撞并使用手动速度 */
	void ConfigureFreeFlightPawn(APawn* Pawn);

	/** 通过无碰撞传送实现 WASDQE 手动飞行移动 */
	void ApplyManualFreeFlightMovement(float DeltaTime);

	/** 查询 Pawn 经纬度位置的 Cesium 地形高度（异步，精确） */
	void RequestTerrainHeightSample(APawn* Pawn);

	/** 如果 Pawn 低于上次采样的地形高度，则将 Pawn 向上推 */
	void ClampPawnAboveTerrain(APawn* Pawn);

	// 是否已调整 Pawn 碰撞设置
	bool bPawnCollisionAdjusted = false;
	// 是否已关闭瓦片集物理网格
	bool bTilesetPhysicsDisabled = false;
	// 瓦片集物理关闭的重试计时器（秒）
	float TilesetPhysicsRetrySeconds = 0.0f;
	// 自由飞行速度（厘米/秒）
	float FreeFlightSpeed = 500000.0f;
	// 地形高度采样的重试计时器（秒）
	float TerrainSampleRetrySeconds = 0.0f;
	// 缓存的地形高度（米）
	float CachedTerrainHeightMeters = 0.0f;
	// 是否已有缓存的地形高度
	bool bHasCachedTerrainHeight = false;
	// 是否有正在进行的异步地形采样请求
	bool bTerrainSamplePending = false;
	/** 相机离采样地形的最小高度（米） */
	float MinTerrainClearanceMeters = 5.0f;

	// 是否显示实体图标
	bool bShowIcons = true;
	// 图标显示距离阈值（米）
	float IconDistanceThresholdMeters = 1000.0f;

	// 当前相机环绕灵敏度
	float CurrentOrbitSensitivity = 1.0f;
	// 当前相机缩放灵敏度
	float CurrentZoomSensitivity = 500.0f;
	// 上次收到 PDU 时的世界时间（秒）
	float LastPduWorldTime = -1.0f;
	// 最近的警告信息文本
	FString LastWarning;
	// 当前选中的实体 ID
	FEntityID SelectedEntityID;
	// 是否有选中的实体
	bool bHasSelectedEntity = false;
	// 预览飞机相机的实体 ID
	FEntityID PreviewAircraftEntityID;
	// 是否正在预览飞机相机
	bool bHasPreviewAircraftCamera = false;
	// 是否已进入仿真模式（用户通过主菜单确认后为 true）
	bool bHasEnteredSimulation = false;
};
