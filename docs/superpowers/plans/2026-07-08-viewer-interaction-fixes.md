# Viewer 交互修复与优化 实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 修复 7 项 Viewer 交互问题：加速移动、快捷键冲突、灵敏度双重乘法 bug、移除冗余视角模式、状态面板位置、Billboard 修复。

**Architecture:** 在现有 C++ Slate UI 架构上进行针对性修复。移除 WorldOrbit 枚举值和 CycleViewMode 方法，新增 Boost/LocalOrbit 输入映射，将灵敏度参数提取到 UCesiumDISSettings 并在 Options 面板提供运行时配置。

**Tech Stack:** Unreal Engine 5.7, C++, Slate UI, Cesium for Unreal, GRILL DIS

**Spec:** `docs/superpowers/specs/2026-07-08-viewer-interaction-fixes-design.md`

---

## File Structure

| 文件 | 职责 | 改动类型 |
|------|------|----------|
| `Config/DefaultInput.ini` | 输入映射配置 | 修改 |
| `Config/DefaultGame.ini` | 项目配置默认值 | 修改 |
| `Source/cesium_dis/DIS/CesiumDISCameraTypes.h` | 视角模式枚举 | 修改 |
| `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h` | 相机模式管理组件接口 | 修改 |
| `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.cpp` | 相机模式管理组件实现 | 修改 |
| `Source/cesium_dis/DIS/CesiumDISEntityActor.h` | 实体 Actor 接口 | 修改 |
| `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp` | 实体 Actor 实现 | 修改 |
| `Source/cesium_dis/DIS/CesiumDISSettings.h` | 项目设置类 | 修改 |
| `Source/cesium_dis/DIS/CesiumDISDemoManager.h` | 主管理器接口 | 修改 |
| `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp` | 主管理器实现 | 修改 |
| `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp` | 相机模式单元测试 | 修改 |

---

### Task 1: 配置文件变更

**Files:**
- Modify: `Config/DefaultInput.ini`
- Modify: `Config/DefaultGame.ini`

- [ ] **Step 1: 修改 DefaultInput.ini — 新增 Boost 和 LocalOrbit 映射，移除 SwitchCamera**

在 `Config/DefaultInput.ini` 中，找到 `; === Viewer 交互快捷键 ===` 区段，替换为：

```ini
; === Viewer 交互快捷键 ===
+ActionMappings=(ActionName="FreeView",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=N)
+ActionMappings=(ActionName="NextDirectView",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=M)
+ActionMappings=(ActionName="LocalOrbit",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=L)
+ActionMappings=(ActionName="ToggleOptions",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=O)
+ActionMappings=(ActionName="Boost",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=LeftShift)
```

注意：移除了 `SwitchCamera` (Tab) 映射，新增了 `LocalOrbit` (L) 和 `Boost` (LeftShift)。

- [ ] **Step 2: 修改 DefaultGame.ini — 添加 Camera 灵敏度默认值**

在 `Config/DefaultGame.ini` 的 `[/Script/cesium_dis.CesiumDISSettings]` 区段末尾添加一行：

```ini
[/Script/cesium_dis.CesiumDISSettings]
Receive=(ExerciseID=1,bAutoConnectReceive=False,ReceiveAddress="0.0.0.0",ReceivePort=3001,bAllowLoopback=True,bReceiveMulticast=False)
Send=(ExerciseID=1,SiteID=1,ApplicationID=1,bAutoConnectSend=False,SendAddress="127.0.0.1",SendPort=3001)
EntityTimeoutSeconds=30.000000
MovementMode=DeadReckoningSmoothed
Visualization=(bShowLabels=True,bShowIcons=False,bShowTrails=False,MaxTrailPointsPerEntity=120)
Camera=(OrbitRotationSensitivity=1.000000,ZoomSensitivity=500.000000)
```

- [ ] **Step 3: Commit**

```bash
git add Config/DefaultInput.ini Config/DefaultGame.ini
git commit -m "config: add Boost/LocalOrbit mappings, remove SwitchCamera, add camera sensitivity defaults"
```

---

### Task 2: 移除 WorldOrbit 枚举值并更新测试

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISCameraTypes.h`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp`

- [ ] **Step 1: 从 CesiumDISCameraTypes.h 移除 WorldOrbit**

将 `Source/cesium_dis/DIS/CesiumDISCameraTypes.h` 的枚举和文本函数替换为：

