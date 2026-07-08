# 查看器升级实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 将查看器从 3 视角模式精简为 2 模式（FreeFlying + Focus），实现可点击实体列表、选中/聚焦模型重构、标签可见性修复、自由视角高度修复。

**Architecture:** 修改 `ECesiumDISEntityViewMode` 枚举合并 DirectView 和 LocalOrbit 为 Focus；在 DemoManager 中用 SListView 替换纯文本列表实现双击选中；重构选中/聚焦状态模型使选中与聚焦解耦；缩小 Pawn 胶囊体修复最低高度。

**Tech Stack:** Unreal Engine 5.7, C++, Slate UI, Cesium for Unreal, GRILL DIS

**Spec:** `docs/superpowers/specs/2026-07-08-viewer-upgrade-and-visual-mapping-design.md`

**Note:** 第二阶段（实体视觉映射补全）已在代码中完成，本计划仅覆盖第三阶段（查看器升级）。

---

## File Structure

| 文件 | 责任 |
|------|------|
| `Source/cesium_dis/DIS/CesiumDISCameraTypes.h` | 视角模式枚举定义 |
| `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h/.cpp` | 相机模式切换、FreeView 恢复 |
| `Source/cesium_dis/DIS/CesiumDISEntityActor.h/.cpp` | 实体 Actor、相机臂、标签可见性 |
| `Source/cesium_dis/DIS/CesiumDISDemoManager.h/.cpp` | 主管理器、UI 面板、输入处理、列表 |
| `Config/DefaultInput.ini` | 输入映射配置 |
| `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp` | 相机模式自动化测试 |

---

### Task 1: 合并视角模式枚举（DirectView + LocalOrbit → Focus）

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISCameraTypes.h`

- [ ] **Step 1: 修改枚举定义**

将 `CesiumDISCameraTypes.h` 中的枚举从 3 个值改为 2 个，更新 `CesiumDISEntityViewModeToText` 函数：

```cpp
#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCameraTypes.generated.h"

UENUM(BlueprintType)
enum class ECesiumDISEntityViewMode : uint8
{
	FreeFlying UMETA(DisplayName = "Free Flying"),
	Focus UMETA(DisplayName = "Focus")
};

static FString CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode Mode)
{
	switch (Mode)
	{
	case ECesiumDISEntityViewMode::FreeFlying:
		return TEXT("自由飞行");
	case ECesiumDISEntityViewMode::Focus:
		return TEXT("聚焦");
	}

	return TEXT("未知视角");
}
```

- [ ] **Step 2: 编译验证**

在 Visual Studio 中编译 `cesium_dis` 项目（或通过 UE 编辑器编译）。预期会有编译错误，因为其他文件仍引用 `DirectView` 和 `LocalOrbit`。这些错误将在后续 Task 中修复。记录错误数量用于后续验证。

- [ ] **Step 3: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISCameraTypes.h
git commit -m "refactor: merge DirectView+LocalOrbit into Focus enum value"
```

---

### Task 2: 更新 CameraRigComponent（恢复标签 + 适配 Focus）

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.cpp`

- [ ] **Step 1: 修复 RestoreFreeView 恢复标签可见性**

在 `RestoreFreeView` 中，`TrackedEntity.Reset()` 前对之前追踪的实体调用 `ApplyCameraViewMode(FreeFlying)`：

```cpp
void UCesiumDISCameraRigComponent::RestoreFreeView(APlayerController* PlayerController)
{
	if (!PlayerController)
	{
		return;
	}

	// Restore label visibility on the previously tracked entity
	if (TrackedEntity.IsValid())
	{
		TrackedEntity->ApplyCameraViewMode(ECesiumDISEntityViewMode::FreeFlying);
	}

	ViewMode = ECesiumDISEntityViewMode::FreeFlying;
	TrackedEntity.Reset();

	if (PreviousViewTarget.IsValid())
	{
		PlayerController->SetViewTargetWithBlend(PreviousViewTarget.Get(), 0.35f);
		PreviousViewTarget.Reset();
		return;
	}

	if (PlayerController->GetPawn())
	{
		PlayerController->SetViewTargetWithBlend(PlayerController->GetPawn(), 0.35f);
	}
}
```

- [ ] **Step 2: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISCameraRigComponent.cpp
git commit -m "fix: restore label visibility when returning to FreeFlying mode"
```

