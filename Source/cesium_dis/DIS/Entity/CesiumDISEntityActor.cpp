// 包含对应的头文件
#include "CesiumDISEntityActor.h"

// 包含 DIS 状态转换器头文件
#include "CesiumDISAircraftCameraComponent.h"
#include "CesiumDISStateConverter.h"
// 包含轨迹组件头文件
#include "CesiumDISTrailComponent.h"
// 包含实体视觉设置头文件
#include "CesiumDISEntityVisualSettings.h"
// 包含 DIS 设置头文件
#include "CesiumDISSettings.h"
// 包含 DIS 演示管理器头文件
#include "CesiumDISDemoManager.h"
// 包含 Cesium 地球锚点组件头文件
#include "CesiumGlobeAnchorComponent.h"
// 包含相机组件头文件
#include "Camera/CameraComponent.h"
// 包含静态网格体组件头文件
#include "Components/StaticMeshComponent.h"
// 包含骨骼网格体组件头文件
#include "Components/SkeletalMeshComponent.h"
// 包含实体标签控件头文件
#include "CesiumDISEntityLabelWidget.h"
// 包含实体图标控件头文件
#include "CesiumDISEntityIconWidget.h"
// 包含控件组件头文件
#include "Components/WidgetComponent.h"
// 包含用户控件头文件
#include "Blueprint/UserWidget.h"
// 包含静态网格体头文件
#include "Engine/StaticMesh.h"
// 包含 2D 纹理头文件
#include "Engine/Texture2D.h"
// 包含弹簧臂组件头文件
#include "GameFramework/SpringArmComponent.h"
// 包含游戏静态工具头文件
#include "Kismet/GameplayStatics.h"
// 包含构造器辅助头文件
#include "UObject/ConstructorHelpers.h"

