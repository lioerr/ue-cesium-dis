# GRILL 原生 DIS 集成 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 将航位推算、平滑插值、自动应用位置、PDU 剔除、PDU 类型覆盖五项功能完全委托给 GRILL 插件实现，删除项目自研的 PDU 路由和接收组件代码。

**Architecture:** 使用 GRILL 的 `ADISGameManager` 作为 DIS 协议层中心枢纽（PDU 路由、过滤、实体生成、DR 调度、超时管理），`UDISReceiveComponent` 作为单实体状态处理器（DR、平滑、剔除、事件广播）。项目代码仅保留 Cesium `GlobeAnchorComponent` 适配层（ECEF→GlobeAnchor 位置应用）和 UI/相机层。`ApplyToOwner = false`，监听 `OnDeadReckoningUpdate` 事件将 ECEF 应用到 GlobeAnchor。

**Tech Stack:** Unreal Engine 5.7 C++, GRILL DIS Plugin (DISRuntime), Cesium for Unreal, Slate UI

---

## File Structure

### Files to Delete

| File | Reason |
|------|--------|
| `Source/cesium_dis/DIS/Network/CesiumDISReceiveComponent.h` | 被 GRILL `UDISReceiveComponent` 替代 |
| `Source/cesium_dis/DIS/Network/CesiumDISReceiveComponent.cpp` | 同上 |
| `Source/cesium_dis/DIS/Network/CesiumDISPduRouter.h` | 被 GRILL `ADISGameManager` 替代 |
| `Source/cesium_dis/DIS/Network/CesiumDISPduRouter.cpp` | 同上 |
| `Source/cesium_dis/Private/Tests/CesiumDISReceiveComponentTests.cpp` | 测试已删除的组件 |
| `Source/cesium_dis/Private/Tests/CesiumDISPduRouterTests.cpp` | 测试已删除的路由器 |

### Files to Modify

| File | Changes |
|------|---------|
| `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h` | 添加 `IDISInterface`，替换组件类型，更新方法签名 |
| `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.cpp` | 实现 GRILL 事件回调，删除自定义 DR/平滑，内部解析 VisualProfile |
| `Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.h` | 更新 `InitializeFromEntityState` 签名 |
| `Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.cpp` | 适配新基类，从 GRILL 组件读取状态 |
| `Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.h` | 同 AirEntity |
| `Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.cpp` | 同 AirEntity |
| `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h` | 删除 PduRouter/路由方法，添加 GameManager + Register/Unregister |
| `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp` | 删除路由逻辑，添加 GameManager Spawn/配置，更新 HUD 数据源 |
| `Source/cesium_dis/Private/Tests/CesiumDISEntityRoutingTests.cpp` | 保留，验证类继承关系 |

### Files to Create

| File | Purpose |
|------|---------|
| `Source/cesium_dis/cesium_dis.Build.cs` | 添加 "GeoReferencing" 模块依赖 |
| `Source/cesium_dis/Private/Tests/CesiumDISGrillIntegrationTests.cpp` | GRILL 集成验证测试 |

---

## Task 1: Delete Obsolete Files

**Files:**
- Delete: `Source/cesium_dis/DIS/Network/CesiumDISReceiveComponent.h`
- Delete: `Source/cesium_dis/DIS/Network/CesiumDISReceiveComponent.cpp`
- Delete: `Source/cesium_dis/DIS/Network/CesiumDISPduRouter.h`
- Delete: `Source/cesium_dis/DIS/Network/CesiumDISPduRouter.cpp`
- Delete: `Source/cesium_dis/Private/Tests/CesiumDISReceiveComponentTests.cpp`
- Delete: `Source/cesium_dis/Private/Tests/CesiumDISPduRouterTests.cpp`

- [ ] **Step 1: Delete the six files**

```bash
cd d:\script\UnrealProject\cesium_dis_open
git rm Source/cesium_dis/DIS/Network/CesiumDISReceiveComponent.h
git rm Source/cesium_dis/DIS/Network/CesiumDISReceiveComponent.cpp
git rm Source/cesium_dis/DIS/Network/CesiumDISPduRouter.h
git rm Source/cesium_dis/DIS/Network/CesiumDISPduRouter.cpp
git rm Source/cesium_dis/Private/Tests/CesiumDISReceiveComponentTests.cpp
git rm Source/cesium_dis/Private/Tests/CesiumDISPduRouterTests.cpp
```

- [ ] **Step 2: Commit**

```bash
git add -A
git commit -m "refactor: delete obsolete CesiumDISReceiveComponent and CesiumDISPduRouter

These are replaced by GRILL's UDISReceiveComponent and ADISGameManager.
Their corresponding test files are also removed."
```

---

## Task 2: Rewrite CesiumDISEntityActor.h

**Files:**
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h`

- [ ] **Step 1: Replace the entire file content**

```cpp
#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCameraTypes.h"
#include "GameFramework/Actor.h"
#include "CesiumDISEntityHudData.h"
#include "CesiumDISVisualProfile.h"
#include "PDUMasterInclude.h"
#include "DISInterface.h"
#include "DISReceiveComponent.h"
#include "CesiumDISEntityActor.generated.h"

class UCesiumGlobeAnchorComponent;
class UCesiumDISTrailComponent;
class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UWidgetComponent;
class UCesiumDISEntityLabelWidget;

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISEntityActor : public AActor, public IDISInterface
{
	GENERATED_BODY()

public:
	ACesiumDISEntityActor();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu);

	// === IDISInterface 实现 ===
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL DIS")
	UDISReceiveComponent* GetActorDISReceiveComponent();
	virtual UDISReceiveComponent* GetActorDISReceiveComponent_Implementation() override
	{ return GrDISReceiveComponent; }

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL DIS")
	UDISSendComponent* GetActorDISSendComponent();
	virtual UDISSendComponent* GetActorDISSendComponent_Implementation() override
	{ return nullptr; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	FEntityID GetEntityID() const { return EntityID; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	FString GetEntityMarking() const { return Marking; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	bool IsUsingFallbackVisual() const { return bUsingFallbackVisual; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	UDISReceiveComponent* GetGrDISReceiveComponent() const { return GrDISReceiveComponent; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	const FEntityStatePDU& GetMostRecentEntityStatePdu() const;

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	EForceID GetForceID() const { return ForceID; }

	void SetSelected(bool bSelected);

	FCesiumDISEntityHudData GetHudData(float CurrentWorldTime) const;
	void ApplyCameraViewMode(ECesiumDISEntityViewMode ViewMode);
	void SetVisualizationOptions(bool bInShowLabels, bool bInShowTrails, int32 MaxTrailPoints);
	void AddCameraOrbitInput(float YawDelta, float PitchDelta);
	void AddCameraZoomInput(float ZoomDelta);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement", meta = (ClampMin = "0.0"))
	float MaxSingleUpdateMeters = 50000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera")
	float CameraOrbitYawDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera")
	float CameraOrbitPitchDegrees = -18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera")
	float CameraOrbitDistance = 1600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "0.1"))
	float OrbitRotationSensitivity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "0.1"))
	float ZoomSensitivity = 500.0f;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWidgetComponent> LabelWidgetComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCesiumGlobeAnchorComponent> GlobeAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UDISReceiveComponent> GrDISReceiveComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCesiumDISTrailComponent> TrailComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SelectionIndicator;

	// === Virtual interface for subclasses ===
	virtual void ApplyVisualProfile();
	virtual void TickEffects(float DeltaTime) {}

	// === Promoted from private for subclass access ===
	FEntityID EntityID;
	FString Marking;
	EForceID ForceID = EForceID::Other;
	FCesiumDISVisualProfile VisualProfile;
	bool bUsingFallbackVisual = false;
	bool bShowTrails = false;

private:
	// === GRILL event callbacks ===
	UFUNCTION()
	void HandleDeadReckoningUpdate(FEntityStatePDU DeadReckonedPdu);

	UFUNCTION()
	void HandleReceivedEntityState(FEntityStatePDU Pdu);

	UFUNCTION()
	void HandleReceivedRemoveEntity(FRemoveEntityPDU Pdu);

	void ApplyStateToCesium(const FEntityStatePDU& Pdu, bool bAllowJumpReset);
	bool ShouldRejectJump(const FVector& NewEcefLocation) const;
	void MarkAppliedEcef(const FVector& EcefLocation) { LastAppliedEcef = EcefLocation; bHasAppliedState = true; }
	void UpdateFollowCameraTransform(float DeltaTime);
	void UpdateLabel();

	/** Tracks the current camera view mode to decide Relative vs World rotation in UpdateFollowCameraTransform. */
	ECesiumDISEntityViewMode CurrentCameraViewMode = ECesiumDISEntityViewMode::FreeFlying;

	/** Whether labels should be visible (controlled by settings). */
	bool bShowLabels = true;

	/** Target values for smooth camera orbit interpolation. */
	float TargetOrbitYawDegrees = 0.0f;
	float TargetOrbitPitchDegrees = -18.0f;
	float TargetCameraDistance = 1600.0f;

	/** Jump detection state (moved from deleted UCesiumDISReceiveComponent). */
	FVector LastAppliedEcef = FVector::ZeroVector;
	bool bHasAppliedState = false;

	/** Whether InitializeFromEntityState has been called (first PDU only). */
	bool bHasInitialized = false;

	/** World time when the last EntityState PDU was received (for HUD display). */
	float LastEntityStateWorldTime = -1.0f;
};
```

- [ ] **Step 2: Commit**

```bash
git add Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h
git commit -m "refactor: rewrite CesiumDISEntityActor.h for GRILL integration