```cpp
#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCameraTypes.generated.h"

UENUM(BlueprintType)
enum class ECesiumDISEntityViewMode : uint8
{
	FreeFlying UMETA(DisplayName = "Free Flying"),
	DirectView UMETA(DisplayName = "Direct View"),
	LocalOrbit UMETA(DisplayName = "Orbital View - Local")
};

static FString CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode Mode)
{
	switch (Mode)
	{
	case ECesiumDISEntityViewMode::FreeFlying:
		return TEXT("自由飞行");
	case ECesiumDISEntityViewMode::DirectView:
		return TEXT("直接视角");
	case ECesiumDISEntityViewMode::LocalOrbit:
		return TEXT("本地环绕");
	}

	return TEXT("未知视角");
}
```

- [ ] **Step 2: 更新 CesiumDISCameraModeTests.cpp — 移除 WorldOrbit 测试用例**

将 `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp` 替换为：

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISCameraTypes.h"
#include "DIS/CesiumDISCameraRigComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISCameraModeTextTest, "cesium_dis.DIS.Camera.ModeText", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCameraModeTextTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Free flying text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::FreeFlying), FString(TEXT("自由飞行")));
	TestEqual(TEXT("Direct view text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::DirectView), FString(TEXT("直接视角")));
	TestEqual(TEXT("Local orbit text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::LocalOrbit), FString(TEXT("本地环绕")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISCameraModeStateTest, "cesium_dis.DIS.Camera.StateTransitions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCameraModeStateTest::RunTest(const FString& Parameters)
{
	UCesiumDISCameraRigComponent* Rig = NewObject<UCesiumDISCameraRigComponent>();
	TestEqual(TEXT("Default mode is FreeFlying"), Rig->GetViewMode(), ECesiumDISEntityViewMode::FreeFlying);

	Rig->SetViewModeForTest(ECesiumDISEntityViewMode::DirectView);
	TestEqual(TEXT("DirectView can be selected"), Rig->GetViewMode(), ECesiumDISEntityViewMode::DirectView);

	Rig->SetViewModeForTest(ECesiumDISEntityViewMode::LocalOrbit);
	TestEqual(TEXT("LocalOrbit can be selected"), Rig->GetViewMode(), ECesiumDISEntityViewMode::LocalOrbit);

	Rig->ClearTrackedEntityForTest();
	TestEqual(TEXT("Missing tracked entity restores FreeFlying"), Rig->GetViewMode(), ECesiumDISEntityViewMode::FreeFlying);
	return true;
}

#endif
```

注意：移除了 WorldOrbit 文本测试和 WorldOrbit 状态测试，新增了 LocalOrbit 状态测试替代。

- [ ] **Step 3: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISCameraTypes.h Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp
git commit -m "refactor: remove WorldOrbit enum value and update tests"
```

---

### Task 3: 移除 CycleViewMode 和 WorldOrbit 引用（恢复编译）

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`

此任务必须在 Task 2 之后立即执行，因为移除枚举值会导致所有引用 WorldOrbit 的代码编译失败。

- [ ] **Step 1: 从 CesiumDISCameraRigComponent.h 移除 CycleViewMode 声明**

在 `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h` 中，删除第 19-20 行：

```cpp
// 删除这两行:
	/** Cycle through DirectView -> LocalOrbit -> WorldOrbit -> DirectView. Returns the new mode. */
	ECesiumDISEntityViewMode CycleViewMode(APlayerController* PlayerController, ACesiumDISEntityActor* EntityActor);
```

修改后的 public 部分应为：

```cpp
public:
	void SetViewMode(APlayerController* PlayerController, ACesiumDISEntityActor* EntityActor, ECesiumDISEntityViewMode NewMode);
	void RestoreFreeView(APlayerController* PlayerController);

	ECesiumDISEntityViewMode GetViewMode() const { return ViewMode; }

	/** Returns the currently tracked entity, or nullptr if in FreeFlying mode. */
	ACesiumDISEntityActor* GetTrackedEntity() const { return TrackedEntity.Get(); }
```

- [ ] **Step 2: 从 CesiumDISCameraRigComponent.cpp 移除 CycleViewMode 实现**

在 `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.cpp` 中，删除整个 `CycleViewMode` 方法（从 `ECesiumDISEntityViewMode UCesiumDISCameraRigComponent::CycleViewMode` 到其对应的结束大括号）。

修改后的文件应仅包含 `SetViewMode` 和 `RestoreFreeView` 两个方法。

- [ ] **Step 3: 从 CesiumDISEntityActor.cpp 移除 WorldOrbit 分支**

在 `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp` 的 `ApplyCameraViewMode()` 中，删除 `case ECesiumDISEntityViewMode::WorldOrbit:` 分支：

```cpp
// 删除这段:
	case ECesiumDISEntityViewMode::WorldOrbit:
		// Use world rotation so the camera stays fixed in world space.
		CameraBoom->TargetArmLength = CameraOrbitDistance;
		CameraBoom->SetWorldRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
		break;
```

在 `UpdateFollowCameraTransform()` 中，将条件分支简化为仅保留 `SetRelativeRotation`：

```cpp
// 旧代码:
	if (CurrentCameraViewMode == ECesiumDISEntityViewMode::WorldOrbit)
	{
		CameraBoom->SetWorldRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
	}
	else
	{
		CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
	}

// 替换为:
	CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
```

同时更新注释（第 78 行和第 217-218 行），将 `LocalOrbit/WorldOrbit` 改为仅 `LocalOrbit`：

```cpp
// 第 78 行注释改为:
// Smooth camera orbit in LocalOrbit mode
```

```cpp
// 第 217-218 行注释改为:
// LocalOrbit: relative rotation (follows entity rotation)
```

- [ ] **Step 4: 从 CesiumDISDemoManager.h 移除旧方法声明**

在 `Source/cesium_dis/DIS/CesiumDISDemoManager.h` 中，删除以下三行声明：

```cpp
// 删除:
	void HandleSwitchCameraShortcut();
```

```cpp
// 删除:
	FReply HandleWorldOrbitClicked();
	FReply HandleSwitchCameraClicked();
```

- [ ] **Step 5: 从 CesiumDISDemoManager.cpp 移除旧方法实现和引用**

在 `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp` 中：

**5a.** 从 `BindKeyboardShortcuts()` 中删除 SwitchCamera 绑定行：

```cpp
// 删除:
	PC->InputComponent->BindAction(TEXT("SwitchCamera"), IE_Pressed, this, &ACesiumDISDemoManager::HandleSwitchCameraShortcut);
```

**5b.** 删除 `HandleSwitchCameraShortcut()` 方法整体（约第 161-178 行）。

**5c.** 删除 `HandleWorldOrbitClicked()` 方法整体（约第 757-767 行）。

**5d.** 删除 `HandleSwitchCameraClicked()` 方法整体（约第 769-773 行）。

**5e.** 在 `Tick()` 中，将 WorldOrbit 条件移除：

```cpp
// 旧:
		if (Mode == ECesiumDISEntityViewMode::LocalOrbit || Mode == ECesiumDISEntityViewMode::WorldOrbit)

// 新:
		if (Mode == ECesiumDISEntityViewMode::LocalOrbit)
```

同时更新注释：
```cpp
// 旧:
	// Handle mouse input for both LocalOrbit and WorldOrbit modes.
// 新:
	// Handle mouse input for LocalOrbit mode.
```

**5f.** 在 `CreateStatusPanel()` 的 `MakeStatusText` lambda 中，删除 WorldOrbit case：

```cpp
// 删除:
		case ECesiumDISEntityViewMode::WorldOrbit:
			ViewModeText = TEXT("World");
			break;
```

**5g.** 在 `CreateEntitiesPanel()` 中，删除"世界环绕"和"切换相机"按钮（删除两个 `SUniformGridPanel::Slot`）：

```cpp
// 删除这两个 Slot:
					+ SUniformGridPanel::Slot(0, 2)
					[
						SNew(SButton).Text(FText::FromString(TEXT("世界环绕"))).OnClicked_UObject(this, &ACesiumDISDemoManager::HandleWorldOrbitClicked)
					]
					+ SUniformGridPanel::Slot(1, 2)
					[
						SNew(SButton).Text(FText::FromString(TEXT("切换相机 (Tab)"))).OnClicked_UObject(this, &ACesiumDISDemoManager::HandleSwitchCameraClicked)
					]
```

- [ ] **Step 6: 验证编译**

Run: 在 UE 编辑器中触发编译（或通过命令行编译）
Expected: 编译成功，无 WorldOrbit 或 CycleViewMode 相关错误

- [ ] **Step 7: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h Source/cesium_dis/DIS/CesiumDISCameraRigComponent.cpp Source/cesium_dis/DIS/CesiumDISEntityActor.cpp Source/cesium_dis/DIS/CesiumDISDemoManager.h Source/cesium_dis/DIS/CesiumDISDemoManager.cpp
git commit -m "refactor: remove CycleViewMode and all WorldOrbit references"
```

---

### Task 4: 新增 L 键快捷键绑定

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`

- [ ] **Step 1: 在 CesiumDISDemoManager.h 中添加 HandleLocalOrbitShortcut 声明**

在 `HandleToggleOptionsShortcut()` 声明之后添加：

```cpp
	void HandleLocalOrbitShortcut();
```

- [ ] **Step 2: 在 CesiumDISDemoManager.cpp 中实现 HandleLocalOrbitShortcut**

在 `HandleToggleOptionsShortcut()` 实现之后添加：

```cpp
void ACesiumDISDemoManager::HandleLocalOrbitShortcut()
{
	HandleLockSelectedEntityClicked();
}
```

- [ ] **Step 3: 在 BindKeyboardShortcuts() 中绑定 L 键**

在 `HandleToggleOptionsShortcut` 绑定行之后添加：

```cpp
	PC->InputComponent->BindAction(TEXT("LocalOrbit"), IE_Pressed, this, &ACesiumDISDemoManager::HandleLocalOrbitShortcut);
```

- [ ] **Step 4: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISDemoManager.h Source/cesium_dis/DIS/CesiumDISDemoManager.cpp
git commit -m "feat: add L key shortcut for LocalOrbit"
```

---

### Task 5: 新增相机灵敏度设置结构体

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISSettings.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.h`

- [ ] **Step 1: 在 CesiumDISSettings.h 中添加 FCesiumDISCameraSettings 结构体**

在 `FCesiumDISVisualizationSettings` 结构体之后、`UCesiumDISSettings` 类之前添加：

```cpp
USTRUCT(BlueprintType)
struct FCesiumDISCameraSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "0.01", ClampMax = "10.0"))
	float OrbitRotationSensitivity = 1.0f;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "1.0", ClampMax = "10000.0"))
	float ZoomSensitivity = 500.0f;
};
```

在 `UCesiumDISSettings` 类中，`Visualization` 属性之后添加：

```cpp
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Camera")
	FCesiumDISCameraSettings Camera;