---

### Task 3: 更新 EntityActor（ApplyCameraViewMode + UpdateFollowCameraTransform）

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`

- [ ] **Step 1: 更新 ApplyCameraViewMode**

替换 `ApplyCameraViewMode` 方法，移除 `DirectView` 和 `LocalOrbit` 分支，使用 `Focus`：

```cpp
void ACesiumDISEntityActor::ApplyCameraViewMode(ECesiumDISEntityViewMode ViewMode)
{
	CurrentCameraViewMode = ViewMode;

	// In Focus mode, hide the focused entity's label
	if (Label)
	{
		const bool bShouldShow = bShowLabels && ViewMode != ECesiumDISEntityViewMode::Focus;
		Label->SetVisibility(bShouldShow);
	}

	if (!CameraBoom)
	{
		return;
	}

	switch (ViewMode)
	{
	case ECesiumDISEntityViewMode::Focus:
		// Use relative rotation so the camera follows the entity's rotation
		CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
		break;
	case ECesiumDISEntityViewMode::FreeFlying:
		break;
	}
}
```

- [ ] **Step 2: 更新 SetVisualizationOptions**

将 `LocalOrbit` 引用改为 `Focus`：

```cpp
void ACesiumDISEntityActor::SetVisualizationOptions(bool bInShowLabels, bool bInShowIcons, bool bInShowTrails, int32 MaxTrailPoints)
{
	bShowTrails = bInShowTrails;
	bShowLabels = bInShowLabels;
	if (Label)
	{
		const bool bShouldShow = bShowLabels && CurrentCameraViewMode != ECesiumDISEntityViewMode::Focus;
		Label->SetVisibility(bShouldShow);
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
```

- [ ] **Step 3: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISEntityActor.cpp
git commit -m "refactor: update ApplyCameraViewMode and SetVisualizationOptions for Focus mode"
```

---

### Task 4: 更新 DemoManager 头文件（新增成员和方法声明）

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.h`

- [ ] **Step 1: 新增 FEntityListItemData 结构体和成员**

在 `CesiumDISDemoManager.h` 中，在 `UCLASS` 之前添加 `FEntityListItemData` 结构体：

```cpp
struct FEntityListItemData
{
	FEntityID EntityID;
	FString Marking;
	FString DisIdText;
	float SpeedMps;
	FString MovementModeText;
	float SecondsSinceUpdate;
	FString MappedClassName;
	bool bIsSelected = false;
};
```

- [ ] **Step 2: 新增成员变量和方法声明**

在 `ACesiumDISDemoManager` 的 `private` 区域添加（在现有 `FEntityID SelectedEntityID` 附近）：

```cpp
	// === 可点击实体列表 ===
	TArray<TSharedPtr<FEntityListItemData>> EntityListItems;
	TSharedPtr<SListView<TSharedPtr<FEntityListItemData>>> EntityListViewWidget;
	TSet<FString> LastEntityKeySet;

	TSharedRef<ITableRow> HandleGenerateEntityListRow(
		TSharedPtr<FEntityListItemData> Item,
		const TSharedRef<STableViewBase>& OwnerTable);
	void HandleEntityListDoubleClicked(TSharedPtr<FEntityListItemData> Item);
	void RefreshEntityListItems();

	// === 选中面板动态可见性 ===
	void ShowSelectedEntityPanel();
	void HideSelectedEntityPanel();

	// === 自由视角高度修复 ===
	bool bPawnCollisionAdjusted = false;

	// === 聚焦快捷键 ===
	void HandleFocusShortcut();
```

- [ ] **Step 3: 移除 HandleLockSelectedEntityClicked 声明**

从头文件中删除以下行：
```cpp
	FReply HandleLockSelectedEntityClicked();
```

- [ ] **Step 4: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISDemoManager.h
git commit -m "refactor: add FEntityListItemData, list members, remove HandleLockSelectedEntityClicked"
```

---

### Task 5: 更新 DemoManager 实现 — 视角模式和按钮

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`

- [ ] **Step 1: 移除 HandleLockSelectedEntityClicked 实现**

删除 `HandleLockSelectedEntityClicked` 方法的完整实现：

```cpp
// 删除整个方法：
FReply ACesiumDISDemoManager::HandleLockSelectedEntityClicked()
{
	ACesiumDISEntityActor* EntityActor = bHasSelectedEntity ? EntityActors.FindRef(SelectedEntityID) : nullptr;
	APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (EntityActor && PlayerController)
	{
		if (CameraRig)
		{
			CameraRig->SetViewMode(PlayerController, EntityActor, ECesiumDISEntityViewMode::LocalOrbit);
		}
		EnableUiInputMode();
	}
	return FReply::Handled();
}
```

- [ ] **Step 2: 更新 HandleFocusSelectedEntityClicked**

替换为自动选中 + Focus 模式：

```cpp
FReply ACesiumDISDemoManager::HandleFocusSelectedEntityClicked()
{
	if (!bHasSelectedEntity)
	{
		HandleSelectNextEntityClicked();
	}

	if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(SelectedEntityID))
	{
		bHasSelectedEntity = true;
		ShowSelectedEntityPanel();

		if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
		{
			if (CameraRig)
			{
				CameraRig->SetViewMode(PC, EntityActor, ECesiumDISEntityViewMode::Focus);
			}
		}
		EnableUiInputMode();
	}
	return FReply::Handled();
}
```

- [ ] **Step 3: 更新 HandleFreeViewClicked**

移除选中状态清除（仅恢复自由视角，不清除选中）：

```cpp
FReply ACesiumDISDemoManager::HandleFreeViewClicked()
{
	if (APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (CameraRig)
		{
			CameraRig->RestoreFreeView(PlayerController);
		}
	}
	RestoreGameInputMode();
	return FReply::Handled();
}
```

- [ ] **Step 4: 更新 HandleDeselectEntityClicked**

添加左侧面板隐藏：

```cpp
FReply ACesiumDISDemoManager::HandleDeselectEntityClicked()
{
	bHasSelectedEntity = false;
	if (CameraRig)
	{
		CameraRig->RestoreFreeView(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
	}
	RestoreGameInputMode();
	HideSelectedEntityPanel();
	return FReply::Handled();
}
```

- [ ] **Step 5: 更新 HandleLocalOrbitShortcut 为 HandleFocusShortcut**

将 `HandleLocalOrbitShortcut` 方法替换为 `HandleFocusShortcut`：

```cpp
void ACesiumDISDemoManager::HandleFocusShortcut()
{
	HandleFocusSelectedEntityClicked();
}
```

- [ ] **Step 6: 更新 BindKeyboardShortcuts**

将 `LocalOrbit` 绑定改为 `Focus`：

```cpp
void ACesiumDISDemoManager::BindKeyboardShortcuts()
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->InputComponent)
	{
		return;
	}

	PC->InputComponent->BindAction(TEXT("FreeView"), IE_Pressed, this, &ACesiumDISDemoManager::HandleFreeViewShortcut);
	PC->InputComponent->BindAction(TEXT("NextDirectView"), IE_Pressed, this, &ACesiumDISDemoManager::HandleNextDirectViewShortcut);
	PC->InputComponent->BindAction(TEXT("ToggleOptions"), IE_Pressed, this, &ACesiumDISDemoManager::HandleToggleOptionsShortcut);
	PC->InputComponent->BindAction(TEXT("Focus"), IE_Pressed, this, &ACesiumDISDemoManager::HandleFocusShortcut);
}
```

- [ ] **Step 7: 更新 Tick 中的鼠标输入条件**

将 `LocalOrbit` 条件改为 `Focus`：

```cpp
		const ECesiumDISEntityViewMode Mode = CameraRig->GetViewMode();
		if (Mode == ECesiumDISEntityViewMode::Focus)