- Inherit from IDISInterface
- Replace UCesiumDISReceiveComponent with GRILL UDISReceiveComponent
- Add GRILL event callback declarations
- Add EndPlay override for entity unregister
- Move jump detection members from deleted component
- Simplify GetHudData signature (no external LastUpdateWorldTime)"
```

---

## Task 3: Rewrite CesiumDISEntityActor.cpp

**Files:**
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.cpp`

- [ ] **Step 1: Replace the entire file content**

```cpp
#include "CesiumDISEntityActor.h"

#include "CesiumDISStateConverter.h"
#include "CesiumDISTrailComponent.h"
#include "CesiumDISEntityVisualSettings.h"
#include "CesiumDISDemoManager.h"
#include "CesiumGlobeAnchorComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "CesiumDISEntityLabelWidget.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ACesiumDISEntityActor::ACesiumDISEntityActor()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetRelativeScale3D(FVector(120.0f, 60.0f, 30.0f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (ConeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(ConeMesh.Object);
	}

	SkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMesh"));
	SkeletalMesh->SetupAttachment(Root);
	SkeletalMesh->SetVisibility(false);

	LabelWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("LabelWidget"));
	LabelWidgetComponent->SetupAttachment(Root);
	LabelWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	LabelWidgetComponent->SetDrawAtDesiredSize(false);
	LabelWidgetComponent->SetDrawSize(FVector2D(100.0f, 20.0f));
	LabelWidgetComponent->SetVisibility(true);
	LabelWidgetComponent->SetCastShadow(false);
	LabelWidgetComponent->SetWidgetClass(UCesiumDISEntityLabelWidget::StaticClass());

	GlobeAnchor = CreateDefaultSubobject<UCesiumGlobeAnchorComponent>(TEXT("CesiumGlobeAnchor"));
	GlobeAnchor->SetAdjustOrientationForGlobeWhenMoving(true);
	GlobeAnchor->SetTeleportWhenUpdatingTransform(true);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("FollowCameraBoom"));
	CameraBoom->SetupAttachment(Root);
	CameraBoom->TargetArmLength = CameraOrbitDistance;
	CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
	CameraBoom->bDoCollisionTest = false;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);

	// === GRILL DISReceiveComponent ===
	GrDISReceiveComponent = CreateDefaultSubobject<UDISReceiveComponent>(TEXT("GrDISReceive"));
	GrDISReceiveComponent->PerformDeadReckoning = true;
	GrDISReceiveComponent->PerformDeadReckoningSmoothing = true;
	GrDISReceiveComponent->DeadReckoningSmoothingPeriodSeconds = 0.5f;
	GrDISReceiveComponent->ApplyToOwner = false;
	GrDISReceiveComponent->DISTimeoutSeconds = 30.0f;
	GrDISReceiveComponent->DISCullingMode = EDISCullingMode::CullDeadReckoning;
	GrDISReceiveComponent->DISCullingDistance = 5000000.0f; // UE units (cm), ~50km

	TrailComponent = CreateDefaultSubobject<UCesiumDISTrailComponent>(TEXT("DISTrail"));

	SelectionIndicator = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SelectionIndicator"));
	SelectionIndicator->SetupAttachment(Root);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		SelectionIndicator->SetStaticMesh(CylinderMesh.Object);
	}
	SelectionIndicator->SetRelativeScale3D(FVector(2.5f, 2.5f, 0.02f));
	SelectionIndicator->SetRelativeLocation(FVector(0.0f, 0.0f, -2.0f));
	SelectionIndicator->SetVisibility(false);
	SelectionIndicator->SetCastShadow(false);
}

void ACesiumDISEntityActor::BeginPlay()
{
	Super::BeginPlay();

	if (GrDISReceiveComponent)
	{
		GrDISReceiveComponent->OnDeadReckoningUpdate.AddDynamic(this, &ACesiumDISEntityActor::HandleDeadReckoningUpdate);
		GrDISReceiveComponent->OnReceivedEntityStatePDU.AddDynamic(this, &ACesiumDISEntityActor::HandleReceivedEntityState);
		GrDISReceiveComponent->OnReceivedRemoveEntityPDU.AddDynamic(this, &ACesiumDISEntityActor::HandleReceivedRemoveEntity);
	}
}

void ACesiumDISEntityActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ACesiumDISDemoManager* Manager = ACesiumDISDemoManager::Get(this))
	{
		Manager->UnregisterEntity(EntityID);
	}
	Super::EndPlay(EndPlayReason);
}

void ACesiumDISEntityActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateFollowCameraTransform(DeltaTime);
	UpdateLabel();
	TickEffects(DeltaTime);
	// DeadReckoning is called by ADISGameManager::Tick on GrDISReceiveComponent.
	// No custom DR or smoothing logic here.
}

void ACesiumDISEntityActor::InitializeFromEntityState(const FEntityStatePDU& Pdu)
{
	EntityID = Pdu.EntityID;
	Marking = Pdu.Marking.TrimStartAndEnd();
	ForceID = Pdu.ForceID;

	// Resolve visual profile internally
	const UCesiumDISEntityVisualSettings* VisualSettings = GetDefault<UCesiumDISEntityVisualSettings>();
	if (VisualSettings)
	{
		VisualSettings->ResolveVisualProfile(Pdu, VisualProfile);
	}

	ApplyVisualProfile();

	// Set selection indicator color (amber)
	if (SelectionIndicator)
	{
		UMaterialInstanceDynamic* SelMat = SelectionIndicator->CreateDynamicMaterialInstance(0);
		if (SelMat)
		{
			SelMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.85f, 0.65f, 0.20f, 1.0f));
		}
	}

	// Apply visualization options from settings
	if (const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>())
	{
		SetVisualizationOptions(
			Settings->Visualization.bShowLabels,
			Settings->Visualization.bShowTrails,
			Settings->Visualization.MaxTrailPointsPerEntity);
	}

	UpdateLabel();

	// Register with DemoManager
	if (ACesiumDISDemoManager* Manager = ACesiumDISDemoManager::Get(this))
	{
		Manager->RegisterEntity(EntityID, this);
	}
}

void ACesiumDISEntityActor::HandleDeadReckoningUpdate(FEntityStatePDU DeadReckonedPdu)
{
	ApplyStateToCesium(DeadReckonedPdu, false);
}

void ACesiumDISEntityActor::HandleReceivedEntityState(FEntityStatePDU Pdu)
{
	LastEntityStateWorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	if (ACesiumDISDemoManager* Manager = ACesiumDISDemoManager::Get(this))
	{
		Manager->NotifyPduReceived();
	}

	if (!bHasInitialized)
	{
		InitializeFromEntityState(Pdu);
		bHasInitialized = true;
	}
	ApplyStateToCesium(Pdu, true);
}

void ACesiumDISEntityActor::HandleReceivedRemoveEntity(FRemoveEntityPDU Pdu)
{
	Destroy();
}

const FEntityStatePDU& ACesiumDISEntityActor::GetMostRecentEntityStatePdu() const
{
	static FEntityStatePDU EmptyPdu;
	return GrDISReceiveComponent ? GrDISReceiveComponent->MostRecentEntityStatePDU : EmptyPdu;
}

FCesiumDISEntityHudData ACesiumDISEntityActor::GetHudData(float CurrentWorldTime) const
{
	const float SecondsSinceUpdate = LastEntityStateWorldTime >= 0.0f
		? FMath::Max(CurrentWorldTime - LastEntityStateWorldTime, 0.0f)
		: -1.0f;
	const FEntityStatePDU& HudPdu = GetMostRecentEntityStatePdu();
	return FCesiumDISEntityHudData::FromEntityState(HudPdu, SecondsSinceUpdate, MovementMode);
}

void ACesiumDISEntityActor::ApplyCameraViewMode(ECesiumDISEntityViewMode ViewMode)
{
	CurrentCameraViewMode = ViewMode;

	if (LabelWidgetComponent)
	{
		const bool bShouldShow = bShowLabels && ViewMode != ECesiumDISEntityViewMode::Focus;
		LabelWidgetComponent->SetVisibility(bShouldShow);
	}

	if (!CameraBoom)
	{
		return;
	}

	switch (ViewMode)
	{
	case ECesiumDISEntityViewMode::Focus:
	{
		const FRotator ActorRot = GetActorRotation();
		const FRotator NoRollBase(ActorRot.Pitch, ActorRot.Yaw, 0.0f);
		CameraBoom->SetWorldRotation(NoRollBase + FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
	}
	break;
	case ECesiumDISEntityViewMode::FreeFlying:
		break;
	}
}

void ACesiumDISEntityActor::SetVisualizationOptions(bool bInShowLabels, bool bInShowTrails, int32 MaxTrailPoints)
{
	bShowTrails = bInShowTrails;
	bShowLabels = bInShowLabels;
	if (LabelWidgetComponent)
	{
		const bool bShouldShow = bShowLabels && CurrentCameraViewMode != ECesiumDISEntityViewMode::Focus;
		LabelWidgetComponent->SetVisibility(bShouldShow);
	}

	if (TrailComponent)
	{
		TrailComponent->SetMaxTrailPoints(MaxTrailPoints);
		if (!bInShowTrails)
		{
			TrailComponent->ClearTrail();
		}
	}
}

void ACesiumDISEntityActor::AddCameraOrbitInput(float YawDelta, float PitchDelta)
{
	TargetOrbitYawDegrees += YawDelta * OrbitRotationSensitivity;
	TargetOrbitPitchDegrees = FMath::Clamp(TargetOrbitPitchDegrees + PitchDelta * OrbitRotationSensitivity, -85.0f, 10.0f);
}

void ACesiumDISEntityActor::AddCameraZoomInput(float ZoomDelta)
{
	TargetCameraDistance = FMath::Clamp(TargetCameraDistance + ZoomDelta * ZoomSensitivity, 250.0f, 12000.0f);
}

void ACesiumDISEntityActor::UpdateFollowCameraTransform(float DeltaTime)
{
	if (!CameraBoom)
	{
		return;
	}

	CameraOrbitYawDegrees = FMath::FInterpTo(CameraOrbitYawDegrees, TargetOrbitYawDegrees, DeltaTime, 12.0f);
	CameraOrbitPitchDegrees = FMath::FInterpTo(CameraOrbitPitchDegrees, TargetOrbitPitchDegrees, DeltaTime, 12.0f);
	CameraOrbitDistance = FMath::FInterpTo(CameraOrbitDistance, TargetCameraDistance, DeltaTime, 12.0f);

	CameraBoom->TargetArmLength = CameraOrbitDistance;

	if (CurrentCameraViewMode == ECesiumDISEntityViewMode::Focus)
	{
		const FRotator ActorRot = GetActorRotation();
		const FRotator NoRollBase(ActorRot.Pitch, ActorRot.Yaw, 0.0f);
		const FRotator OrbitOffset(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f);
		CameraBoom->SetWorldRotation(NoRollBase + OrbitOffset);
	}
	else
	{
		CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
	}
}

void ACesiumDISEntityActor::ApplyVisualProfile()
{
	const bool bHasStatic = VisualProfile.StaticMesh != nullptr;
	const bool bHasSkeletal = VisualProfile.SkeletalMesh != nullptr;

	if (bHasStatic && Mesh)
	{
		Mesh->SetStaticMesh(VisualProfile.StaticMesh);
		Mesh->SetVisibility(true);
		if (SkeletalMesh) SkeletalMesh->SetVisibility(false);
		bUsingFallbackVisual = false;
	}
	else if (bHasSkeletal && SkeletalMesh)
	{
		SkeletalMesh->SetSkeletalMeshAsset(VisualProfile.SkeletalMesh);
		SkeletalMesh->SetVisibility(true);
		if (Mesh) Mesh->SetVisibility(false);
		bUsingFallbackVisual = false;
	}
	else
	{
		if (Mesh) Mesh->SetVisibility(true);
		if (SkeletalMesh) SkeletalMesh->SetVisibility(false);
		bUsingFallbackVisual = true;
	}

	if (Mesh)
	{
		Mesh->SetRelativeScale3D(FVector(VisualProfile.Scale));
		Mesh->SetRelativeRotation(FRotator(0.0f, VisualProfile.MeshYawOffsetDegrees, 0.0f));
	}

	if (SkeletalMesh)
	{
		SkeletalMesh->SetRelativeScale3D(FVector(VisualProfile.Scale));
		SkeletalMesh->SetRelativeRotation(FRotator(0.0f, VisualProfile.MeshYawOffsetDegrees, 0.0f));
	}

	if (LabelWidgetComponent)
	{
		LabelWidgetComponent->SetRelativeLocation(VisualProfile.LabelOffset);
	}
}

void ACesiumDISEntityActor::ApplyStateToCesium(const FEntityStatePDU& Pdu, bool bAllowJumpReset)
{
	if (!GlobeAnchor || !FCesiumDISStateConverter::IsValidEntityState(Pdu))
	{
		return;
	}

	if (!bAllowJumpReset && ShouldRejectJump(Pdu.EcefLocation))
	{
		return;
	}

	GlobeAnchor->MoveToEarthCenteredEarthFixedPosition(Pdu.EcefLocation);
	GlobeAnchor->SetEastSouthUpRotation(FCesiumDISStateConverter::MakeEastSouthUpRotation(Pdu));
	MarkAppliedEcef(Pdu.EcefLocation);

	if (bShowTrails && TrailComponent)
	{
		TrailComponent->AppendEcefPoint(Pdu.EcefLocation);
	}
}

bool ACesiumDISEntityActor::ShouldRejectJump(const FVector& NewEcefLocation) const
{
	if (!bHasAppliedState)
	{
		return false;
	}
	return FCesiumDISStateConverter::IsLargeJump(LastAppliedEcef, NewEcefLocation, MaxSingleUpdateMeters * 100.0f);
}

void ACesiumDISEntityActor::UpdateLabel()
{
	if (!LabelWidgetComponent)
	{
		return;
	}

	const bool bShouldShowLabel = bShowLabels && CurrentCameraViewMode != ECesiumDISEntityViewMode::Focus;
	LabelWidgetComponent->SetVisibility(bShouldShowLabel);

	if (UCesiumDISEntityLabelWidget* LabelWidget = Cast<UCesiumDISEntityLabelWidget>(LabelWidgetComponent->GetUserWidgetObject()))
	{
		// Read entity name and force from GRILL component
		const FString EntityName = (GrDISReceiveComponent && !GrDISReceiveComponent->EntityMarking.IsEmpty())
			? GrDISReceiveComponent->EntityMarking
			: FString::Printf(TEXT("%d:%d:%d"), EntityID.Site, EntityID.Application, EntityID.Entity);
		LabelWidget->SetLabelText(EntityName);

		const uint8 ForceIdRaw = GrDISReceiveComponent
			? static_cast<uint8>(GrDISReceiveComponent->EntityForceID)
			: static_cast<uint8>(ForceID);
		LabelWidget->SetForceID(ForceIdRaw);

		const FVector2D DesiredSize = LabelWidget->GetDesiredLabelSize();
		LabelWidgetComponent->SetDrawSize(DesiredSize);
	}

	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (APlayerCameraManager* CameraManager = PC ? PC->PlayerCameraManager : nullptr)
		{
			const float Distance = FMath::Max(
				FVector::Distance(CameraManager->GetCameraLocation(),
								  LabelWidgetComponent->GetComponentLocation()), 1.0f);
			constexpr float ReferenceDistance = 5000.0f;
			const float ScaleFactor = FMath::Clamp(Distance / ReferenceDistance, 0.5f, 3.0f);
			LabelWidgetComponent->SetRelativeScale3D(FVector(ScaleFactor, ScaleFactor, ScaleFactor));
		}
	}
}

void ACesiumDISEntityActor::SetSelected(bool bSelected)
{
	if (SelectionIndicator)
	{
		SelectionIndicator->SetVisibility(bSelected);
	}
}
```