// 构造函数
ACesiumDISEntityActor::ACesiumDISEntityActor()
{
	// 启用每帧 Tick
	PrimaryActorTick.bCanEverTick = true;

	// 创建根场景组件
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// 创建静态网格体组件（默认使用锥体作为后备模型）
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);                                        // 附加到根组件
	Mesh->SetRelativeScale3D(FVector(120.0f, 60.0f, 30.0f));            // 默认缩放

	// 加载引擎内置锥体网格体作为后备模型
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (ConeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(ConeMesh.Object);
	}

	// 创建骨骼网格体组件
	SkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMesh"));
	SkeletalMesh->SetupAttachment(Root);    // 附加到根组件
	SkeletalMesh->SetVisibility(false);      // 初始不可见

	// 创建标签控件组件（显示实体标记文本）
	LabelWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("LabelWidget"));
	LabelWidgetComponent->SetupAttachment(Root);                                       // 附加到根组件
	LabelWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);                         // 屏幕空间
	LabelWidgetComponent->SetDrawAtDesiredSize(false);                                  // 不使用期望尺寸
	LabelWidgetComponent->SetDrawSize(FVector2D(100.0f, 20.0f));                        // 绘制尺寸
	LabelWidgetComponent->SetVisibility(true);                                          // 初始可见
	LabelWidgetComponent->SetCastShadow(false);                                         // 不投射阴影
	LabelWidgetComponent->SetWidgetClass(UCesiumDISEntityLabelWidget::StaticClass());   // 控件类

	// 创建图标控件组件（远距离显示图标）
	IconWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("IconWidget"));
	IconWidgetComponent->SetupAttachment(Root);                                        // 附加到根组件
	IconWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);                          // 屏幕空间
	IconWidgetComponent->SetDrawAtDesiredSize(false);                                   // 不使用期望尺寸
	IconWidgetComponent->SetDrawSize(FVector2D(32.0f, 32.0f));                          // 绘制尺寸
	IconWidgetComponent->SetVisibility(false);                                          // 初始不可见
	IconWidgetComponent->SetCastShadow(false);                                          // 不投射阴影
	IconWidgetComponent->SetWidgetClass(UCesiumDISEntityIconWidget::StaticClass());     // 控件类

	// 创建 Cesium 地球锚点组件（用于经纬高坐标定位）
	GlobeAnchor = CreateDefaultSubobject<UCesiumGlobeAnchorComponent>(TEXT("CesiumGlobeAnchor"));
	GlobeAnchor->SetAdjustOrientationForGlobeWhenMoving(true);  // 移动时自动调整地球朝向
	GlobeAnchor->SetTeleportWhenUpdatingTransform(true);         // 更新变换时使用传送模式

	// 创建弹簧臂组件（相机跟随用）
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("FollowCameraBoom"));
	CameraBoom->SetupAttachment(Root);                                    // 附加到根组件
	CameraBoom->TargetArmLength = CameraOrbitDistance;                    // 弹簧臂长度
	CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));  // 相对旋转
	CameraBoom->bDoCollisionTest = false;                                 // 不进行碰撞测试

	// 创建跟随相机组件
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);  // 附加到弹簧臂末端

	// === GRILL DIS 接收组件 ===
	GrDISReceiveComponent = CreateDefaultSubobject<UDISReceiveComponent>(TEXT("GrDISReceive"));
	GrDISReceiveComponent->PerformDeadReckoning = true;                    // 启用航位推算
	GrDISReceiveComponent->PerformDeadReckoningSmoothing = true;           // 启用航位推算平滑
	GrDISReceiveComponent->DeadReckoningSmoothingPeriodSeconds = 0.5f;     // 平滑周期0.5秒
	GrDISReceiveComponent->ApplyToOwner = false;                           // 不自动应用到 Actor
	GrDISReceiveComponent->DISTimeoutSeconds = 30.0f;                      // DIS 超时30秒
	GrDISReceiveComponent->DISCullingMode = EDISCullingMode::CullDeadReckoning;  // 剔除模式
	GrDISReceiveComponent->DISCullingDistance = 5000000.0f;                // 剔除距离（约50km）

	// 创建轨迹组件
	TrailComponent = CreateDefaultSubobject<UCesiumDISTrailComponent>(TEXT("DISTrail"));

	// 创建选中指示器（圆柱体，平铺在地面）
	SelectionIndicator = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SelectionIndicator"));
	SelectionIndicator->SetupAttachment(Root);    // 附加到根组件
	// 加载引擎内置圆柱体网格体
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		SelectionIndicator->SetStaticMesh(CylinderMesh.Object);
	}
	SelectionIndicator->SetRelativeScale3D(FVector(2.5f, 2.5f, 0.02f));   // 扁平缩放
	SelectionIndicator->SetRelativeLocation(FVector(0.0f, 0.0f, -2.0f));  // 位置偏移
	SelectionIndicator->SetVisibility(false);                             // 初始不可见
	SelectionIndicator->SetCastShadow(false);                             // 不投射阴影
}

// 游戏开始回调
void ACesiumDISEntityActor::BeginPlay()
{
	Super::BeginPlay();

	// 绑定 GRILL DIS 接收组件的事件回调
	if (GrDISReceiveComponent)
	{
		// 航位推算更新回调
		GrDISReceiveComponent->OnDeadReckoningUpdate.AddDynamic(this, &ACesiumDISEntityActor::HandleDeadReckoningUpdate);
		// 收到实体状态 PDU 回调
		GrDISReceiveComponent->OnReceivedEntityStatePDU.AddDynamic(this, &ACesiumDISEntityActor::HandleReceivedEntityState);
		// 收到移除实体 PDU 回调
		GrDISReceiveComponent->OnReceivedRemoveEntityPDU.AddDynamic(this, &ACesiumDISEntityActor::HandleReceivedRemoveEntity);
	}

	// 强制创建屏幕空间控件，确保标签/图标在任何焦点切换前就能工作
	EnsureHudWidgetsReady();
	UpdateLabel();           // 更新标签显示
	UpdateDistantVisuals();  // 更新远距离视觉效果
}

// 游戏结束回调
void ACesiumDISEntityActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DestroyCameraSlots();

	if (ACesiumDISDemoManager* Manager = ACesiumDISDemoManager::Get(this))
	{
		Manager->UnregisterEntity(EntityID);
	}
	Super::EndPlay(EndPlayReason);
}

