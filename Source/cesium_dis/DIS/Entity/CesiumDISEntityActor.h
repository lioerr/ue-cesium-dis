// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含相机类型定义头文件（ECesiumDISEntityViewMode）
#include "CesiumDISCameraTypes.h"
// 包含 Actor 基类头文件
#include "GameFramework/Actor.h"
// 包含实体 HUD 数据头文件
#include "CesiumDISAircraftCameraTypes.h"
#include "CesiumDISEntityHudData.h"
// 包含视觉配置文件头文件
#include "CesiumDISVisualProfile.h"
// 包含 DIS PDU 主包含文件
#include "PDUMasterInclude.h"
// 包含 DIS 接口头文件
#include "DISInterface.h"
// 包含 DIS 接收组件头文件
#include "DISReceiveComponent.h"
// 包含生成的反射代码头文件
#include "CesiumDISEntityActor.generated.h"

// 前置声明：Cesium 地球锚点组件
class UCesiumDISAircraftCameraComponent;
class UTextureRenderTarget2D;
class UCesiumGlobeAnchorComponent;
// 前置声明：轨迹组件
class UCesiumDISTrailComponent;
// 前置声明：相机组件
class UCameraComponent;
// 前置声明：弹簧臂组件
class USpringArmComponent;
// 前置声明：静态网格体组件
class UStaticMeshComponent;
// 前置声明：骨骼网格体组件
class USkeletalMeshComponent;
// 前置声明：控件组件
class UWidgetComponent;
// 前置声明：实体标签控件
class UCesiumDISEntityLabelWidget;
// 前置声明：实体图标控件
class UCesiumDISEntityIconWidget;

/**
 * DIS 实体 Actor 基类
 * 继承自 AActor 和 IDISInterface，是所有 DIS 实体（飞机、地面单位等）的基类
 * 负责接收 DIS PDU 数据、更新实体位置和姿态、管理视觉效果和 HUD 显示
 * 集成 Cesium 地球锚点组件用于地理坐标定位
 * 支持相机跟随、轨迹记录、标签/图标显示等功能
 */