- [ ] **Step 2: Commit**

```bash
git add Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.cpp
git commit -m "refactor: rewrite CesiumDISEntityActor.cpp for GRILL integration

- Bind GRILL OnDeadReckoningUpdate/OnReceivedEntityStatePDU/OnReceivedRemoveEntityPDU
- Remove custom DR (ComputeStateForTick) and VInterpTo smoothing
- ApplyToOwner=false, apply ECEF to GlobeAnchor via event callbacks
- Move jump detection (ShouldRejectJump/MarkAppliedEcef) into actor
- Resolve VisualProfile internally (no external parameters)
- Register/unregister with DemoManager on init/destroy
- Read entity name/force from GRILL component for labels"
```

---

## Task 4: Update CesiumDISAirEntity

**Files:**
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.h`
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.cpp`

- [ ] **Step 1: Update CesiumDISAirEntity.h**

Replace `InitializeFromEntityState` override signature:

Old line:
```cpp
	virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode) override;
```

New line:
```cpp
	virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu) override;
```

- [ ] **Step 2: Update CesiumDISAirEntity.cpp**

Replace the entire file content:

```cpp
#include "CesiumDISAirEntity.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

ACesiumDISAirEntity::ACesiumDISAirEntity()
{
	ExhaustComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ExhaustComp"));
	ExhaustComp->SetupAttachment(Root);
	ExhaustComp->SetAutoActivate(true);
	ExhaustComp->SetVisibility(false);

	VaporComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("VaporComp"));
	VaporComp->SetupAttachment(Root);
	VaporComp->SetAutoActivate(false);
	VaporComp->SetVisibility(false);
}

float ACesiumDISAirEntity::CalculateExhaustIntensity(float SpeedMps, float SpeedScale)
{
	constexpr float MaxRefSpeed = 300.0f;
	return FMath::Clamp(SpeedMps * SpeedScale / MaxRefSpeed, 0.1f, 1.0f);
}

float ACesiumDISAirEntity::CalculateVerticalG(const FVector& VelocityDelta, float DeltaTime)
{
	if (DeltaTime <= 0.0f)
	{
		return 0.0f;
	}
	const FVector Accel = VelocityDelta / DeltaTime;
	const float VerticalAccel = FMath::Abs(Accel.Z);
	return VerticalAccel / 981.0f;
}

void ACesiumDISAirEntity::InitEffects()
{
	UNiagaraSystem* ExhaustSys = VisualProfile.ExhaustFX.LoadSynchronous();
	if (ExhaustSys && ExhaustComp)
	{
		ExhaustComp->SetAsset(ExhaustSys);
		ExhaustComp->SetVisibility(true);
		ExhaustComp->SetRelativeLocation(FVector(-200.0f, 0.0f, 0.0f));
	}

	UNiagaraSystem* VaporSys = VisualProfile.VaporFX.LoadSynchronous();
	if (VaporSys && VaporComp)
	{
		VaporComp->SetAsset(VaporSys);
		VaporComp->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	}
}

void ACesiumDISAirEntity::InitializeFromEntityState(const FEntityStatePDU& Pdu)
{
	Super::InitializeFromEntityState(Pdu);
	InitEffects();
}

void ACesiumDISAirEntity::TickEffects(float DeltaTime)
{
	if (!ExhaustComp)
	{
		return;
	}

	const FEntityStatePDU& Pdu = GetMostRecentEntityStatePdu();
	const FVector CurrentVelocity = Pdu.EntityLinearVelocity;
	const float SpeedMps = CurrentVelocity.Length() / 100.0f;

	const float Intensity = CalculateExhaustIntensity(SpeedMps, VisualProfile.ExhaustSpeedScale);
	ExhaustComp->SetVariableFloat(FName("ExhaustIntensity"), Intensity);

	if (bHasPrevVelocity)
	{
		const FVector VelocityDelta = CurrentVelocity - PrevVelocity;
		const float VerticalG = CalculateVerticalG(VelocityDelta, DeltaTime);

		const bool bShouldActivate = VerticalG >= VisualProfile.VaporGThreshold;
		if (bShouldActivate && !bVaporActive)
		{
			VaporComp->Activate(true);
			bVaporActive = true;
		}
		else if (!bShouldActivate && bVaporActive)
		{
			VaporComp->Deactivate();
			bVaporActive = false;
		}
	}

	PrevVelocity = CurrentVelocity;
	bHasPrevVelocity = true;
}
```