// 每帧更新
void ACesiumDISEntityActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateFollowCameraTransform(DeltaTime);  // 更新跟随相机变换
	UpdateLabel();                            // 更新标签显示
	// 远距离视觉效果更新（每0.1秒检查一次）
	DistantVisualsRetrySeconds += DeltaTime;
	if (DistantVisualsRetrySeconds >= 0.1f)
	{
		DistantVisualsRetrySeconds = 0.0f;
		UpdateDistantVisuals();
	}
	TickEffects(DeltaTime);  // 更新特效
	// 注意：航位推算由 ADISGameManager::Tick 在 GrDISReceiveComponent 上调用
	// 此处不需要自定义航位推算或平滑逻辑
}

// 从实体状态 PDU 初始化实体
void ACesiumDISEntityActor::InitializeFromEntityState(const FEntityStatePDU& Pdu)
{
	// 保存实体基本信息
	EntityID = Pdu.EntityID;                       // 实体 ID
	Marking = Pdu.Marking.TrimStartAndEnd();       // 标记文本（去除首尾空白）
	ForceID = Pdu.ForceID;                         // 势力 ID

	// 从视觉设置中解析视觉配置文件
	const UCesiumDISEntityVisualSettings* VisualSettings = GetDefault<UCesiumDISEntityVisualSettings>();
	if (VisualSettings)
	{
		VisualSettings->ResolveVisualProfile(Pdu, VisualProfile);
	}

	// 应用视觉配置
	ApplyVisualProfile();

	// 设置选中指示器颜色（琥珀色）
	if (SelectionIndicator)
	{
		UMaterialInstanceDynamic* SelMat = SelectionIndicator->CreateDynamicMaterialInstance(0);
		if (SelMat)
		{
			SelMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.85f, 0.65f, 0.20f, 1.0f));
		}
	}

	// 应用可视化选项（从设置中读取）
	if (const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>())
	{
		SetVisualizationOptions(
			Settings->Visualization.bShowLabels,                    // 是否显示标签
			Settings->Visualization.bShowTrails,                    // 是否显示轨迹
			Settings->Visualization.MaxTrailPointsPerEntity,        // 最大轨迹点数
			Settings->Visualization.bShowIcons,                     // 是否显示图标
			Settings->Visualization.IconDistanceThresholdMeters);   // 图标距离阈值
	}

	UpdateLabel();           // 更新标签
	UpdateDistantVisuals();  // 更新远距离视觉效果

	// 注册到演示管理器
	if (ACesiumDISDemoManager* Manager = ACesiumDISDemoManager::Get(this))
	{
		Manager->RegisterEntity(EntityID, this);
	}
}

// 航位推算更新回调
void ACesiumDISEntityActor::HandleDeadReckoningUpdate(FEntityStatePDU DeadReckonedPdu)
{
	// 将推算状态应用到 Cesium（不允许跳跃重置）
	ApplyStateToCesium(DeadReckonedPdu, false);
}

// 收到实体状态 PDU 回调
void ACesiumDISEntityActor::HandleReceivedEntityState(FEntityStatePDU Pdu)
{
	// 记录收到 PDU 的世界时间
	LastEntityStateWorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	// 通知演示管理器收到了 PDU
	if (ACesiumDISDemoManager* Manager = ACesiumDISDemoManager::Get(this))
	{
		Manager->NotifyPduReceived();
	}

	// 首次初始化
	if (!bHasInitialized)
	{
		InitializeFromEntityState(Pdu);
		bHasInitialized = true;
		// 首个 PDU 直接跳转，使实体立即出现
		ApplyStateToCesium(Pdu, true);
	}
	else if (MovementMode == ECesiumDISMovementMode::RawPDU
		|| !GrDISReceiveComponent
		|| !GrDISReceiveComponent->PerformDeadReckoning)
	{
		// 在航位推算模式下，位置/姿态仅由 OnDeadReckoningUpdate 驱动
		// 此处应用原始 PDU 会导致 GlobeAnchor 每包跳转，抵消平滑效果
		ApplyStateToCesium(Pdu, true);
	}

	// 在地球位置应用后刷新 HUD，确保屏幕控件正确投影
	UpdateLabel();
	UpdateDistantVisuals();
}

// 收到移除实体 PDU 回调
void ACesiumDISEntityActor::HandleReceivedRemoveEntity(FRemoveEntityPDU Pdu)
{
	Destroy();  // 销毁 Actor
}