struct FCesiumDISAircraftCameraSlotRuntime
{
	FGuid SlotId;
	TObjectPtr<UCesiumDISAircraftCameraComponent> Component = nullptr;
	ECesiumDISAircraftCameraSlotStatus Status = ECesiumDISAircraftCameraSlotStatus::Inactive;
	FString LastError;
};

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISEntityActor : public AActor, public IDISInterface
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	// 构造函数
	ACesiumDISEntityActor();
	// 游戏开始回调
	virtual void BeginPlay() override;
	// 游戏结束回调
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// 每帧更新回调
	virtual void Tick(float DeltaTime) override;

	/**
	 * 从实体状态 PDU 初始化实体
	 * @param Pdu - DIS 实体状态 PDU
	 */
	virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu);

	// === IDISInterface 实现 ===

	// 获取 Actor 的 DIS 接收组件
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL DIS")
	UDISReceiveComponent* GetActorDISReceiveComponent();
	virtual UDISReceiveComponent* GetActorDISReceiveComponent_Implementation() override
	{ return GrDISReceiveComponent; }

	// 获取 Actor 的 DIS 发送组件（本实体不发送，返回 nullptr）
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL DIS")
	UDISSendComponent* GetActorDISSendComponent();
	virtual UDISSendComponent* GetActorDISSendComponent_Implementation() override
	{ return nullptr; }

	// 获取实体 ID
	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	FEntityID GetEntityID() const { return EntityID; }

	// 获取实体标记文本
	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	FString GetEntityMarking() const { return Marking; }

	// 是否正在使用后备视觉效果（未找到匹配的模型时使用简单几何体）
	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	bool IsUsingFallbackVisual() const { return bUsingFallbackVisual; }

	// 获取 GRILL DIS 接收组件
	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	UDISReceiveComponent* GetGrDISReceiveComponent() const { return GrDISReceiveComponent; }

	// 获取最近的实体状态 PDU
	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	const FEntityStatePDU& GetMostRecentEntityStatePdu() const;

	// 获取势力 ID
	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	EForceID GetForceID() const { return ForceID; }

	// 设置选中状态
	void SetSelected(bool bSelected);

	// 获取 HUD 显示数据
	FCesiumDISEntityHudData GetHudData(float CurrentWorldTime) const;

	// 应用相机视角模式
	void ApplyCameraViewMode(ECesiumDISEntityViewMode ViewMode);

	/**
	 * 设置可视化选项
	 * @param bInShowLabels - 是否显示标签
	 * @param bInShowTrails - 是否显示轨迹
	 * @param MaxTrailPoints - 最大轨迹点数
	 * @param bInShowIcons - 是否显示图标
	 * @param InIconDistanceThresholdMeters - 图标切换距离阈值（米）
	 */
	void SetVisualizationOptions(
		bool bInShowLabels,
		bool bInShowTrails,
		int32 MaxTrailPoints,
		bool bInShowIcons = true,
		float InIconDistanceThresholdMeters = 1000.0f);

	// 添加相机环绕输入（偏航和俯仰增量）
	void AddCameraOrbitInput(float YawDelta, float PitchDelta);
	// 添加相机缩放输入
	void AddCameraZoomInput(float ZoomDelta);

	void SetCameraViewEnabled(bool bEnabled);
	bool IsCameraViewEnabled() const { return bCameraViewEnabled; }
	void SetActiveCameraTabIndex(int32 InIndex);
	int32 GetActiveCameraTabIndex() const { return ActiveCameraTabIndex; }
	int32 GetCameraSlotCount() const { return AircraftCameraSlots.Num(); }
	UTextureRenderTarget2D* GetCameraSlotRenderTarget(int32 SlotIndex) const;
	ECesiumDISAircraftCameraSlotStatus GetCameraSlotStatus(int32 SlotIndex) const;
	FString GetCameraSlotLastError(int32 SlotIndex) const;
	TArray<FCesiumDISAircraftCameraSlotRuntime>& GetCameraSlotsMutable() { return AircraftCameraSlots; }
	const TArray<FCesiumDISAircraftCameraSlotRuntime>& GetCameraSlots() const { return AircraftCameraSlots; }
	void RebuildCameraSlots(const FCesiumDISAircraftCameraGlobalSettings& Settings);
	void StopAllCameraSlots();
	void DestroyCameraSlots();

	// 单次更新最大移动距离（米），超过此值视为跳跃
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement", meta = (ClampMin = "0.0"))
	float MaxSingleUpdateMeters = 50000.0f;

	// 实体运动模式
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	// 相机环绕偏航角（度）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera")
	float CameraOrbitYawDegrees = 0.0f;

	// 相机环绕俯仰角（度）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera")
	float CameraOrbitPitchDegrees = -18.0f;

	// 相机环绕距离
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera")
	float CameraOrbitDistance = 1600.0f;

	// 环绕旋转灵敏度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "0.1"))
	float OrbitRotationSensitivity = 1.0f;

	// 缩放灵敏度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "0.1"))
	float ZoomSensitivity = 500.0f;

