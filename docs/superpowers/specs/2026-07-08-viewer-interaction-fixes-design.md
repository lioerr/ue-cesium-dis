# Viewer 交互修复与优化设计规格

> **日期**: 2026-07-08
> **项目**: cesium_dis_open
> **状态**: 已批准

---

## 1. 概述

本文档描述对 Cesium DIS Viewer 项目的 7 项交互修复与优化，涵盖加速移动、视角模式精简、灵敏度配置化、UI 布局调整和 Billboard 修复。

### 1.1 问题清单

| 编号 | 问题 | 根因 |
|------|------|------|
| 1 | 加速移动（Shift）无法使用 | `DefaultInput.ini` 缺少 `Boost` Action 映射 |
| 3 | 本地环绕快捷键冲突 O 键 | O 键同时绑定了 Options 面板和被误标为 Orbit |
| 3 | 鼠标滚轮太灵敏 | 双重乘法：`160 × 160 = 25600` |
| 3 | 鼠标左键拖拽太迟钝 | 双重乘法：`0.18 × 0.18 = 0.0324` |
| 3 | 灵敏度参数不可运行时配置 | 仅存在于 EntityActor 的 UPROPERTY，无 UI 控件 |
| 3 | 快捷键提示需在同一行 | 当前已单行，需更新内容 |
| 4 | 不需要世界环绕 | WorldOrbit 模式冗余 |
| 5 | 不需要视角循环切换 | CycleViewMode/SwitchCamera 冗余 |
| 6 | 状态面板位置不对 | 当前居中，应左上角贴边 1px |
| 7 | Billboard 未始终面朝屏幕 | `UpdateLabel()` 仅初始化时调用，未在 Tick 中更新 |

---

## 2. 详细设计

### 2.1 加速移动修复

**文件**: `Config/DefaultInput.ini`

`AGlobeAwareDefaultPawn` 继承自 `ADefaultPawn`，内部绑定 `"Boost"` Action（`IE_Pressed` → `Boost()`，`IE_Released` → `UnBoost()`）。当前项目未配置此映射，导致 Shift 无效。

**改动**: 新增 Boost Action 映射到 LeftShift：

```ini
+ActionMappings=(ActionName="Boost",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=LeftShift)
```

无需修改 C++ 代码，`ADefaultPawn` 内部已处理。

### 2.2 移除世界环绕（WorldOrbit）

**涉及文件**:

1. **`CesiumDISCameraTypes.h`**
   - 从 `ECesiumDISEntityViewMode` 枚举中移除 `WorldOrbit`
   - 从 `CesiumDISEntityViewModeToText()` 中移除 `WorldOrbit` 分支

2. **`CesiumDISCameraRigComponent.h`**
   - 移除 `CycleViewMode()` 方法声明

3. **`CesiumDISCameraRigComponent.cpp`**
   - 移除 `CycleViewMode()` 方法实现

4. **`CesiumDISEntityActor.cpp`** — `ApplyCameraViewMode()`
   - 移除 `case ECesiumDISEntityViewMode::WorldOrbit:` 分支

5. **`CesiumDISEntityActor.cpp`** — `UpdateFollowCameraTransform()`
   - 移除 `WorldOrbit` 条件分支，仅保留 `SetRelativeRotation`（LocalOrbit 行为）

6. **`CesiumDISDemoManager.h`**
   - 移除 `HandleSwitchCameraShortcut()`、`HandleSwitchCameraClicked()`、`HandleWorldOrbitClicked()` 声明

7. **`CesiumDISDemoManager.cpp`**
   - 移除上述三个方法的实现
   - 从 `BindKeyboardShortcuts()` 中移除 `SwitchCamera` 绑定
   - 从 `CreateEntitiesPanel()` 中移除"世界环绕"和"切换相机 (Tab)"按钮
   - `Tick()` 中将 `if (Mode == LocalOrbit || Mode == WorldOrbit)` 改为 `if (Mode == LocalOrbit)`
   - `CreateStatusPanel()` 的 `MakeStatusText` lambda 中移除 `case ECesiumDISEntityViewMode::WorldOrbit:` 分支

8. **`Config/DefaultInput.ini`**
   - 移除 `SwitchCamera` Action 映射

### 2.3 本地环绕快捷键改为 L

**涉及文件**:

1. **`Config/DefaultInput.ini`** — 新增映射：
```ini
+ActionMappings=(ActionName="LocalOrbit",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=L)
```

2. **`CesiumDISDemoManager.h`** — 新增声明：
```cpp
void HandleLocalOrbitShortcut();
```

3. **`CesiumDISDemoManager.cpp`** — 实现：
```cpp
void ACesiumDISDemoManager::HandleLocalOrbitShortcut()
{
    HandleLockSelectedEntityClicked();
}
```

4. **`CesiumDISDemoManager.cpp`** — `BindKeyboardShortcuts()` 中新增：
```cpp
PC->InputComponent->BindAction(TEXT("LocalOrbit"), IE_Pressed, this, &ACesiumDISDemoManager::HandleLocalOrbitShortcut);
```

### 2.4 灵敏度修复与可配置化