// 获取最近的实体状态 PDU
const FEntityStatePDU& ACesiumDISEntityActor::GetMostRecentEntityStatePdu() const
{
	static FEntityStatePDU EmptyPdu;  // 空 PDU（用于组件不存在时的回退）
	return GrDISReceiveComponent ? GrDISReceiveComponent->MostRecentEntityStatePDU : EmptyPdu;
}

// 获取 HUD 显示数据
FCesiumDISEntityHudData ACesiumDISEntityActor::GetHudData(float CurrentWorldTime) const
{
	// 计算距上次更新的秒数
	const float SecondsSinceUpdate = LastEntityStateWorldTime >= 0.0f
		? FMath::Max(CurrentWorldTime - LastEntityStateWorldTime, 0.0f)
		: -1.0f;
	// 从最近的 PDU 创建 HUD 数据
	const FEntityStatePDU& HudPdu = GetMostRecentEntityStatePdu();
	return FCesiumDISEntityHudData::FromEntityState(HudPdu, SecondsSinceUpdate, MovementMode);
}

// 应用相机视角模式
void ACesiumDISEntityActor::ApplyCameraViewMode(ECesiumDISEntityViewMode ViewMode)
{
	CurrentCameraViewMode = ViewMode;  // 保存当前视角模式

	// 在聚焦模式下隐藏标签
	if (LabelWidgetComponent)
	{
		const bool bShouldShow = bShowLabels && ViewMode != ECesiumDISEntityViewMode::Focus;
		LabelWidgetComponent->SetVisibility(bShouldShow);
	}

	UpdateDistantVisuals();  // 更新远距离视觉效果

	if (!CameraBoom)
	{
		return;
	}

	// 根据视角模式设置弹簧臂旋转
	switch (ViewMode)
	{
	case ECesiumDISEntityViewMode::Focus:
	{
		// 聚焦模式：弹簧臂跟随实体朝向
		const FRotator ActorRot = GetActorRotation();
		const FRotator NoRollBase(ActorRot.Pitch, ActorRot.Yaw, 0.0f);  // 去除横滚
		CameraBoom->SetWorldRotation(NoRollBase + FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
	}
	break;
	case ECesiumDISEntityViewMode::FreeFlying:
		// 自由飞行模式：不特殊处理
		break;
	}
}

// 设置可视化选项
void ACesiumDISEntityActor::SetVisualizationOptions(
	bool bInShowLabels,
	bool bInShowTrails,
	int32 MaxTrailPoints,
	bool bInShowIcons,
	float InIconDistanceThresholdMeters)
{
	// 保存可视化选项
	bShowTrails = bInShowTrails;
	bShowLabels = bInShowLabels;
	bShowIcons = bInShowIcons;
	IconDistanceThresholdMeters = FMath::Clamp(InIconDistanceThresholdMeters, 10.0f, 1000000.0f);

	// 更新标签可见性
	if (LabelWidgetComponent)
	{
		const bool bShouldShow = bShowLabels && CurrentCameraViewMode != ECesiumDISEntityViewMode::Focus;
		LabelWidgetComponent->SetVisibility(bShouldShow);
	}

	// 更新轨迹组件
	if (TrailComponent)
	{
		TrailComponent->SetMaxTrailPoints(MaxTrailPoints);
		if (!bInShowTrails)
		{
			TrailComponent->ClearTrail();  // 清除轨迹
		}
	}

	UpdateDistantVisuals();  // 更新远距离视觉效果
}

// 添加相机环绕输入
void ACesiumDISEntityActor::AddCameraOrbitInput(float YawDelta, float PitchDelta)
{
	// 更新目标偏航角
	TargetOrbitYawDegrees += YawDelta * OrbitRotationSensitivity;
	// 更新目标俯仰角（限制在 -85~10 度范围内）
	TargetOrbitPitchDegrees = FMath::Clamp(TargetOrbitPitchDegrees + PitchDelta * OrbitRotationSensitivity, -85.0f, 10.0f);
}

// 添加相机缩放输入
void ACesiumDISEntityActor::AddCameraZoomInput(float ZoomDelta)
{
	// 更新目标距离（限制在 250~12000 范围内）
	TargetCameraDistance = FMath::Clamp(TargetCameraDistance + ZoomDelta * ZoomSensitivity, 250.0f, 12000.0f);
}

// 更新跟随相机变换
void ACesiumDISEntityActor::UpdateFollowCameraTransform(float DeltaTime)
{
	if (!CameraBoom)
	{
		return;
	}

	// 平滑插值到目标值
	CameraOrbitYawDegrees = FMath::FInterpTo(CameraOrbitYawDegrees, TargetOrbitYawDegrees, DeltaTime, 12.0f);
	CameraOrbitPitchDegrees = FMath::FInterpTo(CameraOrbitPitchDegrees, TargetOrbitPitchDegrees, DeltaTime, 12.0f);
	CameraOrbitDistance = FMath::FInterpTo(CameraOrbitDistance, TargetCameraDistance, DeltaTime, 12.0f);

	// 设置弹簧臂长度
	CameraBoom->TargetArmLength = CameraOrbitDistance;

	// 根据视角模式设置弹簧臂旋转
	if (CurrentCameraViewMode == ECesiumDISEntityViewMode::Focus)
	{
		// 聚焦模式：世界旋转（跟随实体朝向 + 环绕偏移）
		const FRotator ActorRot = GetActorRotation();
		const FRotator NoRollBase(ActorRot.Pitch, ActorRot.Yaw, 0.0f);  // 去除横滚
		const FRotator OrbitOffset(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f);
		CameraBoom->SetWorldRotation(NoRollBase + OrbitOffset);
	}
	else
	{
		// 自由飞行模式：相对旋转
		CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
	}
}

// 应用视觉配置文件
void ACesiumDISEntityActor::ApplyVisualProfile()
{
	// 检查是否有静态网格体或骨骼网格体
	const bool bHasStatic = VisualProfile.StaticMesh != nullptr;
	const bool bHasSkeletal = VisualProfile.SkeletalMesh != nullptr;

	if (bHasStatic && Mesh)
	{
		// 使用静态网格体
		Mesh->SetStaticMesh(VisualProfile.StaticMesh);
		bUsesSkeletalVisual = false;
		bUsingFallbackVisual = false;
	}
	else if (bHasSkeletal && SkeletalMesh)
	{
		// 使用骨骼网格体
		SkeletalMesh->SetSkeletalMeshAsset(VisualProfile.SkeletalMesh);
		bUsesSkeletalVisual = true;
		bUsingFallbackVisual = false;
	}
	else
	{
		// 没有匹配的网格体，使用后备模型（锥体）
		bUsesSkeletalVisual = false;
		bUsingFallbackVisual = true;
	}

	// 设置静态网格体的缩放和旋转
	if (Mesh)
	{
		Mesh->SetRelativeScale3D(FVector(VisualProfile.Scale));
		Mesh->SetRelativeRotation(FRotator(0.0f, VisualProfile.MeshYawOffsetDegrees, 0.0f));
	}

	// 设置骨骼网格体的缩放和旋转
	if (SkeletalMesh)
	{
		SkeletalMesh->SetRelativeScale3D(FVector(VisualProfile.Scale));
		SkeletalMesh->SetRelativeRotation(FRotator(0.0f, VisualProfile.MeshYawOffsetDegrees, 0.0f));
	}

	// 设置标签位置偏移
	if (LabelWidgetComponent)
	{
		LabelWidgetComponent->SetRelativeLocation(VisualProfile.LabelOffset);
	}

	// 设置图标位置偏移（标签上方80cm）
	if (IconWidgetComponent)
	{
		IconWidgetComponent->SetRelativeLocation(VisualProfile.LabelOffset + FVector(0.0f, 0.0f, 80.0f));
	}

	// 刷新图标控件
	RefreshIconWidget();
	bShowingDistantIcon = false;           // 重置远距图标状态
	ApplyMeshIconVisibility(true);         // 显示3D模型
	UpdateDistantVisuals();                // 更新远距离视觉效果
}

// 将 PDU 状态应用到 Cesium 坐标
void ACesiumDISEntityActor::ApplyStateToCesium(const FEntityStatePDU& Pdu, bool bAllowJumpReset)
{
	// 检查 GlobeAnchor 和 PDU 有效性
	if (!GlobeAnchor || !FCesiumDISStateConverter::IsValidEntityState(Pdu))
	{
		return;
	}

	// 如果不允许跳跃重置，检查是否为大幅跳跃
	if (!bAllowJumpReset && ShouldRejectJump(Pdu.EcefLocation))
	{
		return;
	}

	// 移动到 ECEF 位置
	GlobeAnchor->MoveToEarthCenteredEarthFixedPosition(Pdu.EcefLocation);
	// 设置 ESU（东-南-上）旋转
	GlobeAnchor->SetEastSouthUpRotation(FCesiumDISStateConverter::MakeEastSouthUpRotation(Pdu));
	// 标记已应用的 ECEF 位置
	MarkAppliedEcef(Pdu.EcefLocation);

	// 如果启用轨迹，追加轨迹点
	if (bShowTrails && TrailComponent)
	{
		TrailComponent->AppendEcefPoint(Pdu.EcefLocation);
	}
}

// 检查是否应该拒绝跳跃
bool ACesiumDISEntityActor::ShouldRejectJump(const FVector& NewEcefLocation) const
{
	// 如果从未应用过状态，不拒绝
	if (!bHasAppliedState)
	{
		return false;
	}
	// 检查是否为大幅跳跃（超过最大单次更新距离）
	return FCesiumDISStateConverter::IsLargeJump(LastAppliedEcef, NewEcefLocation, MaxSingleUpdateMeters * 100.0f);
}

// 确保 HUD 控件已就绪
void ACesiumDISEntityActor::EnsureHudWidgetsReady()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 确保标签控件已创建
	if (LabelWidgetComponent)
	{
		if (Cast<UCesiumDISEntityLabelWidget>(LabelWidgetComponent->GetUserWidgetObject()) == nullptr)
		{
			if (UCesiumDISEntityLabelWidget* Label =
					CreateWidget<UCesiumDISEntityLabelWidget>(World, UCesiumDISEntityLabelWidget::StaticClass()))
			{
				LabelWidgetComponent->SetWidget(Label);
			}
		}
	}

	// 确保图标控件已创建
	if (IconWidgetComponent)
	{
		if (Cast<UCesiumDISEntityIconWidget>(IconWidgetComponent->GetUserWidgetObject()) == nullptr)
		{
			if (UCesiumDISEntityIconWidget* Icon =
					CreateWidget<UCesiumDISEntityIconWidget>(World, UCesiumDISEntityIconWidget::StaticClass()))
			{
				IconWidgetComponent->SetWidget(Icon);
			}
		}
	}
}