protected:
	// 根场景组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	// 静态网格体组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// 骨骼网格体组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;

	// 标签控件组件（显示实体标记文本）
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWidgetComponent> LabelWidgetComponent;

	// 图标控件组件（远距离显示图标）
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWidgetComponent> IconWidgetComponent;

	// Cesium 地球锚点组件（用于经纬高坐标定位）
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCesiumGlobeAnchorComponent> GlobeAnchor;

	// 弹簧臂组件（相机跟随用）
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	// 跟随相机组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	// GRILL DIS 接收组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UDISReceiveComponent> GrDISReceiveComponent;

	// 轨迹组件（记录实体移动轨迹）
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCesiumDISTrailComponent> TrailComponent;

	// 选中指示器（静态网格体组件）
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SelectionIndicator;

	// === 子类可重写的虚函数 ===

	// 应用视觉配置文件
	virtual void ApplyVisualProfile();
	// 每帧特效更新（子类可重写）
	virtual void TickEffects(float DeltaTime) {}

	// === 从 private 提升到 protected 供子类访问 ===

	// 实体 ID
	FEntityID EntityID;
	// 实体标记文本
	FString Marking;
	// 势力 ID
	EForceID ForceID = EForceID::Other;
	// 视觉配置文件
	FCesiumDISVisualProfile VisualProfile;
	// 是否使用后备视觉效果
	bool bUsingFallbackVisual = false;
	// 是否显示轨迹
	bool bShowTrails = false;

private:
	// === GRILL 事件回调 ===

	// 航位推算更新回调
	UFUNCTION()
	void HandleDeadReckoningUpdate(FEntityStatePDU DeadReckonedPdu);

	// 收到实体状态 PDU 回调
	UFUNCTION()
	void HandleReceivedEntityState(FEntityStatePDU Pdu);

	// 收到移除实体 PDU 回调
	UFUNCTION()
	void HandleReceivedRemoveEntity(FRemoveEntityPDU Pdu);

	// 将 PDU 状态应用到 Cesium 坐标
	void ApplyStateToCesium(const FEntityStatePDU& Pdu, bool bAllowJumpReset);
	// 检查是否应该拒绝跳跃（防止瞬移导致的问题）
	bool ShouldRejectJump(const FVector& NewEcefLocation) const;
	// 标记已应用的 ECEF 位置
	void MarkAppliedEcef(const FVector& EcefLocation) { LastAppliedEcef = EcefLocation; bHasAppliedState = true; }
	// 更新跟随相机的变换
	void UpdateFollowCameraTransform(float DeltaTime);
	// 更新标签显示
	void UpdateLabel();
	// 更新远距离视觉效果（图标/模型切换）
	void UpdateDistantVisuals();
	// 设置网格体/图标可见性
	void ApplyMeshIconVisibility(bool bShowModel);
	// 刷新图标控件
	void RefreshIconWidget();
	// 确保 HUD 控件已就绪
	void EnsureHudWidgetsReady();

	/** 当前相机视角模式（用于决定使用相对旋转还是世界旋转） */
	ECesiumDISEntityViewMode CurrentCameraViewMode = ECesiumDISEntityViewMode::FreeFlying;

	/** 是否应显示标签（由设置控制） */
	bool bShowLabels = true;

	// 是否显示图标
	bool bShowIcons = true;
	// 图标切换距离阈值（米）
	float IconDistanceThresholdMeters = 1000.0f;
	// 当前是否显示远距离图标
	bool bShowingDistantIcon = false;
	// 是否使用骨骼网格体视觉
	bool bUsesSkeletalVisual = false;
	// 远距离视觉效果重试计时器（秒）
	float DistantVisualsRetrySeconds = 0.0f;

	/** 相机环绕平滑插值的目标值 */
	float TargetOrbitYawDegrees = 0.0f;       // 目标偏航角
	float TargetOrbitPitchDegrees = -18.0f;   // 目标俯仰角
	float TargetCameraDistance = 1600.0f;     // 目标距离

	/** 跳跃检测状态 */
	FVector LastAppliedEcef = FVector::ZeroVector;  // 上次应用的 ECEF 位置
	bool bHasAppliedState = false;                   // 是否已应用过状态

	/** InitializeFromEntityState 是否已被调用（仅首次 PDU） */
	bool bHasInitialized = false;

	/** 收到最后一个 EntityState PDU 时的世界时间（用于 HUD 显示） */
	float LastEntityStateWorldTime = -1.0f;

	bool bCameraViewEnabled = false;
	int32 ActiveCameraTabIndex = 0;
	TArray<FCesiumDISAircraftCameraSlotRuntime> AircraftCameraSlots;
};