#### 2.4.1 双重乘法 Bug 修复

**当前代码** (`CesiumDISDemoManager.cpp` — `Tick()`):
```cpp
// 环绕 — 硬编码 0.18 乘法
EntityActor->AddCameraOrbitInput(MouseX * 0.18f, MouseY * 0.18f);
// 缩放 — 硬编码 160.0 乘法
EntityActor->AddCameraZoomInput(-WheelDelta * 160.0f);
```

**`AddCameraOrbitInput()` 内部**:
```cpp
TargetOrbitYawDegrees += YawDelta * OrbitRotationSensitivity;  // 0.18
```

**实际灵敏度**: `MouseDelta × 0.18 × 0.18 = 0.0324`（太迟钝）
**实际缩放**: `WheelDelta × 160 × 160 = 25600`（太灵敏）

**修复**: 移除 `Tick()` 中的硬编码乘法，仅由 `OrbitRotationSensitivity` / `ZoomSensitivity` 控制：
```cpp
EntityActor->AddCameraOrbitInput(MouseX, MouseY);
EntityActor->AddCameraZoomInput(-WheelDelta);
```

#### 2.4.2 配置持久化

**`CesiumDISSettings.h`** — 新增结构体：
```cpp
USTRUCT(BlueprintType)
struct FCesiumDISCameraSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Cesium DIS|Camera", meta=(ClampMin="0.01", ClampMax="10.0"))
    float OrbitRotationSensitivity = 1.0f;

    UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Cesium DIS|Camera", meta=(ClampMin="1.0", ClampMax="10000.0"))
    float ZoomSensitivity = 500.0f;
};
```

在 `UCesiumDISSettings` 中添加：
```cpp
UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category="Cesium DIS|Camera")
FCesiumDISCameraSettings Camera;
```

#### 2.4.3 默认值调整

**`CesiumDISEntityActor.h`**:
```cpp
float OrbitRotationSensitivity = 1.0f;   // 旧: 0.18f
float ZoomSensitivity = 500.0f;           // 旧: 160.0f
```

参考 cesium2 项目：`RotationSensitivity = 0.5`，`ZoomSensitivity = 1000`。考虑当前项目使用 `GetInputMouseDelta`（返回像素位移）而非 `GetMousePosition` 差值，默认 1.0 旋转灵敏度对应每像素 1 度旋转，500 缩放灵敏度对应每滚轮刻度 500 单位距离变化。

#### 2.4.4 Options 面板 UI

**`CesiumDISDemoManager.h`** — 新增成员：
```cpp
TSharedPtr<SEditableTextBox> OrbitSensitivityTextBox;
TSharedPtr<SEditableTextBox> ZoomSensitivityTextBox;
float CurrentOrbitSensitivity = 1.0f;
float CurrentZoomSensitivity = 500.0f;
```

**`CesiumDISDemoManager.cpp`** — `CreateOptionsPanel()` 中新增两个文本框（在 Movement Mode 按钮之前）：
```
环绕旋转灵敏度
[ 1.0 ]

缩放灵敏度
[ 500.0 ]
```

**`ApplyOptionsPanelValues()`** 中读取并应用：
```cpp
// 读取 UI 值
CurrentOrbitSensitivity = FCString::Atof(*OrbitSensitivityTextBox->GetText().ToString());
CurrentZoomSensitivity = FCString::Atof(*ZoomSensitivityTextBox->GetText().ToString());

// 应用到所有实体
for (const auto& Pair : EntityActors)
{
    if (Pair.Value)
    {
        Pair.Value->OrbitRotationSensitivity = CurrentOrbitSensitivity;
        Pair.Value->ZoomSensitivity = CurrentZoomSensitivity;
    }
}
```

**`BeginPlay()`** 中从 `UCesiumDISSettings` 读取初始值：
```cpp
if (const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>())
{
    CurrentOrbitSensitivity = Settings->Camera.OrbitRotationSensitivity;
    CurrentZoomSensitivity = Settings->Camera.ZoomSensitivity;
}
```

#### 2.4.5 配置文件

**`Config/DefaultGame.ini`** — 在 `[/Script/cesium_dis.CesiumDISSettings]` 中添加：
```ini
Camera=(OrbitRotationSensitivity=1.000000,ZoomSensitivity=500.000000)
```

### 2.5 状态面板位置调整

**`CesiumDISDemoManager.cpp`** — `CreateStatusPanel()`:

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

### 2.6 Billboard 修复

**问题**: `UpdateLabel()` 仅在 `InitializeFromEntityState()` 中调用一次。相机移动后，标签不再面朝屏幕。

**`CesiumDISEntityActor.cpp`** — `Tick()` 中新增调用：
```cpp
void ACesiumDISEntityActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UpdateFollowCameraTransform(DeltaTime);
    UpdateLabel();  // 新增：每帧更新标签朝向
    // ... dead reckoning
}
```

`UpdateLabel()` 中的 Billboard 旋转逻辑保持现有实现（使用相机四元数计算），只需确保每帧调用即可。

### 2.7 快捷键提示更新