// 更新标签显示
void ACesiumDISEntityActor::UpdateLabel()
{
	if (!LabelWidgetComponent)
	{
		return;
	}

	// 确保 HUD 控件已就绪
	EnsureHudWidgetsReady();

	// 设置标签可见性（聚焦模式下隐藏）
	const bool bShouldShowLabel = bShowLabels && CurrentCameraViewMode != ECesiumDISEntityViewMode::Focus;
	LabelWidgetComponent->SetVisibility(bShouldShowLabel);

	// 更新标签内容和样式
	if (UCesiumDISEntityLabelWidget* LabelWidget = Cast<UCesiumDISEntityLabelWidget>(LabelWidgetComponent->GetUserWidgetObject()))
	{
		// 获取实体名称（优先使用标记文本，回退到 ID 文本）
		const FString EntityName = (GrDISReceiveComponent && !GrDISReceiveComponent->EntityMarking.IsEmpty())
			? GrDISReceiveComponent->EntityMarking
			: FString::Printf(TEXT("%d:%d:%d"), EntityID.Site, EntityID.Application, EntityID.Entity);
		LabelWidget->SetLabelText(EntityName);

		// 设置势力颜色
		const uint8 ForceIdRaw = GrDISReceiveComponent
			? static_cast<uint8>(GrDISReceiveComponent->EntityForceID)
			: static_cast<uint8>(ForceID);
		LabelWidget->SetForceID(ForceIdRaw);

		// 根据文本内容调整标签尺寸
		const FVector2D DesiredSize = LabelWidget->GetDesiredLabelSize();
		LabelWidgetComponent->SetDrawSize(DesiredSize);
	}

	// 根据相机距离调整标签缩放（远处标签更大）
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (APlayerCameraManager* CameraManager = PC ? PC->PlayerCameraManager : nullptr)
		{
			// 计算标签到相机的距离
			const float Distance = FMath::Max(
				FVector::Distance(CameraManager->GetCameraLocation(),
								  LabelWidgetComponent->GetComponentLocation()), 1.0f);
			// 参考距离5000cm
			constexpr float ReferenceDistance = 5000.0f;
			// 缩放因子：0.5~3.0
			const float ScaleFactor = FMath::Clamp(Distance / ReferenceDistance, 0.5f, 3.0f);
			LabelWidgetComponent->SetRelativeScale3D(FVector(ScaleFactor, ScaleFactor, ScaleFactor));
		}
	}
}