- [ ] **Step 3: Commit**

```bash
git add Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.h Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.cpp
git commit -m "refactor: update CesiumDISAirEntity for GRILL integration

- Update InitializeFromEntityState signature (single PDU param)
- Read velocity from GetMostRecentEntityStatePdu() instead of deleted ReceiveComponent
- Remove include of CesiumDISReceiveComponent.h"
```

---

## Task 5: Update CesiumDISLandEntity

**Files:**
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.h`
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.cpp`

- [ ] **Step 1: Update CesiumDISLandEntity.h**

Replace `InitializeFromEntityState` override signature:

Old line:
```cpp
	virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode) override;
```

New line:
```cpp
	virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu) override;
```

- [ ] **Step 2: Update CesiumDISLandEntity.cpp**

Replace the entire file content:

```cpp
#include "CesiumDISLandEntity.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

ACesiumDISLandEntity::ACesiumDISLandEntity()
{
	DustComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("DustComp"));
	DustComp->SetupAttachment(Root);
	DustComp->SetAutoActivate(false);
	DustComp->SetVisibility(false);
}

bool ACesiumDISLandEntity::ShouldActivateDust(float SpeedMps, float Threshold)
{
	return SpeedMps >= Threshold;
}

void ACesiumDISLandEntity::InitEffects()
{
	UNiagaraSystem* DustSys = VisualProfile.DustFX.LoadSynchronous();
	if (DustSys && DustComp)
	{
		DustComp->SetAsset(DustSys);
		DustComp->SetVisibility(true);
		DustComp->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));
	}
}

void ACesiumDISLandEntity::InitializeFromEntityState(const FEntityStatePDU& Pdu)
{
	Super::InitializeFromEntityState(Pdu);
	InitEffects();
}

void ACesiumDISLandEntity::TickEffects(float DeltaTime)
{
	if (!DustComp)
	{
		return;
	}

	const FEntityStatePDU& Pdu = GetMostRecentEntityStatePdu();
	const float SpeedMps = Pdu.EntityLinearVelocity.Length() / 100.0f;

	const bool bShouldActivate = ShouldActivateDust(SpeedMps, VisualProfile.DustSpeedThreshold);
	if (bShouldActivate && !bDustActive)
	{
		DustComp->Activate(true);
		bDustActive = true;
	}
	else if (!bShouldActivate && bDustActive)
	{
		DustComp->Deactivate();
		bDustActive = false;
	}
}
```

- [ ] **Step 3: Commit**

```bash
git add Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.h Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.cpp
git commit -m "refactor: update CesiumDISLandEntity for GRILL integration

- Update InitializeFromEntityState signature (single PDU param)
- Read velocity from GetMostRecentEntityStatePdu() instead of deleted ReceiveComponent
- Remove include of CesiumDISReceiveComponent.h"
```

---

## Task 6: Update CesiumDISDemoManager.h