**`CesiumDISDemoManager.cpp`** — `CreateStatusPanel()` 中的 `MakeStatusText` lambda：

```cpp
// 旧:
TEXT("CESIUM DIS | %s | %d 单位 | %s | Keys: N=Free M=Next Tab=Switch O=Orbit")

// 新:
TEXT("CESIUM DIS | %s | %d 单位 | %s | Keys: N=Free M=Next L=Orbit O=Options")
```

保持单行格式。

### 2.8 测试文件更新

**文件**: `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp`

移除引用 `WorldOrbit` 的测试用例：

1. **`FCesiumDISCameraModeTextTest`** — 移除第 14 行：
   ```cpp
   // 移除:
   TestEqual(TEXT("World orbit text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::WorldOrbit), FString(TEXT("世界环绕")));
   ```

2. **`FCesiumDISCameraModeStateTest`** — 移除第 28-29 行：
   ```cpp
   // 移除:
   Rig->SetViewModeForTest(ECesiumDISEntityViewMode::WorldOrbit);
   TestEqual(TEXT("WorldOrbit can be selected"), Rig->GetViewMode(), ECesiumDISEntityViewMode::WorldOrbit);
   ```
   保留 DirectView 和 FreeFlying 的测试用例。

---

## 3. 涉及文件汇总

| 文件 | 改动类型 | 涉及问题 |
|------|----------|----------|
| `Config/DefaultInput.ini` | 新增 Boost、LocalOrbit 映射；移除 SwitchCamera | #1, #3, #5 |
| `Config/DefaultGame.ini` | 新增 Camera 灵敏度默认值 | #3 |
| `Source/.../CesiumDISCameraTypes.h` | 移除 WorldOrbit 枚举值 | #4 |
| `Source/.../CesiumDISCameraRigComponent.h` | 移除 CycleViewMode 声明 | #5 |
| `Source/.../CesiumDISCameraRigComponent.cpp` | 移除 CycleViewMode 实现 | #5 |
| `Source/.../CesiumDISEntityActor.h` | 调整灵敏度默认值 | #3 |
| `Source/.../CesiumDISEntityActor.cpp` | 移除 WorldOrbit 分支；Tick 加 UpdateLabel | #3, #4, #7 |
| `Source/.../CesiumDISSettings.h` | 新增 FCesiumDISCameraSettings | #3 |
| `Source/.../CesiumDISDemoManager.h` | 移除旧方法声明；新增 L 键方法和灵敏度成员 | #3, #4, #5 |
| `Source/.../CesiumDISDemoManager.cpp` | 主要改动文件：修复 Tick、更新 UI、移除功能 | #3, #4, #5, #6, #7 |
| `Source/.../Private/Tests/CesiumDISCameraModeTests.cpp` | 移除 WorldOrbit 相关测试用例 | #4 |

---

## 4. 测试验证

### 4.1 功能测试

| 测试项 | 预期行为 |
|--------|----------|
| FreeFlying 模式按 Shift | 移动速度明显加快 |
| 按 L 键 | 进入本地环绕模式 |
| 按 O 键 | 切换 Options 面板（不进入环绕） |
| 按 N 键 | 回到自由飞行 |
| 按 M 键 | 切换到下一个实体的直接视角 |
| 按 Tab 键 | 无反应（已移除） |
| 本地环绕左键拖拽 | 流畅旋转，灵敏度合理 |
| 本地环绕滚轮 | 缩放距离，灵敏度合理 |
| Options 面板修改灵敏度 | 即时生效到所有实体 |
| 状态面板位置 | 屏幕左上角，距边缘 1px |
| 标签 Billboard | 始终面朝相机，移动相机时标签跟随旋转 |
| 无"世界环绕"按钮 | UI 中不存在 |
| 无"切换相机"按钮 | UI 中不存在 |

### 4.2 回归测试

- 网络监听/停止功能正常
- 实体接收和显示正常
- 实体超时移除后自动恢复自由视角
- 航位推算三种模式正常切换

---

## 5. 设计决策记录

1. **为什么选 L 键**: L 代表 Lock/Local，语义直观，不与现有快捷键冲突（N/M/O 均已占用）。

2. **为什么默认 OrbitRotationSensitivity = 1.0**: 当前项目使用 `GetInputMouseDelta` 返回像素位移。1.0 对应每像素 1 度旋转，参考 cesium2 的 0.5（其使用 `GetMousePosition` 差值，数据特性不同），1.0 是合理起点。

3. **为什么默认 ZoomSensitivity = 500.0**: 滚轮 `GetInputAnalogKeyState` 返回 ±1.0。500 对应每滚轮刻度 500 单位距离变化，在 250-12000 的距离范围内合理。

4. **为什么不移除 `SwitchCamera` 对应的输入处理**: `HandleSwitchCameraShortcut()` 内部调用 `CameraRig->CycleViewMode()`，该方法将被完全移除，因此处理函数一并移除。

5. **为什么 UpdateLabel 放在 Tick 而非 Timer**: 标签需要每帧跟随相机旋转，Timer 会有延迟。Tick 中调用开销极小（仅一次四元数计算）。