// 刷新图标控件
void ACesiumDISEntityActor::RefreshIconWidget()
{
	if (!IconWidgetComponent)
	{
		return;
	}

	// 确保 HUD 控件已就绪
	EnsureHudWidgetsReady();

	// 获取图标纹理（优先使用视觉配置文件中的图标，回退到设置中的默认图标）
	TSoftObjectPtr<UTexture2D> IconSoft = VisualProfile.EntityIcon;
	if (IconSoft.IsNull())
	{
		if (const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>())
		{
			IconSoft = Settings->Visualization.DefaultEntityIcon;
		}
	}

	// 同步加载图标纹理
	UTexture2D* IconTexture = IconSoft.IsNull() ? nullptr : IconSoft.LoadSynchronous();
	// 设置图标纹理和势力颜色
	if (UCesiumDISEntityIconWidget* IconWidget = Cast<UCesiumDISEntityIconWidget>(IconWidgetComponent->GetUserWidgetObject()))
	{
		IconWidget->SetIconTexture(IconTexture);
		const uint8 ForceIdRaw = GrDISReceiveComponent
			? static_cast<uint8>(GrDISReceiveComponent->EntityForceID)
			: static_cast<uint8>(ForceID);
		IconWidget->SetForceID(ForceIdRaw);
		IconWidgetComponent->SetDrawSize(IconWidget->GetDesiredIconSize());
	}
}