```

- [ ] **Step 8: 更新 CreateEntitiesPanel 按钮布局**

移除"锁定单位"按钮，保留 4 个按钮。将 `SUniformGridPanel` 部分替换为：

```cpp
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 0.0f)
					[
						SNew(SUniformGridPanel).SlotPadding(4.0f)
						+ SUniformGridPanel::Slot(0, 0)
						[
							SNew(SButton).Text(FText::FromString(TEXT("选择下一个 (M)"))).OnClicked_UObject(this, &ACesiumDISDemoManager::HandleSelectNextEntityClicked)
						]
						+ SUniformGridPanel::Slot(1, 0)
						[
							SNew(SButton).Text(FText::FromString(TEXT("聚焦单位 (F)"))).OnClicked_UObject(this, &ACesiumDISDemoManager::HandleFocusSelectedEntityClicked)
						]
						+ SUniformGridPanel::Slot(0, 1)
						[
							SNew(SButton).Text(FText::FromString(TEXT("自由视角 (N)"))).OnClicked_UObject(this, &ACesiumDISDemoManager::HandleFreeViewClicked)
						]
						+ SUniformGridPanel::Slot(1, 1)
						[
							SNew(SButton).Text(FText::FromString(TEXT("取消选中"))).OnClicked_UObject(this, &ACesiumDISDemoManager::HandleDeselectEntityClicked)
						]
					]