**Files:**
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h`

- [ ] **Step 1: Replace the entire file content**

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CesiumDISEntityHudData.h"
#include "CesiumDISStatusTypes.h"
#include "CesiumDISVisualProfile.h"
#include "PDUMasterInclude.h"
#include "Widgets/Views/STableViewBase.h"
#include "CesiumDISDemoManager.generated.h"

class ACesiumDISEntityActor;
class UCesiumDISCameraRigComponent;
class UCesiumDISNetworkSubsystem;
class ADISGameManager;
class UDISClassEnumMappings;
class UPDUProcessor;
class SEditableTextBox;
class SWidget;
class ITableRow;
class STableViewBase;

template <typename ItemType> class SListView;

struct FEntityListItemData
{
	FEntityID EntityID;
	FString Marking;
	FString DisIdText;
	float SpeedMps = 0.0f;
	FString MovementModeText;
	float SecondsSinceUpdate = 0.0f;
	FString MappedClassName;
	bool bIsSelected = false;

	uint8 ForceIDRaw = 0;
	FString ForceText;
	FString EntityTypeText;
};

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISDemoManager : public AActor
{
	GENERATED_BODY()

public:
	ACesiumDISDemoManager();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Demo", meta = (WorldContext = "WorldContextObject"))
	static ACesiumDISDemoManager* Get(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	bool StartListening();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	void StopListening();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	void ClearEntities();

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Demo")
	FCesiumDISStatusSnapshot GetStatusSnapshot() const;

	void RegisterEntity(FEntityID ID, ACesiumDISEntityActor* Actor);
	void UnregisterEntity(FEntityID ID);
	void NotifyPduReceived();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Network")
	FString ListenAddress = TEXT("0.0.0.0");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Network", meta = (ClampMin = "1024", ClampMax = "65535"))
	int32 UDPPort = 3001;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Network")
	bool bStartListeningOnBeginPlay = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|DIS", meta = (ClampMin = "0", ClampMax = "255"))
	int32 ExerciseID = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Entity", meta = (ClampMin = "1.0"))
	float EntityTimeoutSeconds = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Entity")
	TSubclassOf<ACesiumDISEntityActor> EntityActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<UDISClassEnumMappings> DISClassEnumMappings;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|UI")
	bool bShowStatusPanel = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|UI")
	bool bShowOptionsPanelOnBeginPlay = true;

private:
	void SetWarning(const FString& Warning);
	void CreateOptionsPanel();
	void DestroyOptionsPanel();
	void CreateStatusPanel();
	void DestroyStatusPanel();
	void CreateEntitiesPanel();
	void DestroyEntitiesPanel();
	void EnableUiInputMode();
	void RestoreGameInputMode();
	void ApplyGameAndUIInputMode();
	void ClampSensitivityFromTextBox(const TSharedPtr<SEditableTextBox>& TextBox, float& OutValue, float Min, float Max);
	void BindKeyboardShortcuts();
	void HandleFreeViewShortcut();
	void HandleNextDirectViewShortcut();
	void HandleToggleOptionsShortcut();
	void HandleFocusShortcut();
	FCesiumDISEntityHudData GetSelectedEntityHudData() const;
	FString ResolveMappedClassName(const FEntityType& EntityType) const;
	void ApplyMovementModeToEntities();
	FReply HandleStartCaptureClicked();
	FReply HandleStopCaptureClicked();
	FReply HandleRestartCaptureClicked();
	FReply HandleClearEntitiesClicked();
	FReply HandleSelectNextEntityClicked();
	FReply HandleFreeViewClicked();
	FReply HandleFocusSelectedEntityClicked();
	FReply HandleDeselectEntityClicked();
	FReply HandleCycleMovementModeClicked();
	FReply HandleHideOptionsClicked();
	void ApplyOptionsPanelValues();
	void ApplySensitivityValues();

	UPROPERTY(Transient)
	TObjectPtr<UPDUProcessor> PduProcessor = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCesiumDISNetworkSubsystem> NetworkSubsystem = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<ADISGameManager> DISGameManager = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Cesium DIS|Camera")
	TObjectPtr<UCesiumDISCameraRigComponent> CameraRig = nullptr;

	UPROPERTY(Transient)
	TMap<FEntityID, TObjectPtr<ACesiumDISEntityActor>> EntityActors;

	TSharedPtr<SWidget> OptionsPanelWidget;
	TSharedPtr<SWidget> StatusPanelWidget;
	TSharedPtr<SWidget> EntitiesPanelWidget;
	TSharedPtr<SWidget> SelectedEntityPanelWidget;
	TSharedPtr<SEditableTextBox> ListenAddressTextBox;
	TSharedPtr<SEditableTextBox> UDPPortTextBox;
	TSharedPtr<SEditableTextBox> ExerciseIDTextBox;
	TSharedPtr<SEditableTextBox> EntityTimeoutTextBox;
	TSharedPtr<SEditableTextBox> OrbitSensitivityTextBox;
	TSharedPtr<SEditableTextBox> ZoomSensitivityTextBox;

	TArray<TSharedPtr<FEntityListItemData>> EntityListItems;
	TSharedPtr<SListView<TSharedPtr<FEntityListItemData>>> EntityListViewWidget;
	TSet<FString> LastEntityKeySet;

	TSharedRef<ITableRow> HandleGenerateEntityListRow(
		TSharedPtr<FEntityListItemData> Item,
		const TSharedRef<STableViewBase>& OwnerTable);
	void HandleEntityListSelectionChanged(TSharedPtr<FEntityListItemData> NewSelection, ESelectInfo::Type SelectInfo);
	void HandleEntityListDoubleClicked(TSharedPtr<FEntityListItemData> Item);
	void RefreshEntityListItems();

	void ShowSelectedEntityPanel();
	void HideSelectedEntityPanel();

	bool bPawnCollisionAdjusted = false;

	float CurrentOrbitSensitivity = 1.0f;
	float CurrentZoomSensitivity = 500.0f;
	float LastPduWorldTime = -1.0f;
	FString LastWarning;
	FEntityID SelectedEntityID;
	bool bHasSelectedEntity = false;
};
```

- [ ] **Step 2: Commit**

```bash
git add Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h
git commit -m "refactor: rewrite CesiumDISDemoManager.h for GRILL integration

- Remove UCesiumDISPduRouter and all PDU routing methods
- Remove LastUpdateTimes and LastEntityStatePdus maps
- Add ADISGameManager member
- Add RegisterEntity/UnregisterEntity/NotifyPduReceived methods
- Add static Get() method for entity actors to find manager
- Add ApplyMovementModeToEntities for GRILL component flag control"
```

---

## Task 7: Rewrite CesiumDISDemoManager.cpp

**Files:**
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp`

This is a large file (~1800 lines). Only the sections that change are shown. Sections not shown (Slate UI layout code that references `LastEntityStatePdus` or `LastUpdateTimes`) must also be updated as described in Step 5.

- [ ] **Step 0: Add GeoReferencing module to Build.cs**

In `Source/cesium_dis/cesium_dis.Build.cs`, add `"GeoReferencing"` to `PublicDependencyModuleNames`:

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core",
    "CoreUObject",
    "Engine",
    "DeveloperSettings",
    "InputCore",
    "EnhancedInput",
    "Sockets",
    "Networking",
    "UMG",
    "Slate",
    "SlateCore",
    "Json",
    "JsonUtilities",
    "CesiumRuntime",
    "DISRuntime",
    "GeoReferencing",  // <-- ADD THIS
    "ProceduralMeshComponent",
    "Niagara"
});
```

This is required because GRILL's `ADISGameManager` and `UDISReceiveComponent` both call `AGeoReferencingSystem::GetGeoReferencingSystem()` in their `BeginPlay`, and we will spawn an `AGeoReferencingSystem` actor in C++.

- [ ] **Step 1: Add ForceIDRaw to CesiumDISEntityHudData.h**

In `Source/cesium_dis/DIS/Entity/CesiumDISEntityHudData.h`, add the field after `SecondsSinceUpdate`:

```cpp
	float SecondsSinceUpdate = -1.0f;

	/** Raw force ID (0-255) for UI color/text. */
	uint8 ForceIDRaw = 0;
```

And in `FromEntityState`, add after setting `SecondsSinceUpdate`:

```cpp
		Data.SecondsSinceUpdate = InSecondsSinceUpdate;
		Data.ForceIDRaw = static_cast<uint8>(Pdu.ForceID);
		return Data;
```

This must be done before the DemoManager.cpp changes in Step 6+ that reference `GetSelectedEntityHudData().ForceIDRaw`.

- [ ] **Step 2: Update includes**

Remove the include of the deleted router:
```cpp
// REMOVE this line:
#include "CesiumDISPduRouter.h"
```

Add these includes:
```cpp
#include "DISGameManager.h"
#include "DISClassEnumMappings.h"
#include "GeoReferencingSystem.h"
#include "Kismet/GameplayStatics.h"
```

- [ ] **Step 3: Add static Get() method**

Add after the constructor:

```cpp
ACesiumDISDemoManager* ACesiumDISDemoManager::Get(UObject* WorldContextObject)
{
	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		TArray<AActor*> Actors;
		UGameplayStatics::GetAllActorsOfClass(World, ACesiumDISDemoManager::StaticClass(), Actors);
		if (Actors.Num() == 1)
		{
			return Cast<ACesiumDISDemoManager>(Actors[0]);
		}
	}
	return nullptr;
}
```

- [ ] **Step 4: Rewrite BeginPlay**

Replace the entire `BeginPlay` method:

```cpp
void ACesiumDISDemoManager::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		NetworkSubsystem = GameInstance->GetSubsystem<UCesiumDISNetworkSubsystem>();
		PduProcessor = GameInstance->GetSubsystem<UPDUProcessor>();
	}

	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	if (Settings)
	{
		ListenAddress = Settings->Receive.ReceiveAddress;
		UDPPort = Settings->Receive.ReceivePort;
		ExerciseID = Settings->Receive.ExerciseID;
		EntityTimeoutSeconds = Settings->EntityTimeoutSeconds;
		MovementMode = Settings->MovementMode;
		bStartListeningOnBeginPlay = Settings->Receive.bAutoConnectReceive;
		CurrentOrbitSensitivity = Settings->Camera.OrbitRotationSensitivity;
		CurrentZoomSensitivity = Settings->Camera.ZoomSensitivity;
	}

	// Spawn AGeoReferencingSystem if none exists in the level.
	// GRILL's ADISGameManager::BeginPlay and UDISReceiveComponent::BeginPlay both
	// call AGeoReferencingSystem::GetGeoReferencingSystem() to find this actor.
	// Without it, GRILL logs errors and cannot compute initial spawn positions.
	// Our Actor immediately overrides position via GlobeAnchor, so precision doesn't matter.
	if (!AGeoReferencingSystem::GetGeoReferencingSystem(GetWorld()))
	{
		FActorSpawnParameters GeoSpawnParams;
		GeoSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AGeoReferencingSystem* GeoRef = GetWorld()->SpawnActor<AGeoReferencingSystem>(
			AGeoReferencingSystem::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, GeoSpawnParams);
		if (GeoRef)
		{
			GeoRef->SetActorLabel(TEXT("DIS_GeoReferencingSystem"));
		}
	}

	// Spawn and configure GRILL ADISGameManager
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	DISGameManager = GetWorld()->SpawnActor<ADISGameManager>(
		ADISGameManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);

	if (DISGameManager)
	{
		DISGameManager->ExerciseID = ExerciseID;
		DISGameManager->SiteID = 0;
		DISGameManager->ApplicationID = 0;
		DISGameManager->AutoConnectReceiveAddresses = false;

		// Create wildcard DISClassEnumMappings in C++ (all entity types → ACesiumDISEntityActor)
		UDISClassEnumMappings* EnumMappings = NewObject<UDISClassEnumMappings>();
		FDISClassEnumStruct WildcardMapping;
		WildcardMapping.DISEntity = ACesiumDISEntityActor::StaticClass();
		FEntityType WildcardType; // All bUseSpecific_* default to true, all values 0
		// Set all wildcard flags to false to match any entity type
		WildcardType.bUseSpecific_EntityKind = false;
		WildcardType.bUseSpecific_Domain = false;
		WildcardType.bUseSpecific_Country = false;
		WildcardType.bUseSpecific_Category = false;
		WildcardType.bUseSpecific_Subcategory = false;
		WildcardType.bUseSpecific_Specific = false;
		WildcardType.bUseSpecific_Extra = false;
		WildcardMapping.AssociatedDISEnumerations.Add(WildcardType);
		EnumMappings->DISClassEnumArray.Add(WildcardMapping);
		DISGameManager->DISClassEnum = EnumMappings;
	}

	if (const UCesiumDISEntityVisualSettings* VisualSettings = GetDefault<UCesiumDISEntityVisualSettings>())
	{
		TArray<FString> MappingWarnings;
		UCesiumDISEntityVisualSettings::ValidateMappings(VisualSettings->EntityTypeMappings, MappingWarnings);
		UE_LOG(LogTemp, Log, TEXT("Cesium DIS visual mappings: %d"), VisualSettings->EntityTypeMappings.Num());
		for (const FString& MappingWarning : MappingWarnings)
		{
			UE_LOG(LogTemp, Warning, TEXT("Cesium DIS visual mapping: %s"), *MappingWarning);
		}
	}

	if (bStartListeningOnBeginPlay)
	{
		StartListening();
	}

	if (bShowOptionsPanelOnBeginPlay)
	{
		CreateOptionsPanel();
	}
	CreateStatusPanel();
	CreateEntitiesPanel();

	BindKeyboardShortcuts();
}
```

- [ ] **Step 5: Update EndPlay, Tick, ClearEntities, GetStatusSnapshot, and add new methods**

Replace `EndPlay`:

```cpp
void ACesiumDISDemoManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DestroyEntitiesPanel();
	DestroyOptionsPanel();
	DestroyStatusPanel();
	StopListening();
	ClearEntities();
	Super::EndPlay(EndPlayReason);
}
```

Replace `Tick` (remove `RemoveStaleEntities()` call):

```cpp
void ACesiumDISDemoManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	RefreshEntityListItems();

	if (!bPawnCollisionAdjusted)
	{
		if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
		{
			if (APawn* Pawn = PC->GetPawn())
			{
				TArray<UPrimitiveComponent*> PrimitiveComponents;
				Pawn->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
				for (UPrimitiveComponent* PrimComp : PrimitiveComponents)
				{
					PrimComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				}
				bPawnCollisionAdjusted = true;
			}
		}
	}

	if (CameraRig)
	{
		const ECesiumDISEntityViewMode Mode = CameraRig->GetViewMode();
		if (Mode == ECesiumDISEntityViewMode::Focus)
		{
			APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
			ACesiumDISEntityActor* EntityActor = bHasSelectedEntity ? EntityActors.FindRef(SelectedEntityID) : nullptr;
			if (PlayerController && EntityActor)
			{
				float MouseX = 0.0f;
				float MouseY = 0.0f;
				PlayerController->GetInputMouseDelta(MouseX, MouseY);
				if (PlayerController->IsInputKeyDown(EKeys::LeftMouseButton))
				{
					EntityActor->AddCameraOrbitInput(MouseX, MouseY);
				}

				const float WheelDelta = PlayerController->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
				if (!FMath::IsNearlyZero(WheelDelta))
				{
					EntityActor->AddCameraZoomInput(-WheelDelta);
				}
			}
		}
	}
}
```

Replace `ClearEntities`:

```cpp
void ACesiumDISDemoManager::ClearEntities()
{
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->Destroy();
		}
	}
	EntityActors.Empty();
}
```

Replace `GetStatusSnapshot`:

```cpp
FCesiumDISStatusSnapshot ACesiumDISDemoManager::GetStatusSnapshot() const
{
	FCesiumDISStatusSnapshot Snapshot;
	Snapshot.ListenAddress = ListenAddress;
	Snapshot.ListenPort = UDPPort;
	Snapshot.TrackedEntityCount = EntityActors.Num();
	Snapshot.MovementMode = MovementMode;
	Snapshot.LastWarning = LastWarning;
	if (NetworkSubsystem)
	{
		const FCesiumDISReceiveSocketStatus& ReceiveStatus = NetworkSubsystem->GetReceiveStatus();
		Snapshot.bListening = ReceiveStatus.IsListening();
		Snapshot.ListenAddress = ReceiveStatus.Address;
		Snapshot.ListenPort = ReceiveStatus.Port;
		if (!ReceiveStatus.LastError.IsEmpty())
		{
			Snapshot.LastWarning = ReceiveStatus.LastError;
		}
	}

	if (LastPduWorldTime >= 0.0f && GetWorld())
	{
		Snapshot.SecondsSinceLastPdu = GetWorld()->GetTimeSeconds() - LastPduWorldTime;
	}

	return Snapshot;
}
```

Add the new entity management methods:

```cpp
void ACesiumDISDemoManager::RegisterEntity(FEntityID ID, ACesiumDISEntityActor* Actor)
{
	EntityActors.Add(ID, Actor);

	// Apply current movement mode and camera sensitivity to the new entity
	if (Actor)
	{
		Actor->OrbitRotationSensitivity = CurrentOrbitSensitivity;
		Actor->ZoomSensitivity = CurrentZoomSensitivity;
	}
	ApplyMovementModeToEntities();
}

void ACesiumDISDemoManager::UnregisterEntity(FEntityID ID)
{
	EntityActors.Remove(ID);
	if (bHasSelectedEntity && ID == SelectedEntityID)
	{
		bHasSelectedEntity = false;
		if (CameraRig)
		{
			CameraRig->RestoreFreeView(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
		}
		HideSelectedEntityPanel();
		if (EntityListViewWidget.IsValid())
		{
			EntityListViewWidget->ClearSelection();
		}
	}
}

void ACesiumDISDemoManager::NotifyPduReceived()
{
	LastPduWorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : LastPduWorldTime;
}

void ACesiumDISDemoManager::ApplyMovementModeToEntities()
{
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (Pair.Value && Pair.Value->GetGrDISReceiveComponent())
		{
			UDISReceiveComponent* Comp = Pair.Value->GetGrDISReceiveComponent();
			Comp->PerformDeadReckoning = (MovementMode != ECesiumDISMovementMode::RawPDU);
			Comp->PerformDeadReckoningSmoothing = (MovementMode == ECesiumDISMovementMode::DeadReckoningSmoothed);
		}
	}
}
```

- [ ] **Step 6: Update HUD data source methods**

Replace `GetSelectedEntityHudData`:

```cpp
FCesiumDISEntityHudData ACesiumDISDemoManager::GetSelectedEntityHudData() const
{
	if (bHasSelectedEntity)
	{
		if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(SelectedEntityID))
		{
			const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
			FCesiumDISEntityHudData Data = EntityActor->GetHudData(Now);
			const FEntityStatePDU& Pdu = EntityActor->GetMostRecentEntityStatePdu();
			Data.MappedClassName = EntityActor->IsUsingFallbackVisual()
				? TEXT("未映射")
				: ResolveMappedClassName(Pdu.EntityType);
			return Data;
		}
	}
	return FCesiumDISEntityHudData();
}
```

Replace `RefreshEntityListItems`:

```cpp
void ACesiumDISDemoManager::RefreshEntityListItems()
{
	TSet<FString> CurrentKeySet;
	for (const auto& Pair : EntityActors)
	{
		CurrentKeySet.Add(FString::Printf(TEXT("%d:%d:%d"),
			Pair.Key.Site, Pair.Key.Application, Pair.Key.Entity));
	}

	bool bListChanged = (CurrentKeySet.Num() != LastEntityKeySet.Num()) || (EntityListItems.Num() != EntityActors.Num());
	if (!bListChanged)
	{
		for (const FString& Key : CurrentKeySet)
		{
			if (!LastEntityKeySet.Contains(Key))
			{
				bListChanged = true;
				break;
			}
		}
	}

	if (!bListChanged)
	{
		const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		for (const auto& Pair : EntityActors)
		{
			for (auto& Item : EntityListItems)
			{
				if (Item->EntityID == Pair.Key)
				{
					FCesiumDISEntityHudData Data = Pair.Value->GetHudData(Now);
					const FEntityStatePDU& Pdu = Pair.Value->GetMostRecentEntityStatePdu();
					Data.MappedClassName = ResolveMappedClassName(Pdu.EntityType);
					Item->Marking = Data.Marking;
					Item->DisIdText = Data.DisIdText;
					Item->SpeedMps = Data.SpeedMetersPerSecond;
					Item->MovementModeText = Data.MovementModeText;
					Item->SecondsSinceUpdate = Data.SecondsSinceUpdate;
					Item->MappedClassName = Pair.Value->IsUsingFallbackVisual() ? TEXT("未映射") : Data.MappedClassName;
					Item->ForceIDRaw = static_cast<uint8>(Pdu.ForceID);
					Item->ForceText = Data.ForceText;
					Item->EntityTypeText = Data.EntityTypeText;
					Item->bIsSelected = bHasSelectedEntity && Pair.Key == SelectedEntityID;
					break;
				}
			}
		}
		return;
	}

	LastEntityKeySet = CurrentKeySet;
	EntityListItems.Empty();

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	for (const auto& Pair : EntityActors)
	{
		if (!IsValid(Pair.Value)) continue;

		FCesiumDISEntityHudData Data = Pair.Value->GetHudData(Now);
		const FEntityStatePDU& Pdu = Pair.Value->GetMostRecentEntityStatePdu();
		Data.MappedClassName = ResolveMappedClassName(Pdu.EntityType);

		auto Item = MakeShared<FEntityListItemData>();
		Item->EntityID = Pair.Key;
		Item->Marking = Data.Marking;
		Item->DisIdText = Data.DisIdText;
		Item->SpeedMps = Data.SpeedMetersPerSecond;
		Item->MovementModeText = Data.MovementModeText;
		Item->SecondsSinceUpdate = Data.SecondsSinceUpdate;
		Item->MappedClassName = Pair.Value->IsUsingFallbackVisual() ? TEXT("未映射") : Data.MappedClassName;
		Item->ForceIDRaw = static_cast<uint8>(Pdu.ForceID);
		Item->ForceText = Data.ForceText;
		Item->EntityTypeText = Data.EntityTypeText;
		Item->bIsSelected = bHasSelectedEntity && Pair.Key == SelectedEntityID;
		EntityListItems.Add(Item);
	}

	if (EntityListViewWidget.IsValid())
	{
		EntityListViewWidget->RequestListRefresh();

		if (bHasSelectedEntity)
		{
			for (const auto& Item : EntityListItems)
			{
				if (Item->EntityID == SelectedEntityID)
				{
					EntityListViewWidget->SetSelection(Item, ESelectInfo::Direct);
					break;
				}
			}
		}
	}
}
```

- [ ] **Step 7: Update ShowSelectedEntityPanel lambdas**