// 设置网格体/图标可见性
void ACesiumDISEntityActor::ApplyMeshIconVisibility(bool bShowModel)
{
	bShowingDistantIcon = !bShowModel;  // 记录当前是否显示远距图标

	// 根据使用的网格体类型设置可见性
	if (bUsesSkeletalVisual)
	{
		// 使用骨骼网格体的情况
		if (SkeletalMesh) SkeletalMesh->SetVisibility(bShowModel);
		if (Mesh) Mesh->SetVisibility(false);
	}
	else
	{
		// 使用静态网格体的情况
		if (Mesh) Mesh->SetVisibility(bShowModel);
		if (SkeletalMesh) SkeletalMesh->SetVisibility(false);
	}

	// 图标与模型互斥显示
	if (IconWidgetComponent)
	{
		IconWidgetComponent->SetVisibility(!bShowModel);
		if (!bShowModel)
		{
			RefreshIconWidget();  // 显示图标时刷新
		}
	}
}

// 更新远距离视觉效果（模型/图标切换）
void ACesiumDISEntityActor::UpdateDistantVisuals()
{
	// 聚焦模式下始终显示3D模型
	if (CurrentCameraViewMode == ECesiumDISEntityViewMode::Focus || !bShowIcons)
	{
		ApplyMeshIconVisibility(true);
		return;
	}

	// 计算相机到实体的距离（米）
	float DistanceMeters = 0.0f;
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (APlayerCameraManager* CameraManager = PC->PlayerCameraManager)
		{
			// UE单位为cm，转换为米
			DistanceMeters = FVector::Distance(CameraManager->GetCameraLocation(), GetActorLocation()) * 0.01f;
		}
	}

	// 进入图标的距离阈值和退出图标的距离阈值（带滞后区，避免频繁切换）
	const float EnterIconDistance = IconDistanceThresholdMeters;     // 进入阈值
	const float ExitIconDistance = IconDistanceThresholdMeters * 0.9f;  // 退出阈值（90%）

	// 根据距离决定是否显示图标
	bool bWantIcon = bShowingDistantIcon;
	if (!bShowingDistantIcon && DistanceMeters >= EnterIconDistance)
	{
		bWantIcon = true;   // 超过进入阈值，切换为图标
	}
	else if (bShowingDistantIcon && DistanceMeters < ExitIconDistance)
	{
		bWantIcon = false;  // 低于退出阈值，切换为模型
	}

	// 应用可见性（bWantIcon=true 显示图标，false 显示模型）
	ApplyMeshIconVisibility(!bWantIcon);
}