```

- [ ] **Step 2: 在 CesiumDISEntityActor.h 中调整灵敏度默认值**

将 `OrbitRotationSensitivity` 默认值从 `0.18f` 改为 `1.0f`，`ZoomSensitivity` 从 `160.0f` 改为 `500.0f`：

```cpp
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "0.1"))
	float OrbitRotationSensitivity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "0.1"))
	float ZoomSensitivity = 500.0f;
```

- [ ] **Step 3: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISSettings.h Source/cesium_dis/DIS/CesiumDISEntityActor.h
git commit -m "feat: add FCesiumDISCameraSettings struct and update sensitivity defaults"
```

---

### Task 6: 修复灵敏度双重乘法并添加 Options 面板控件

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`

- [ ] **Step 1: 在 CesiumDISDemoManager.h 中添加灵敏度成员**

在 `EntityTimeoutTextBox` 声明之后添加：

```cpp
	TSharedPtr<SEditableTextBox> OrbitSensitivityTextBox;
	TSharedPtr<SEditableTextBox> ZoomSensitivityTextBox;
```

在 `bHasSelectedEntity` 声明之前添加：

```cpp
	float CurrentOrbitSensitivity = 1.0f;
	float CurrentZoomSensitivity = 500.0f;
```

- [ ] **Step 2: 在 BeginPlay() 中从设置读取初始灵敏度值**

在 `CesiumDISDemoManager.cpp` 的 `BeginPlay()` 中，在读取 Settings 的代码块内（`if (const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>())` 块内）追加：

```cpp
		CurrentOrbitSensitivity = Settings->Camera.OrbitRotationSensitivity;
		CurrentZoomSensitivity = Settings->Camera.ZoomSensitivity;