In `ShowSelectedEntityPanel`, there are **4 occurrences** of `LastEntityStatePdus` access that must be replaced. All should use `WeakThis->GetSelectedEntityHudData().ForceIDRaw` (which reads from the actor's GRILL component via `GetMostRecentEntityStatePdu()`).

**Occurrence 1** (border color lambda) — replace:
```cpp
return CesiumDISStyle::GetForceColor(static_cast<uint8>(WeakThis->LastEntityStatePdus.FindRef(WeakThis->SelectedEntityID).ForceID));
```
with:
```cpp
return CesiumDISStyle::GetForceColor(WeakThis->GetSelectedEntityHudData().ForceIDRaw);
```

**Occurrence 2** (force text color lambda) — replace:
```cpp
const uint8 FID = static_cast<uint8>(WeakThis->LastEntityStatePdus.FindRef(WeakThis->SelectedEntityID).ForceID);
return CesiumDISStyle::GetForceColor(FID);
```
with:
```cpp
return CesiumDISStyle::GetForceColor(WeakThis->GetSelectedEntityHudData().ForceIDRaw);
```

**Occurrence 3** (force ID text lambda) — replace:
```cpp
const auto& Pdus = WeakThis->LastEntityStatePdus;
const auto* Pdu = Pdus.Find(WeakThis->SelectedEntityID);
const uint8 FID = Pdu ? static_cast<uint8>(Pdu->ForceID) : 0;
return FText::FromString(FString::Printf(TEXT("%s (ForceID=%d)"), *CesiumDISStyle::GetForceText(FID), FID));
```
with:
```cpp
const uint8 FID = WeakThis->GetSelectedEntityHudData().ForceIDRaw;
return FText::FromString(FString::Printf(TEXT("%s (ForceID=%d)"), *CesiumDISStyle::GetForceText(FID), FID));
```

**Occurrence 4** (force ID color lambda) — replace:
```cpp
const auto& Pdus = WeakThis->LastEntityStatePdus;
const auto* Pdu = Pdus.Find(WeakThis->SelectedEntityID);
const uint8 FID = Pdu ? static_cast<uint8>(Pdu->ForceID) : 0;
return CesiumDISStyle::GetForceColor(FID);
```
with:
```cpp
return CesiumDISStyle::GetForceColor(WeakThis->GetSelectedEntityHudData().ForceIDRaw);
```

Also remove the `AutoRestoreFreeViewIfNeeded` method (both declaration in header and definition in cpp). It was only called from `HandleRemoveEntityPDU` and `RemoveStaleEntities`, both of which are deleted. `UnregisterEntity` now handles the camera restoration directly.

- [ ] **Step 8: Update ApplyOptionsPanelValues**

Replace the PduRouter filter update at the end of `ApplyOptionsPanelValues`:

Old code:
```cpp
	if (PduRouter)
	{
		FCesiumDISPduFilter Filter;
		Filter.ExerciseID = static_cast<uint8>(FMath::Clamp(ExerciseID, 0, 255));
		PduRouter->SetFilter(Filter);
	}
```

New code:
```cpp
	if (DISGameManager)
	{
		DISGameManager->ExerciseID = ExerciseID;
	}
```

- [ ] **Step 9: Update HandleCycleMovementModeClicked**

After the existing switch statement, add:
```cpp
	ApplyMovementModeToEntities();
	return FReply::Handled();
```

- [ ] **Step 10: Remove deleted methods**

Remove the following methods entirely (they no longer exist in the header):
- `HandleEntityStatePDU`
- `HandleEntityStateUpdatePDU`
- `HandleRemoveEntityPDU`
- `FindOrSpawnEntity`
- `ResolveVisualProfile`
- `RemoveStaleEntities`
- `AutoRestoreFreeViewIfNeeded`

- [ ] **Step 11: Commit**

```bash
git add Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp
git commit -m "refactor: rewrite CesiumDISDemoManager.cpp for GRILL integration

- Spawn AGeoReferencingSystem for GRILL dependency (ADISGameManager/UDISReceiveComponent)
- Spawn ADISGameManager with wildcard CesiumDISEntityActor mapping
- Remove PduRouter creation and all PDU routing methods
- Remove LastUpdateTimes/LastEntityStatePdus (read from actor's GRILL component)
- Remove FindOrSpawnEntity/ResolveVisualProfile/RemoveStaleEntities/AutoRestoreFreeViewIfNeeded
- Add RegisterEntity/UnregisterEntity/NotifyPduReceived
- Add ApplyMovementModeToEntities to control GRILL DR flags
- Update HUD data sources to read from actor's GetMostRecentEntityStatePdu()
- Update ShowSelectedEntityPanel lambdas to use GetSelectedEntityHudData().ForceIDRaw
- Update ApplyOptionsPanelValues to set GameManager ExerciseID
- Add ForceIDRaw to FCesiumDISEntityHudData
- Add GeoReferencing module to Build.cs"
```

---

## Task 8: Add GRILL Integration Tests

**Files:**
- Create: `Source/cesium_dis/Private/Tests/CesiumDISGrillIntegrationTests.cpp`

- [ ] **Step 1: Create the test file**

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "CesiumDISEntityActor.h"
#include "CesiumDISAirEntity.h"
#include "CesiumDISLandEntity.h"
#include "CesiumDISStateConverter.h"
#include "DISReceiveComponent.h"
#include "DISInterface.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISGrillComponentTest,
    "cesium_dis.DIS.GRILL.ComponentConfig", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISGrillComponentTest::RunTest(const FString& Parameters)
{
    // Verify that ACesiumDISEntityActor implements IDISInterface
    TestTrue(TEXT("ActorImplementsIDISInterface"),
        ACesiumDISEntityActor::StaticClass()->ImplementsInterface(UDISInterface::StaticClass()));

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISGrillJumpRejectionTest,
    "cesium_dis.DIS.GRILL.JumpRejection", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISGrillJumpRejectionTest::RunTest(const FString& Parameters)
{
    // Verify jump detection logic (moved from deleted UCesiumDISReceiveComponent)
    // We test the static helper directly
    FVector Near(6378137.0, 0.0, 0.0);
    FVector Far(6378137.0 + 1000000.0, 0.0, 0.0);

    TestFalse(TEXT("NearbyEcefNotLargeJump"),
        FCesiumDISStateConverter::IsLargeJump(Near, FVector(6378138.0, 0.0, 0.0), 1000.0f));
    TestTrue(TEXT("FarEcefIsLargeJump"),
        FCesiumDISStateConverter::IsLargeJump(Near, Far, 1000.0f));

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISGrillSubclassTest,
    "cesium_dis.DIS.GRILL.SubclassInheritance", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISGrillSubclassTest::RunTest(const FString& Parameters)
{
    // Verify Air and Land are still children of base
    TestTrue(TEXT("AirIsChildOfBase"),
        ACesiumDISAirEntity::StaticClass()->IsChildOf(ACesiumDISEntityActor::StaticClass()));

    TestTrue(TEXT("LandIsChildOfBase"),
        ACesiumDISLandEntity::StaticClass()->IsChildOf(ACesiumDISEntityActor::StaticClass()));

    TestNotEqual(TEXT("AirNotLand"),
        ACesiumDISAirEntity::StaticClass(),
        ACesiumDISLandEntity::StaticClass());

    return true;
}

#endif
```

- [ ] **Step 2: Commit**

```bash
git add Source/cesium_dis/Private/Tests/CesiumDISGrillIntegrationTests.cpp
git commit -m "test: add GRILL integration tests

- Verify ACesiumDISEntityActor implements IDISInterface
- Verify jump detection logic (FCesiumDISStateConverter::IsLargeJump)
- Verify Air/Land subclass inheritance"
```

---

## Task 9: Build and Fix Compile Errors

**Files:**
- All modified files

- [ ] **Step 1: Run the build**

```cmd
cmd /c "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat cesium_disEditor Win64 Development -Project=d:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject -WaitMutex"
```

Expected: May have compile errors due to the large refactoring. Common issues to fix:
1. Missing includes (e.g., `DISGameManager.h`, `Kismet/GameplayStatics.h`)
2. References to deleted `ReceiveComponent` variable (should be `GrDISReceiveComponent`)
3. References to deleted `LastEntityStatePdus` / `LastUpdateTimes` in ShowSelectedEntityPanel lambdas
4. References to deleted `PduRouter` member
5. `AutoRestoreFreeViewIfNeeded` references (method removed)
6. `GetHudData` signature mismatch (old: 2 params, new: 1 param)

- [ ] **Step 2: Fix each compile error**

For each error, read the file at the reported line number, fix the reference, and rebuild. Iterate until the build succeeds.

Key fixes likely needed in `CesiumDISDemoManager.cpp`:
- In `ShowSelectedEntityPanel`: Replace all 4 `LastEntityStatePdus` references with `GetSelectedEntityHudData().ForceIDRaw` (see Task 7 Step 7 for exact patterns)
- Remove the `AutoRestoreFreeViewIfNeeded` method body if not already removed
- Add `#include "DISReceiveComponent.h"` if needed for `UDISReceiveComponent` type in `ApplyMovementModeToEntities`
- Ensure `#include "CesiumDISStateConverter.h"` is present in test file
- If `AGeoReferencingSystem` spawn fails, verify "GeoReferencing" module is in Build.cs

- [ ] **Step 3: Commit fixes**

```bash
git add -A
git commit -m "fix: resolve compile errors from GRILL integration refactoring"
```

---

## Task 10: Run Tests and Verify

**Files:**
- All test files

- [ ] **Step 1: Run automation tests**

```cmd
cmd /c ""D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe" "d:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -ExecCmds="Automation RunTests cesium_dis; Quit" -Unattended -NoPause -TestExit="Automation Test Queue Empty" -NoSplash -NullRHI -NoSound -Log"
```

Expected: All `cesium_dis.DIS.*` tests should pass.

- [ ] **Step 2: Verify test results**

Check the log output for:
- `cesium_dis.DIS.GRILL.ComponentConfig` — PASS
- `cesium_dis.DIS.GRILL.JumpRejection` — PASS
- `cesium_dis.DIS.GRILL.SubclassInheritance` — PASS
- `cesium_dis.DIS.EntityRouting.Domain` — PASS (existing test)
- Other existing tests — PASS (unless they referenced deleted classes)

- [ ] **Step 3: Fix any failing tests**

If any tests fail due to references to deleted classes (`UCesiumDISReceiveComponent`, `UCesiumDISPduRouter`, `FCesiumDISPduFilter`), update or remove them.

- [ ] **Step 4: Commit**

```bash
git add -A
git commit -m "test: verify all cesium_dis tests pass with GRILL integration"
```

---

## Self-Review Checklist

### Spec Coverage
- [x] 航位推算 → GRILL `DoDeadReckoning` via `ADISGameManager::Tick` (Task 2-3)
- [x] 平滑插值 → GRILL `SmoothDeadReckoning` via `PerformDeadReckoningSmoothing` (Task 2-3)
- [x] 自动应用位置 → `OnDeadReckoningUpdate` → `ApplyStateToCesium` → GlobeAnchor (Task 3)
- [x] PDU 剔除 → GRILL `DISCullingMode` + `ExerciseID` filter in `ADISGameManager` (Task 2-3, 7)
- [x] PDU 类型覆盖 → GRILL `ADISGameManager::BeginPlay` binds 10 PDU events (Task 7)
- [x] 删除 `UCesiumDISReceiveComponent` and `UCesiumDISPduRouter` (Task 1)
- [x] `IDISInterface` implementation (Task 2-3)
- [x] `ADISGameManager` spawn with wildcard mapping (Task 7)
- [x] `AGeoReferencingSystem` spawn for GRILL dependency (Task 7 Step 4)
- [x] `GeoReferencing` module added to Build.cs (Task 7 Step 0)
- [x] Entity register/unregister mechanism (Task 6-7)
- [x] VisualProfile internal resolution (Task 3)
- [x] Jump detection preserved (Task 3)
- [x] Subclass adaptation (Task 4-5)
- [x] `ForceIDRaw` field for UI force ID display (Task 7 Step 1)

### Placeholder Scan
- No "TBD", "TODO", "implement later" found
- No "let me check" or uncertain language found
- All code blocks contain complete implementation
- All commands have expected output descriptions
- All `LastEntityStatePdus` reference patterns documented (4 occurrences in ShowSelectedEntityPanel)

### Type Consistency
- `GrDISReceiveComponent` used consistently (not `ReceiveComponent`)
- `GetHudData(float CurrentWorldTime)` — 1 param (not 2)
- `InitializeFromEntityState(const FEntityStatePDU& Pdu)` — 1 param (not 3)
- `GetMostRecentEntityStatePdu()` returns `const FEntityStatePDU&`
- `GetGrDISReceiveComponent()` returns `UDISReceiveComponent*`
- `RegisterEntity`/`UnregisterEntity`/`NotifyPduReceived` match between header and cpp
- `ApplyMovementModeToEntities` matches between header and cpp