// 设置选中状态
void ACesiumDISEntityActor::SetSelected(bool bSelected)
{
	if (SelectionIndicator)
	{
		SelectionIndicator->SetVisibility(bSelected);
	}
}

void ACesiumDISEntityActor::SetCameraViewEnabled(bool bEnabled)
{
	bCameraViewEnabled = bEnabled;
}

void ACesiumDISEntityActor::SetActiveCameraTabIndex(int32 InIndex)
{
	ActiveCameraTabIndex = FMath::Clamp(InIndex, 0, FMath::Max(0, AircraftCameraSlots.Num() - 1));
}

UTextureRenderTarget2D* ACesiumDISEntityActor::GetCameraSlotRenderTarget(int32 SlotIndex) const
{
	if (AircraftCameraSlots.IsValidIndex(SlotIndex) && AircraftCameraSlots[SlotIndex].Component)
	{
		return AircraftCameraSlots[SlotIndex].Component->GetRenderTarget();
	}
	return nullptr;
}

void ACesiumDISEntityActor::RebuildCameraSlots(const FCesiumDISAircraftCameraGlobalSettings& Settings)
{
	DestroyCameraSlots();

	for (const FCesiumDISAircraftCameraSlotDefinition& SlotDef : Settings.CameraSlots)
	{
		UCesiumDISAircraftCameraComponent* Comp = NewObject<UCesiumDISAircraftCameraComponent>(this);
		AddInstanceComponent(Comp);
		Comp->RegisterComponent();
		Comp->ApplyConfiguration(SlotDef);
		Comp->SetStreamerId(FString::Printf(
			TEXT("aircraft-%d-%d-%d-%s"),
			EntityID.Site, EntityID.Application, EntityID.Entity,
			*SlotDef.SlotId.ToString(EGuidFormats::Digits)));

		FCesiumDISAircraftCameraSlotRuntime Slot;
		Slot.SlotId = SlotDef.SlotId;
		Slot.Component = Comp;
		Slot.Status = ECesiumDISAircraftCameraSlotStatus::Inactive;
		AircraftCameraSlots.Add(MoveTemp(Slot));
	}
}

void ACesiumDISEntityActor::StopAllCameraSlots()
{
	for (FCesiumDISAircraftCameraSlotRuntime& Slot : AircraftCameraSlots)
	{
		if (Slot.Component)
		{
			Slot.Component->SetPreviewRequested(false);
			Slot.Component->SetStreamSubscriberCount(0);
			Slot.Component->SetCameraEnabled(false);
		}
		Slot.Status = ECesiumDISAircraftCameraSlotStatus::Inactive;
	}
}

ECesiumDISAircraftCameraSlotStatus ACesiumDISEntityActor::GetCameraSlotStatus(int32 SlotIndex) const
{
	if (SlotIndex >= 0 && SlotIndex < AircraftCameraSlots.Num())
	{
		return AircraftCameraSlots[SlotIndex].Status;
	}
	return ECesiumDISAircraftCameraSlotStatus::Inactive;
}

FString ACesiumDISEntityActor::GetCameraSlotLastError(int32 SlotIndex) const
{
	if (SlotIndex >= 0 && SlotIndex < AircraftCameraSlots.Num())
	{
		return AircraftCameraSlots[SlotIndex].LastError;
	}
	return FString();
}

void ACesiumDISEntityActor::DestroyCameraSlots()
{
	StopAllCameraSlots();

	for (FCesiumDISAircraftCameraSlotRuntime& Slot : AircraftCameraSlots)
	{
		if (Slot.Component)
		{
			Slot.Component->DestroyComponent();
		}
	}
	AircraftCameraSlots.Empty();
	ActiveCameraTabIndex = 0;
}