```

- [ ] **Step 3: 在 CreateOptionsPanel() 中创建灵敏度文本框**

在 `EntityTimeoutTextBox` 创建行之后添加：

```cpp
	OrbitSensitivityTextBox = SNew(SEditableTextBox).Text(FText::FromString(FString::SanitizeFloat(CurrentOrbitSensitivity, 2)));
	ZoomSensitivityTextBox = SNew(SEditableTextBox).Text(FText::FromString(FString::SanitizeFloat(CurrentZoomSensitivity, 2)));
```

在 Options 面板的 SVerticalBox 中，在 Entity Timeout 文本框 Slot 之后、Movement Mode 按钮 Slot 之前，添加两个灵敏度控件：

```cpp
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("环绕旋转灵敏度")))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
					[
						OrbitSensitivityTextBox.ToSharedRef()
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("缩放灵敏度")))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
					[
						ZoomSensitivityTextBox.ToSharedRef()
					]
```

- [ ] **Step 4: 在 ApplyOptionsPanelValues() 中读取并应用灵敏度**

在 `ApplyOptionsPanelValues()` 方法末尾（`PduRouter` 更新之前）添加：

```cpp
	if (OrbitSensitivityTextBox.IsValid())
	{
		CurrentOrbitSensitivity = FMath::Clamp(FCString::Atof(*OrbitSensitivityTextBox->GetText().ToString()), 0.01f, 10.0f);
		OrbitSensitivityTextBox->SetText(FText::FromString(FString::SanitizeFloat(CurrentOrbitSensitivity, 2)));
	}

	if (ZoomSensitivityTextBox.IsValid())
	{
		CurrentZoomSensitivity = FMath::Clamp(FCString::Atof(*ZoomSensitivityTextBox->GetText().ToString()), 1.0f, 10000.0f);
		ZoomSensitivityTextBox->SetText(FText::FromString(FString::SanitizeFloat(CurrentZoomSensitivity, 2)));
	}

	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (Pair.Value)
		{
			Pair.Value->OrbitRotationSensitivity = CurrentOrbitSensitivity;
			Pair.Value->ZoomSensitivity = CurrentZoomSensitivity;
		}
	}