```

- [ ] **Step 9: 更新 CreateStatusPanel 视角模式文本**

在 `MakeStatusText` lambda 中，将 DirectView/LocalOrbit 分支替换为 Focus：

```cpp
		switch (CurrentMode)
		{
		case ECesiumDISEntityViewMode::Focus:
			ViewModeText = TEXT("Focus");
			break;
		default:
			ViewModeText = TEXT("Free");
			break;
		}
```

同时更新快捷键提示：

```cpp
	return FText::FromString(FString::Printf(
		TEXT("CESIUM DIS | %s | %d 单位 | %s | Keys: N=Free M=Next F=Focus O=Options"),
		Status.bListening ? TEXT("监听中") : TEXT("已停止"),
		Status.TrackedEntityCount,
		*ViewModeText
	));
```

- [ ] **Step 10: 更新 MakeSelectedEntityPanelText 中的视角文本引用**

将 `CameraRig->GetViewMode()` 的 `CesiumDISEntityViewModeToText` 调用保持不变（函数已更新为返回"聚焦"）。

- [ ] **Step 11: 更新 HandleNextDirectViewShortcut**

将 `DirectView` 改为 `Focus`：

```cpp
void ACesiumDISDemoManager::HandleNextDirectViewShortcut()
{
	HandleSelectNextEntityClicked();
	if (ACesiumDISEntityActor* EntityActor = bHasSelectedEntity ? EntityActors.FindRef(SelectedEntityID) : nullptr)
	{
		if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
		{
			if (CameraRig)
			{
				CameraRig->SetViewMode(PC, EntityActor, ECesiumDISEntityViewMode::Focus);
			}
		}
	}
}
```

- [ ] **Step 12: 更新 HandleClearEntitiesClicked**

确保 ClearEntities 后隐藏选中面板：

```cpp
FReply ACesiumDISDemoManager::HandleClearEntitiesClicked()
{
	ClearEntities();
	bHasSelectedEntity = false;
	if (CameraRig)
	{
		CameraRig->RestoreFreeView(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
	}
	HideSelectedEntityPanel();
	return FReply::Handled();
}
```

- [ ] **Step 13: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISDemoManager.cpp
git commit -m "refactor: consolidate to Focus mode, update buttons, shortcuts, status text"
```

---

### Task 6: 实现可点击实体列表（SListView）

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.h` (already done in Task 4)

- [ ] **Step 1: 添加必要的 include**

在 `CesiumDISDemoManager.cpp` 顶部添加：

```cpp
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STableViewBase.h"
#include "Widgets/Views/STableRow.h"
```

- [ ] **Step 2: 在 CreateEntitiesPanel 中替换 STextBlock 为 SListView**

将 `CreateEntitiesPanel` 中显示实体列表的 `STextBlock`：

```cpp
// 旧代码：
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text_UObject(this, &ACesiumDISDemoManager::MakeEntitiesPanelText)
						...
					]