```

- [ ] **Step 5: 在 FindOrSpawnEntity() 中将灵敏度应用到新实体**

在 `CesiumDISDemoManager.cpp` 的 `FindOrSpawnEntity()` 方法中，在 `NewActor->SetVisualizationOptions(...)` 调用之后添加：

```cpp
		NewActor->OrbitRotationSensitivity = CurrentOrbitSensitivity;
		NewActor->ZoomSensitivity = CurrentZoomSensitivity;
```

- [ ] **Step 6: 修复 Tick() 中的双重乘法**

在 `CesiumDISDemoManager.cpp` 的 `Tick()` 中，将硬编码乘法移除：

```cpp
// 旧:
			if (PlayerController->IsInputKeyDown(EKeys::LeftMouseButton))
			{
				EntityActor->AddCameraOrbitInput(MouseX * 0.18f, MouseY * 0.18f);
			}

				const float WheelDelta = PlayerController->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
				if (!FMath::IsNearlyZero(WheelDelta))
				{
					EntityActor->AddCameraZoomInput(-WheelDelta * 160.0f);
				}

// 新:
			if (PlayerController->IsInputKeyDown(EKeys::LeftMouseButton))
			{
				EntityActor->AddCameraOrbitInput(MouseX, MouseY);
			}

				const float WheelDelta = PlayerController->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
				if (!FMath::IsNearlyZero(WheelDelta))
				{
					EntityActor->AddCameraZoomInput(-WheelDelta);
				}
```

- [ ] **Step 7: 验证编译**

Run: 在 UE 编辑器中触发编译
Expected: 编译成功

- [ ] **Step 8: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISDemoManager.h Source/cesium_dis/DIS/CesiumDISDemoManager.cpp
git commit -m "fix: remove double multiplication in sensitivity, add Options panel controls"
```

---

### Task 7: 修复状态面板位置和快捷键提示

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`

- [ ] **Step 1: 修改状态面板位置为左上角**

在 `CreateStatusPanel()` 中，将 SOverlay::Slot 的对齐和 Padding 修改为：

```cpp
// 旧:
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.0f, 20.0f, 0.0f, 0.0f))

// 新:
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(1.0f, 1.0f, 0.0f, 0.0f))
```

- [ ] **Step 2: 更新快捷键提示文本**

在 `MakeStatusText` lambda 中，将格式字符串更新为：

```cpp
// 旧:
	return FText::FromString(FString::Printf(
		TEXT("CESIUM DIS | %s | %d 单位 | %s | Keys: N=Free M=Next Tab=Switch O=Orbit"),
		Status.bListening ? TEXT("监听中") : TEXT("已停止"),
		Status.TrackedEntityCount,
		*ViewModeText
	));

// 新:
	return FText::FromString(FString::Printf(
		TEXT("CESIUM DIS | %s | %d 单位 | %s | Keys: N=Free M=Next L=Orbit O=Options"),
		Status.bListening ? TEXT("监听中") : TEXT("已停止"),
		Status.TrackedEntityCount,
		*ViewModeText
	));
```

- [ ] **Step 3: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISDemoManager.cpp
git commit -m "fix: move status panel to top-left corner, update shortcut hints"
```

---

### Task 8: 修复 Billboard 每帧更新

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`

- [ ] **Step 1: 在 Tick() 中添加 UpdateLabel() 调用**

在 `CesiumDISEntityActor.cpp` 的 `Tick()` 方法中，在 `UpdateFollowCameraTransform(DeltaTime)` 之后添加 `UpdateLabel()`：

```cpp
void ACesiumDISEntityActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Smooth camera orbit in LocalOrbit mode
	UpdateFollowCameraTransform(DeltaTime);

	// Billboard: update label orientation every frame to face camera
	UpdateLabel();

	if (!ReceiveComponent)
	{
		return;
	}

	FEntityStatePDU DeadReckonedPdu;
	if (ReceiveComponent->ComputeStateForTick(DeltaTime, DeadReckonedPdu))
	{
		ApplyStateToCesium(DeadReckonedPdu, false);
	}
}
```

- [ ] **Step 2: 验证编译**

Run: 在 UE 编辑器中触发编译
Expected: 编译成功

- [ ] **Step 3: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISEntityActor.cpp
git commit -m "fix: call UpdateLabel every frame for proper billboard behavior"
```

---

### Task 9: 最终编译验证和手动测试

**Files:** 无代码改动

- [ ] **Step 1: 完整编译**

Run: 在 UE 编辑器中执行完整编译
Expected: 0 errors, 0 warnings（无新增警告）

- [ ] **Step 2: 运行单元测试**

Run: 在 UE 编辑器中运行自动化测试 `cesium_dis.DIS.Camera.*`
Expected:
- `ModeText` 测试通过（3 个断言：FreeFlying、DirectView、LocalOrbit）
- `StateTransitions` 测试通过（4 个断言：默认 FreeFlying、DirectView 可选、LocalOrbit 可选、清除后恢复 FreeFlying）

- [ ] **Step 3: PIE 手动测试 — 加速移动**

1. 启动 PIE
2. 按 N 进入自由飞行模式
3. 按 W 移动，观察速度
4. 按住 Shift 再按 W，观察速度应明显加快
5. 松开 Shift，速度恢复

- [ ] **Step 4: PIE 手动测试 — 快捷键**

1. 按 L — 应进入本地环绕模式（状态栏显示 Orbit）
2. 按 O — 应切换 Options 面板显示/隐藏
3. 按 N — 应回到自由飞行
4. 按 M — 应切换到下一个实体的直接视角
5. 按 Tab — 应无反应

- [ ] **Step 5: PIE 手动测试 — 灵敏度**

1. 按 L 进入本地环绕
2. 左键拖拽 — 应流畅旋转，灵敏度合理（每像素约 1 度）
3. 滚轮 — 应缩放距离，灵敏度合理（每刻度约 500 单位）
4. 按 O 打开 Options 面板
5. 修改"环绕旋转灵敏度"为 2.0，点击 Start Capture 应用
6. 左键拖拽 — 旋转应更快
7. 修改"缩放灵敏度"为 100，点击 Start Capture 应用
8. 滚轮 — 缩放应更慢

- [ ] **Step 6: PIE 手动测试 — 状态面板位置**

1. 观察状态面板 — 应在屏幕左上角，距左边缘和上边缘各 1px
2. 不应在屏幕顶部居中

- [ ] **Step 7: PIE 手动测试 — Billboard**

1. 确保有实体在场景中且标签可见
2. 按 N 进入自由飞行
3. 用 WASD 和鼠标移动相机
4. 标签应始终面朝相机（屏幕朝向），不随实体旋转

- [ ] **Step 8: PIE 手动测试 — UI 清理**

1. 检查右下角实体面板 — 不应有"世界环绕"按钮
2. 不应有"切换相机 (Tab)"按钮

- [ ] **Step 9: 最终 Commit（如有测试文档更新）**

```bash
git add docs/Testing_Checklist.md docs/Implementation_Summary.md
git commit -m "docs: update testing checklist and implementation summary"
```