```

替换为：

```cpp
					+ SVerticalBox::Slot().FillHeight(1.0f).MaxHeight(300.0f)
					[
						SAssignNew(EntityListViewWidget, SListView<TSharedPtr<FEntityListItemData>>)
						.ListItemsSource(&EntityListItems)
						.OnGenerateRow(this, &ACesiumDISDemoManager::HandleGenerateEntityListRow)
						.OnMouseButtonDoubleClick(this, &ACesiumDISDemoManager::HandleEntityListDoubleClicked)
						.SelectionMode(ESelectionMode::Single)
						.IsEnabled(true)
					]
```

- [ ] **Step 3: 实现 HandleGenerateEntityListRow**

在 `CesiumDISDemoManager.cpp` 中添加：

```cpp
TSharedRef<ITableRow> ACesiumDISDemoManager::HandleGenerateEntityListRow(
	TSharedPtr<FEntityListItemData> Item,
	const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(STableRow<TSharedPtr<FEntityListItemData>>, OwnerTable)
		.Style(FAppStyle::Get(), "TableView.TableRow")
		[
			SNew(SBorder)
			.BorderImage_Lambda([Item]()
			{
				return Item->bIsSelected
					? FCoreStyle::Get().GetBrush("WhiteBrush")
					: FCoreStyle::Get().GetBrush("NoBrush");
			})
			.BorderBackgroundColor_Lambda([Item]()
			{
				return Item->bIsSelected
					? FLinearColor(0.8f, 0.6f, 0.1f, 0.3f)
					: FLinearColor::Transparent;
			})
			.Padding(FMargin(4.0f, 2.0f))
			[
				SNew(STextBlock)
				.Text_Lambda([Item]()
				{
					return FText::FromString(FString::Printf(
						TEXT("%s %-14s %-10s %6.1f m/s %-8s %.2fs %s"),
						Item->bIsSelected ? TEXT(">") : TEXT(" "),
						*Item->Marking.Left(14),
						*Item->DisIdText,
						Item->SpeedMps,
						*Item->MovementModeText,
						Item->SecondsSinceUpdate,
						*Item->MappedClassName));
				})
				.ColorAndOpacity_Lambda([Item]()
				{
					return Item->bIsSelected
						? FSlateColor(FLinearColor(1.0f, 0.85f, 0.4f, 1.0f))
						: FSlateColor(FLinearColor(0.73f, 0.78f, 0.69f, 1.0f));
				})
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
			]
		];
}
```

- [ ] **Step 4: 实现 HandleEntityListDoubleClicked**

```cpp
void ACesiumDISDemoManager::HandleEntityListDoubleClicked(TSharedPtr<FEntityListItemData> Item)
{
	if (!Item.IsValid()) return;

	SelectedEntityID = Item->EntityID;
	bHasSelectedEntity = true;
	ShowSelectedEntityPanel();
}
```

- [ ] **Step 5: 实现 RefreshEntityListItems**

```cpp
void ACesiumDISDemoManager::RefreshEntityListItems()
{
	TSet<FString> CurrentKeySet;
	for (const auto& Pair : EntityActors)
	{
		CurrentKeySet.Add(FString::Printf(TEXT("%d:%d:%d"),
			Pair.Key.Site, Pair.Key.Application, Pair.Key.Entity));
	}

	const bool bListChanged = (CurrentKeySet != LastEntityKeySet) || (EntityListItems.Num() != EntityActors.Num());

	if (!bListChanged)
	{
		const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		for (const auto& Pair : EntityActors)
		{
			for (auto& Item : EntityListItems)
			{
				if (Item->EntityID == Pair.Key)
				{
					const float LastUpdate = LastUpdateTimes.FindRef(Pair.Key);
					FCesiumDISEntityHudData Data = Pair.Value->GetHudData(Now, LastUpdate);
					Data.MappedClassName = ResolveMappedClassName(LastEntityStatePdus.FindRef(Pair.Key).EntityType);
					Item->Marking = Data.Marking;
					Item->DisIdText = Data.DisIdText;
					Item->SpeedMps = Data.SpeedMetersPerSecond;
					Item->MovementModeText = Data.MovementModeText;
					Item->SecondsSinceUpdate = Data.SecondsSinceUpdate;
					Item->MappedClassName = Data.MappedClassName;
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

		const float LastUpdate = LastUpdateTimes.FindRef(Pair.Key);
		FCesiumDISEntityHudData Data = Pair.Value->GetHudData(Now, LastUpdate);
		Data.MappedClassName = ResolveMappedClassName(LastEntityStatePdus.FindRef(Pair.Key).EntityType);

		auto Item = MakeShared<FEntityListItemData>();
		Item->EntityID = Pair.Key;
		Item->Marking = Data.Marking;
		Item->DisIdText = Data.DisIdText;
		Item->SpeedMps = Data.SpeedMetersPerSecond;
		Item->MovementModeText = Data.MovementModeText;
		Item->SecondsSinceUpdate = Data.SecondsSinceUpdate;
		Item->MappedClassName = Data.MappedClassName;
		Item->bIsSelected = bHasSelectedEntity && Pair.Key == SelectedEntityID;
		EntityListItems.Add(Item);
	}

	if (EntityListViewWidget.IsValid())
	{
		EntityListViewWidget->RequestListRefresh();
	}
}
```

- [ ] **Step 6: 在 Tick 中调用 RefreshEntityListItems**

在 `Tick` 方法中，`RemoveStaleEntities()` 之后添加：

```cpp
void ACesiumDISDemoManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	RemoveStaleEntities();
	RefreshEntityListItems();

	// Pawn 碰撞调整（一次性）
	if (!bPawnCollisionAdjusted)
	{
		if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
		{
			if (APawn* Pawn = PC->GetPawn())
			{
				if (UCapsuleComponent* Capsule = Pawn->FindComponentByClass<UCapsuleComponent>())
				{
					Capsule->SetCapsuleRadius(5.0f);
					Capsule->SetCapsuleHalfHeight(5.0f);
				}
				bPawnCollisionAdjusted = true;
			}
		}
	}

	// ... existing mouse input handling (already updated to Focus mode)
```

- [ ] **Step 7: 添加 UCapsuleComponent include**

在 `CesiumDISDemoManager.cpp` 顶部添加：

```cpp
#include "GameFramework/DefaultPawn.h"
#include "Components/CapsuleComponent.h"
```

- [ ] **Step 8: 移除 MakeEntitiesPanelText 方法**

`MakeEntitiesPanelText` 不再被使用（列表已由 SListView 替代），可以删除该方法实现和头文件中的声明。同时也可以移除 `GetEntityHudData` 如果它仅被 `MakeEntitiesPanelText` 使用。但 `GetEntityHudData` 也被 `GetSelectedEntityHudData` 使用，所以保留。仅删除 `MakeEntitiesPanelText`。

注意：保留 `MakeSelectedEntityPanelText` 不变。

- [ ] **Step 9: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISDemoManager.cpp Source/cesium_dis/DIS/CesiumDISDemoManager.h
git commit -m "feat: implement clickable SListView entity list with double-click selection"
```

---

### Task 7: 实现选中面板动态可见性

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`

- [ ] **Step 1: 实现 ShowSelectedEntityPanel**

在 `CesiumDISDemoManager.cpp` 中添加：

```cpp
void ACesiumDISDemoManager::ShowSelectedEntityPanel()
{
	if (SelectedEntityPanelWidget.IsValid() || !GetWorld()) return;

	SelectedEntityPanelWidget = SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Bottom)
		.Padding(18.0f)
		[
			SNew(SBox)
			.WidthOverride(560.0f)
			[
				SNew(SCesiumDISInputBlocker)
				.BackgroundColor(FLinearColor(0.025f, 0.027f, 0.024f, 1.0f))
				.Padding(12.0f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("选中单位详情")))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.84f, 0.88f, 0.82f, 1.0f)))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text_UObject(this, &ACesiumDISDemoManager::MakeSelectedEntityPanelText)
						.ColorAndOpacity(FSlateColor(FLinearColor(0.73f, 0.78f, 0.69f, 1.0f)))
						.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
					]
				]
			]
		];

	if (UGameViewportClient* VC = GetWorld()->GetGameViewport())
	{
		VC->AddViewportWidgetContent(SelectedEntityPanelWidget.ToSharedRef(), 90);
	}
	EnableUiInputMode();
}
```

- [ ] **Step 2: 实现 HideSelectedEntityPanel**

```cpp
void ACesiumDISDemoManager::HideSelectedEntityPanel()
{
	if (SelectedEntityPanelWidget.IsValid() && GetWorld())
	{
		if (UGameViewportClient* VC = GetWorld()->GetGameViewport())
		{
			VC->RemoveViewportWidgetContent(SelectedEntityPanelWidget.ToSharedRef());
		}
		SelectedEntityPanelWidget.Reset();
	}
}
```

- [ ] **Step 3: 修改 CreateEntitiesPanel 不再创建 SelectedEntityPanelWidget**

在 `CreateEntitiesPanel` 中，删除创建 `SelectedEntityPanelWidget` 的代码块和 `AddViewportWidgetContent(SelectedEntityPanelWidget...)` 行。仅保留 `EntitiesPanelWidget` 的创建和添加。

- [ ] **Step 4: 修改 DestroyEntitiesPanel 仅清理 EntitiesPanelWidget**

在 `DestroyEntitiesPanel` 中，移除对 `SelectedEntityPanelWidget` 的清理（改由 `HideSelectedEntityPanel` 管理）。或者保留清理逻辑以确保 EndPlay 时正确移除。

- [ ] **Step 5: 更新 AutoRestoreFreeViewIfNeeded**

当被追踪的实体被移除时，确保选中面板仍然显示（如果有其他实体可选）或隐藏（如果没有实体）：

```cpp
void ACesiumDISDemoManager::AutoRestoreFreeViewIfNeeded(const FEntityID& RemovedEntityID)
{
	if (bHasSelectedEntity && RemovedEntityID == SelectedEntityID)
	{
		if (CameraRig && CameraRig->GetViewMode() != ECesiumDISEntityViewMode::FreeFlying)
		{
			CameraRig->RestoreFreeView(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
		}
		bHasSelectedEntity = false;
		HideSelectedEntityPanel();
	}
}
```

- [ ] **Step 6: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISDemoManager.cpp
git commit -m "feat: implement dynamic selected entity panel visibility"
```

---

### Task 8: 更新输入配置

**Files:**
- Modify: `Config/DefaultInput.ini`

- [ ] **Step 1: 将 LocalOrbit 改为 Focus，键位 L 改为 F**

在 `DefaultInput.ini` 中：

```ini
; 旧
+ActionMappings=(ActionName="LocalOrbit",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=L)
; 新
+ActionMappings=(ActionName="Focus",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=F)
```

- [ ] **Step 2: Commit**

```bash
git add Config/DefaultInput.ini
git commit -m "config: rename LocalOrbit to Focus, change key L to F"
```

---

### Task 9: 更新相机模式测试

**Files:**
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp`

- [ ] **Step 1: 更新测试用例**

替换整个测试文件内容：

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISCameraTypes.h"
#include "DIS/CesiumDISCameraRigComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISCameraModeTextTest, "cesium_dis.DIS.Camera.ModeText", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCameraModeTextTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Free flying text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::FreeFlying), FString(TEXT("自由飞行")));
	TestEqual(TEXT("Focus text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::Focus), FString(TEXT("聚焦")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISCameraModeStateTest, "cesium_dis.DIS.Camera.StateTransitions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCameraModeStateTest::RunTest(const FString& Parameters)
{
	UCesiumDISCameraRigComponent* Rig = NewObject<UCesiumDISCameraRigComponent>();
	TestEqual(TEXT("Default mode is FreeFlying"), Rig->GetViewMode(), ECesiumDISEntityViewMode::FreeFlying);

	Rig->SetViewModeForTest(ECesiumDISEntityViewMode::Focus);
	TestEqual(TEXT("Focus can be selected"), Rig->GetViewMode(), ECesiumDISEntityViewMode::Focus);

	Rig->ClearTrackedEntityForTest();
	TestEqual(TEXT("Missing tracked entity restores FreeFlying"), Rig->GetViewMode(), ECesiumDISEntityViewMode::FreeFlying);
	return true;
}

#endif
```

- [ ] **Step 2: Commit**

```bash
git add Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp
git commit -m "test: update camera mode tests for Focus enum"
```

---

### Task 10: 编译验证和最终提交

- [ ] **Step 1: 编译项目**

在 Visual Studio 中打开 `cesium_dis.sln`，编译 Development Editor 配置。或在命令行中：

```
"C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="d:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject"
```

预期：编译成功，无错误。

- [ ] **Step 2: 修复编译错误（如有）**

如果出现编译错误，根据错误信息修复。常见问题：
- 遗漏的 `DirectView` 或 `LocalOrbit` 引用
- 缺少的 include
- `HandleLocalOrbitShortcut` 在头文件中未同步改名

- [ ] **Step 3: 运行自动化测试**

在 UE 编辑器中，打开 Session Frontend → Automation Tests，搜索 `cesium_dis.DIS`，运行所有测试。预期全部通过。

- [ ] **Step 4: 最终 Commit**

```bash
git add -A
git commit -m "feat: viewer upgrade - Focus mode, clickable list, selection model, height fix"
```

---

## 验收清单

- [ ] 编译成功无错误
- [ ] 自动化测试全部通过
- [ ] 自由视角模式（N 键）：所有单位标题正常显示
- [ ] 聚焦模式（F 键或"聚焦单位"按钮）：相机跟随单位，可鼠标拖拽环绕+滚轮缩放，被聚焦单位标题隐藏，其他单位标题正常
- [ ] 自由视角模式：相机可下降到接近地面（~5cm），碰到地形停止
- [ ] 双击列表中的实体行：选中该实体，左侧显示详情面板，列表行高亮
- [ ] 点击"取消选中"：取消选中，左侧面板隐藏，相机回到自由视角
- [ ] 点击"自由视角"：相机回到自由飞行，选中状态保持
- [ ] UI 仅 4 个按钮：选择下一个、聚焦单位、自由视角、取消选中
- [ ] 状态面板显示 `Keys: N=Free M=Next F=Focus O=Options`
