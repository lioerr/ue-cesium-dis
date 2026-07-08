# Viewer 交互逻辑移植方案

> **日期**: 2026-07-08
> **目标**: 将 `DISForUnrealExample-ue5` 项目的 Viewer 交互体验完整移植到 `cesium_dis_open`
> **参考项目**: `DISForUnrealExample-ue5` (GRILL DIS 示例) + `cesium2` (Cesium 参考项目)

---

## 目录

1. [现状诊断](#1-现状诊断)
2. [移植目标](#2-移植目标)
3. [技术方案](#3-技术方案)
4. [实施步骤](#4-实施步骤)
5. [代码变更清单](#5-代码变更清单)
6. [验收标准](#6-验收标准)
7. [风险与注意事项](#7-风险与注意事项)

---

## 1. 现状诊断

### 1.1 当前交互缺陷总览

| 缺陷 | 影响 | 严重度 |
|------|------|--------|
| **无自由飞行模式** — 启动后相机静止在默认位置，无法用 WASD 在地球上飞行 | 用户无法自由探索场景 | 严重 |
| **无键盘快捷键** — 所有操作只能通过 UI 按钮点击 | 操作效率极低 | 高 |
| **无输入映射** — `DefaultInput.ini` 没有任何 Action/Axis 映射 | 无法扩展键盘/鼠标交互 | 高 |
| **DeltaTime 硬编码** — `UpdateFollowCameraTransform` 使用 `0.016f` 而非实际帧时间 | 高帧率/低帧率下相机抖动 | 中 |
| **WorldOrbit 无鼠标输入** — 只有 LocalOrbit 处理鼠标拖拽，WorldOrbit 完全不响应 | WorldOrbit 模式不可用 | 高 |
| **实体销毁不回退视角** — 选中实体被移除后视角停留在已销毁的 Actor 上 | 视角丢失 | 中 |
| **实体列表不可点击** — 纯文本显示，无法选择实体 | 只能通过"选择下一个"按钮循环 | 低 |
| **无相机模式快速切换** — 不能用 Tab 循环切换 DirectView/LocalOrbit/WorldOrbit | 操作繁琐 | 中 |
| **环绕操作仅限右键** — 不符合通用操作习惯 | 用户直觉差 | 低 |

### 1.2 当前架构分析

```
ACesiumDISDemoManager (Actor)  ←─ God Actor，承担全部职责
  ├── Tick: 仅处理 LocalOrbit 的右键拖拽和滚轮
  ├── Slate UI: 选项/状态/实体/详情面板
  ├── 网络管理: 委托给 UCesiumDISNetworkSubsystem
  ├── PDU 路由: 委托给 UCesiumDISPduRouter
  ├── 实体注册表: TMap<FEntityID, ACesiumDISEntityActor*>
  └── 相机管理: UCesiumDISCameraRigComponent (极简，仅 SetViewMode/RestoreFreeView)

UCesiumDISCameraRigComponent
  ├── SetViewMode → SetViewTargetWithBlend(0.35s)
  ├── RestoreFreeView → 恢复 PreviousViewTarget
  └── 无 Tick，无输入处理

ACesiumDISEntityActor
  ├── SpringArm + Camera → 相机硬件在实体上
  ├── ApplyCameraViewMode → 设置 SpringArm 的长度和旋转
  ├── AddCameraOrbitInput → 修改 TargetOrbit 值
  ├── UpdateFollowCameraTransform → FInterpTo 平滑（但 DeltaTime 硬编码）
  └── 无自由飞行逻辑（FreeFlying 模式下不做任何事）

当前 GameMode/Pawn
  └── 未定义 — 使用 UE 默认 GameMode，无自定义 Pawn
      → 玩家只是一个没有 Pawn 的 Spectator
      → 没有 WASD 移动能力
```

### 1.3 关键瓶颈

1. **没有 Pawn** — 项目没有定义 GameMode 的 DefaultPawnClass，玩家在 FreeFlying 模式下无法移动
2. **输入未结构化** — 鼠标输入直接在 DemoManager::Tick 中硬编码读取，无法复用
3. **相机宿主耦合** — SpringArm+Camera 挂在实体 Actor 上，FreeFlying 时相机回到无 Pawn 的 Spectator
4. **WorldOrbit 未实现输入** — Tick 中只判断 `LocalOrbit`，WorldOrbit 完全没有鼠标处理

---

## 2. 移植目标

### 2.1 核心目标

将 `DISForUnrealExample-ue5` 的 Viewer 角色交互体验完整移植：

| 功能 | 示例项目行为 | 移植后目标行为 |
|------|-------------|---------------|
| **自由飞行** | WASD 移动 + 鼠标拖拽环视 + 滚轮调速 | WASD 移动 + 鼠标右键拖拽环视 + 滚轮调速 |
| **直接视角** | 固定在实体前方，随实体移动和旋转 | 固定在实体前方，随实体移动和旋转 |
| **本地环绕** | 围绕实体旋转，随实体旋转，鼠标拖拽+滚轮缩放 | 围绕实体旋转，随实体旋转，鼠标拖拽+滚轮缩放 |
| **世界环绕** | 围绕实体旋转，不随实体旋转，鼠标拖拽+滚轮缩放 | 围绕实体旋转，不随实体旋转，鼠标拖拽+滚轮缩放 |
| **快捷键 N** | 切换到 Free Flying | 切换到 Free Flying |
| **快捷键 M** | 切换到下一个实体的 Direct View | 切换到下一个实体的 Direct View |
| **快捷键 Tab** | 循环切换相机模式 | 循环切换相机模式 |
| **实体销毁** | 自动回退 Free Flying | 自动回退 Free Flying |

### 2.2 移植策略选择

**推荐方案：使用 Cesium 的 `AGlobeAwareDefaultPawn`**

理由：
- 示例项目的 Viewer 角色直接使用 Cesium 的 `DynamicPawn`（即 `AGlobeAwareDefaultPawn`）
- 当前项目已依赖 `CesiumRuntime` 模块，该类已可用
- `AGlobeAwareDefaultPawn` 内置地球感知的 WASD 移动、鼠标环视和碰撞检测
- 不需要从零实现自由飞行逻辑，大幅降低工作量

**备选方案：自研 `AOrbitCameraPawn`（参考 cesium2）**
- 优势：完全控制相机行为
- 劣势：需要重新实现地球感知移动、碰撞、坐标转换等大量基础功能
- 适用场景：如果 Cesium 的 GlobeAwareDefaultPawn 存在兼容性问题

---

## 3. 技术方案

### 3.1 整体架构

```
新建 ACesiumDISGameMode (GameModeBase)
  ├── DefaultPawnClass = AGlobeAwareDefaultPawn (Cesium 提供)
  └── PlayerControllerClass = APlayerController (默认即可)

ACesiumDISDemoManager (现有，增强)
  ├── Tick: 处理所有非 FreeFlying 模式的鼠标/键盘输入
  ├── 新增: SetupInputComponent — 绑定 Action/Axis 到快捷键
  ├── 新增: HandleFreeView — 快捷键 N
  ├── 新增: HandleNextDirectView — 快捷键 M
  ├── 新增: HandleSwitchCamera — 快捷键 Tab
  ├── 增强: RemoveStaleEntities → 销毁选中实体时自动回退 FreeView
  └── 增强: HandleRemoveEntityPDU → 同上

UCesiumDISCameraRigComponent (现有，增强)
  ├── 增强: SetViewMode → 保存 FreeFlying 时的 Pawn 引用
  ├── 增强: RestoreFreeView → 恢复到 PlayerController 的 Pawn
  └── 新增: CycleViewMode → 循环 DirectView → LocalOrbit → WorldOrbit

ACesiumDISEntityActor (现有，修复+增强)
  ├── 修复: UpdateFollowCameraTransform → 使用实际 DeltaTime
  ├── 增强: ApplyCameraViewMode → WorldOrbit 使用 SetWorldRotation
  └── 增强: 新增 GetCameraLocation → 供平滑过渡使用

Config/DefaultInput.ini (新增映射)
  ├── Action: FreeView (N), NextDirectView (M), SwitchCamera (Tab)
  └── Axis: MoveForward (W/S), MoveRight (A/D) — 供 GlobeAwareDefaultPawn 使用
```

### 3.2 相机模式状态机

```
                    ┌─────────────────────────────────────┐
                    │           Free Flying               │
                    │  (GlobeAwareDefaultPawn 控制)       │
                    │  WASD 移动 / 鼠标右键环视 / 滚轮调速 │
                    └────────┬────────────────────────────┘
                             │ N / Tab / UI按钮 / 双击实体
                    ┌────────▼────────────────────────────┐
                    │         Direct View                 │
                    │  (实体 SpringArm+Camera)             │
                    │  固定前向，随实体移动旋转             │
                    └────────┬────────────────────────────┘
                             │ Tab
                    ┌────────▼────────────────────────────┐
                    │       Local Orbit                    │
                    │  (实体 SpringArm+Camera)              │
                    │  随实体旋转 / 鼠标拖拽环绕 / 滚轮缩放 │
                    └────────┬────────────────────────────┘
                             │ Tab
                    ┌────────▼────────────────────────────┐
                    │       World Orbit                    │
                    │  (实体 SpringArm+Camera)              │
                    │  不随实体旋转 / 鼠标拖拽环绕 / 滚轮缩放│
                    └────────┬────────────────────────────┘
                             │ Tab → 回到 Direct View
                             │ N → 回到 Free Flying
                             │ M → 下一个实体 Direct View
```

### 3.3 输入映射设计

#### Action Mappings（按键动作）

```ini
; 视角切换快捷键
+ActionMappings=(ActionName="FreeView",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=N)
+ActionMappings=(ActionName="NextDirectView",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=M)
+ActionMappings=(ActionName="SwitchCamera",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=Tab)

; 选项面板切换
+ActionMappings=(ActionName="ToggleOptions",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=O)
```

#### Axis Mappings（轴向输入 — 供 GlobeAwareDefaultPawn）

Cesium 的 `AGlobeAwareDefaultPawn` 内部已绑定 `MoveForward`、`MoveRight` 等 Axis 名称。我们只需要在 `DefaultInput.ini` 中添加这些映射即可启用 WASD 移动：

```ini
+AxisMappings=(AxisName="MoveForward",Scale=1.000000,Key=W)
+AxisMappings=(AxisName="MoveForward",Scale=-1.000000,Key=S)
+AxisMappings=(AxisName="MoveRight",Scale=-1.000000,Key=A)
+AxisMappings=(AxisName="MoveRight",Scale=1.000000,Key=D)
+AxisMappings=(AxisName="MoveUp",Scale=1.000000,Key=SpaceBar)
+AxisMappings=(AxisName="MoveUp",Scale=-1.000000,Key=LeftControl)
+AxisMappings=(AxisName="TurnRate",Scale=1.000000,Key=Left)
+AxisMappings=(AxisName="TurnRate",Scale=-1.000000,Key=Right)
+AxisMappings=(AxisName="LookUpRate",Scale=1.000000,Key=Up)
+AxisMappings=(AxisName="LookUpRate",Scale=-1.000000,Key=Down)
```

> **注意**: `AGlobeAwareDefaultPawn` 自带鼠标右键拖拽环视功能，无需额外配置鼠标 Axis。

### 3.4 相机视角切换逻辑

```cpp
// UCesiumDISCameraRigComponent 增强

void SetViewMode(APlayerController* PC, ACesiumDISEntityActor* Entity, ECesiumDISEntityViewMode NewMode)
{
    // 从 FreeFlying 切出时，保存当前 Pawn 作为 PreviousViewTarget
    if (ViewMode == ECesiumDISEntityViewMode::FreeFlying && NewMode != ECesiumDISEntityViewMode::FreeFlying)
    {
        PreviousViewTarget = PC ? PC->GetPawn() : nullptr;
    }

    TrackedEntity = Entity;
    ViewMode = NewMode;

    if (Entity)
    {
        Entity->ApplyCameraViewMode(NewMode);
        if (PC)
        {
            PC->SetViewTargetWithBlend(Entity, 0.35f);
        }
    }
}

void RestoreFreeView(APlayerController* PC)
{
    ViewMode = ECesiumDISEntityViewMode::FreeFlying;
    TrackedEntity.Reset();

    if (PC && PreviousViewTarget.IsValid())
    {
        PC->SetViewTargetWithBlend(PreviousViewTarget.Get(), 0.35f);
    }
    else if (PC && PC->GetPawn())
    {
        // 回退到当前 Pawn（GlobeAwareDefaultPawn）
        PC->SetViewTargetWithBlend(PC->GetPawn(), 0.35f);
    }
}

ECesiumDISEntityViewMode CycleViewMode(APlayerController* PC, ACesiumDISEntityActor* Entity)
{
    // DirectView → LocalOrbit → WorldOrbit → DirectView (循环)
    ECesiumDISEntityViewMode NextMode;
    switch (ViewMode)
    {
    case ECesiumDISEntityViewMode::DirectView:
        NextMode = ECesiumDISEntityViewMode::LocalOrbit; break;
    case ECesiumDISEntityViewMode::LocalOrbit:
        NextMode = ECesiumDISEntityViewMode::WorldOrbit; break;
    case ECesiumDISEntityViewMode::WorldOrbit:
        NextMode = ECesiumDISEntityViewMode::DirectView; break;
    default:
        NextMode = ECesiumDISEntityViewMode::DirectView; break;
    }
    SetViewMode(PC, Entity, NextMode);
    return NextMode;
}
```

### 3.5 鼠标输入处理增强

将 `DemoManager::Tick` 中的鼠标输入处理扩展到 `LocalOrbit` 和 `WorldOrbit` 两种模式：

```cpp
void ACesiumDISDemoManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    RemoveStaleEntities();

    if (!CameraRig)
        return;

    const ECesiumDISEntityViewMode Mode = CameraRig->GetViewMode();
    if (Mode != ECesiumDISEntityViewMode::LocalOrbit &&
        Mode != ECesiumDISEntityViewMode::WorldOrbit)
        return;

    APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    ACesiumDISEntityActor* EntityActor = bHasSelectedEntity ? EntityActors.FindRef(SelectedEntityID) : nullptr;
    if (!PC || !EntityActor)
        return;

    // 右键拖拽 → 环绕旋转
    float MouseX, MouseY;
    PC->GetInputMouseDelta(MouseX, MouseY);
    if (PC->IsInputKeyDown(EKeys::RightMouseButton))
    {
        EntityActor->AddCameraOrbitInput(MouseX * 0.18f, MouseY * 0.18f);
    }

    // 滚轮 → 缩放
    const float WheelDelta = PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    if (!FMath::IsNearlyZero(WheelDelta))
    {
        EntityActor->AddCameraZoomInput(-WheelDelta * 160.0f);
    }
}
```

### 3.6 DeltaTime 修复

```cpp
// 修改 ACesiumDISEntityActor::Tick
void ACesiumDISEntityActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UpdateFollowCameraTransform(DeltaTime);  // ← 传入实际 DeltaTime
    // ...
}

void ACesiumDISEntityActor::UpdateFollowCameraTransform(float DeltaTime)
{
    if (!CameraBoom) return;

    CameraOrbitYawDegrees = FMath::FInterpTo(CameraOrbitYawDegrees, TargetOrbitYawDegrees, DeltaTime, 12.0f);
    CameraOrbitPitchDegrees = FMath::FInterpTo(CameraOrbitPitchDegrees, TargetOrbitPitchDegrees, DeltaTime, 12.0f);
    CameraOrbitDistance = FMath::FInterpTo(CameraOrbitDistance, TargetCameraDistance, DeltaTime, 12.0f);

    // LocalOrbit: 相对旋转（随实体旋转）
    // WorldOrbit: 世界旋转（不随实体旋转）
    const ECesiumDISEntityViewMode CurrentMode = /* 从 CameraRig 或成员变量获取 */;

    if (CurrentMode == ECesiumDISEntityViewMode::WorldOrbit)
    {
        CameraBoom->SetWorldRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
    }
    else
    {
        CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
    }

    CameraBoom->TargetArmLength = CameraOrbitDistance;
}
```

### 3.7 实体销毁自动回退

```cpp
// ACesiumDISDemoManager::RemoveStaleEntities 增强
void ACesiumDISDemoManager::RemoveStaleEntities()
{
    // ... 现有清理逻辑 ...

    for (const FEntityID& Key : StaleKeys)
    {
        // 如果被移除的是当前选中实体，回退到自由视角
        if (bHasSelectedEntity && Key == SelectedEntityID)
        {
            if (CameraRig)
            {
                CameraRig->RestoreFreeView(
                    GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
            }
            bHasSelectedEntity = false;
        }
        // ... 销毁逻辑 ...
    }
}

// 同样增强 HandleRemoveEntityPDU
void ACesiumDISDemoManager::HandleRemoveEntityPDU(FRemoveEntityPDU Pdu)
{
    const FEntityID Key = Pdu.ReceivingEntityID;

    if (bHasSelectedEntity && Key == SelectedEntityID)
    {
        if (CameraRig)
        {
            CameraRig->RestoreFreeView(
                GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
        }
        bHasSelectedEntity = false;
    }

    // ... 现有移除逻辑 ...
}
```

---

## 4. 实施步骤

### 阶段 1: 基础设施（GameMode + 输入映射）

#### 步骤 1.1: 新建 GameMode C++ 类

创建 `ACesiumDISGameMode`，设置 `DefaultPawnClass` 为 Cesium 的 `AGlobeAwareDefaultPawn`：

```cpp
// Source/cesium_dis/DIS/CesiumDISGameMode.h
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CesiumDISGameMode.generated.h"

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACesiumDISGameMode();
};

// Source/cesium_dis/DIS/CesiumDISGameMode.cpp
#include "CesiumDISGameMode.h"
#include "GlobeAwareDefaultPawn.h"  // Cesium 提供

ACesiumDISGameMode::ACesiumDISGameMode()
{
    DefaultPawnClass = AGlobeAwareDefaultPawn::StaticClass();
}
```

#### 步骤 1.2: 配置 DefaultEngine.ini

在 `Config/DefaultEngine.ini` 的 `[/Script/EngineSettings.GameMapsSettings]` 段添加：

```ini
GlobalDefaultGameMode=/Script/cesium_dis.CesiumDISGameMode
```

或者直接在关卡蓝图中设置 GameMode Override。

#### 步骤 1.3: 添加输入映射到 DefaultInput.ini

在 `Config/DefaultInput.ini` 的 `[/Script/Engine.InputSettings]` 段末尾添加：

```ini
; === Viewer 交互快捷键 ===
+ActionMappings=(ActionName="FreeView",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=N)
+ActionMappings=(ActionName="NextDirectView",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=M)
+ActionMappings=(ActionName="SwitchCamera",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=Tab)
+ActionMappings=(ActionName="ToggleOptions",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=O)

; === WASD 移动（供 GlobeAwareDefaultPawn） ===
+AxisMappings=(AxisName="MoveForward",Scale=1.000000,Key=W)
+AxisMappings=(AxisName="MoveForward",Scale=-1.000000,Key=S)
+AxisMappings=(AxisName="MoveRight",Scale=-1.000000,Key=A)
+AxisMappings=(AxisName="MoveRight",Scale=1.000000,Key=D)
+AxisMappings=(AxisName="MoveUp",Scale=1.000000,Key=SpaceBar)
+AxisMappings=(AxisName="MoveUp",Scale=-1.000000,Key=LeftControl)
+AxisMappings=(AxisName="TurnRate",Scale=1.000000,Key=Left)
+AxisMappings=(AxisName="TurnRate",Scale=-1.000000,Key=Right)
+AxisMappings=(AxisName="LookUpRate",Scale=1.000000,Key=Up)
+AxisMappings=(AxisName="LookUpRate",Scale=-1.000000,Key=Down)
```

> **注意**: 当前项目使用 EnhancedInput（`DefaultPlayerInputClass=/Script/EnhancedInput.EnhancedPlayerInput`）。传统 Action/Axis Mapping 仍然兼容，但更现代的做法是创建 Input Action + Input Mapping Context 资产。考虑到当前项目不使用 EnhancedInput 的 IMC 资产，直接用传统映射更简单且完全兼容。

### 阶段 2: 相机系统增强

#### 步骤 2.1: 增强 UCesiumDISCameraRigComponent

- 新增 `CycleViewMode` 方法
- 修正 `RestoreFreeView` 优先恢复 PlayerController->GetPawn()
- 新增 `GetTrackedEntity` 公开方法

#### 步骤 2.2: 增强 ACesiumDISEntityActor

- `UpdateFollowCameraTransform` 接收 `float DeltaTime` 参数
- `Tick` 传入实际 `DeltaTime`
- `ApplyCameraViewMode` 根据 `WorldOrbit` 使用 `SetWorldRotation`
- 新增成员变量 `ECesiumDISEntityViewMode CurrentCameraViewMode` 记录当前模式

#### 步骤 2.3: 增强 DemoManager::Tick

- 鼠标输入处理扩展到 `LocalOrbit` 和 `WorldOrbit`
- FreeFlying 模式下不拦截鼠标输入（交给 GlobeAwareDefaultPawn 处理）

### 阶段 3: 快捷键绑定

#### 步骤 3.1: 在 DemoManager::BeginPlay 中绑定输入

```cpp
void ACesiumDISDemoManager::BeginPlay()
{
    // ... 现有逻辑 ...

    // 绑定快捷键
    if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
    {
        if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PC->InputComponent))
        {
            // EnhancedInput 方式（如果项目使用 EnhancedInput）
        }
        else if (PC->InputComponent)
        {
            // 传统输入方式
            PC->InputComponent->BindAction("FreeView", IE_Pressed, this, &ACesiumDISDemoManager::HandleFreeViewShortcut);
            PC->InputComponent->BindAction("NextDirectView", IE_Pressed, this, &ACesiumDISDemoManager::HandleNextDirectViewShortcut);
            PC->InputComponent->BindAction("SwitchCamera", IE_Pressed, this, &ACesiumDISDemoManager::HandleSwitchCameraShortcut);
            PC->InputComponent->BindAction("ToggleOptions", IE_Pressed, this, &ACesiumDISDemoManager::HandleToggleOptionsShortcut);
        }
    }
}
```

#### 步骤 3.2: 实现快捷键回调

```cpp
void ACesiumDISDemoManager::HandleFreeViewShortcut()
{
    if (CameraRig)
    {
        CameraRig->RestoreFreeView(
            GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
    }
}

void ACesiumDISDemoManager::HandleNextDirectViewShortcut()
{
    // 先选择下一个实体
    HandleSelectNextEntityClicked();
    // 然后进入 Direct View
    if (ACesiumDISEntityActor* EntityActor = bHasSelectedEntity ? EntityActors.FindRef(SelectedEntityID) : nullptr)
    {
        if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
        {
            if (CameraRig)
            {
                CameraRig->SetViewMode(PC, EntityActor, ECesiumDISEntityViewMode::DirectView);
            }
        }
    }
}

void ACesiumDISDemoManager::HandleSwitchCameraShortcut()
{
    if (ACesiumDISEntityActor* EntityActor = bHasSelectedEntity ? EntityActors.FindRef(SelectedEntityID) : nullptr)
    {
        if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
        {
            if (CameraRig)
            {
                CameraRig->CycleViewMode(PC, EntityActor);
            }
        }
    }
}
```

### 阶段 4: 实体销毁自动回退

- 增强 `RemoveStaleEntities`：当被移除实体是当前选中实体时自动回退 FreeView
- 增强 `HandleRemoveEntityPDU`：同上

### 阶段 5: UI 增强

#### 步骤 5.1: 实体列表增加相机模式按钮

在现有实体面板中新增按钮：
- **世界环绕** — `SetViewMode(WorldOrbit)`
- 快捷键提示文本（N/M/Tab/O）

#### 步骤 5.2: 状态面板显示快捷键提示

在状态面板底部添加快捷键说明：
```
快捷键: N=自由视角 M=下个单位 Tab=切换相机 O=选项
```

---

## 5. 代码变更清单

### 5.1 新建文件

| 文件 | 用途 |
|------|------|
| `Source/cesium_dis/DIS/CesiumDISGameMode.h` | GameMode 类定义 |
| `Source/cesium_dis/DIS/CesiumDISGameMode.cpp` | GameMode 实现，设置 DefaultPawnClass |

### 5.2 修改文件

| 文件 | 变更内容 |
|------|----------|
| `Config/DefaultInput.ini` | 新增 Action/Axis 映射 |
| `Config/DefaultEngine.ini` | 添加 GlobalDefaultGameMode |
| `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h` | 新增 `CycleViewMode`、`GetTrackedEntity` 公开方法 |
| `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.cpp` | 增强 `SetViewMode`/`RestoreFreeView`，实现 `CycleViewMode` |
| `Source/cesium_dis/DIS/CesiumDISEntityActor.h` | `UpdateFollowCameraTransform` 增加 `float DeltaTime` 参数；新增 `CurrentCameraViewMode` 成员 |
| `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp` | 修复 DeltaTime 硬编码；增强 `ApplyCameraViewMode` 支持 WorldOrbit 的 `SetWorldRotation` |
| `Source/cesium_dis/DIS/CesiumDISDemoManager.h` | 新增快捷键回调方法声明 |
| `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp` | BeginPlay 绑定输入；Tick 扩展 WorldOrbit 鼠标处理；增强实体销毁回退；新增快捷键回调 |
| `Source/cesium_dis/cesium_dis.Build.cs | 确认 `CesiumRuntime` 已在依赖列表中（已有） |

### 5.3 不需要变更的文件

| 文件 | 原因 |
|------|------|
| `CesiumDISCameraTypes.h` | 枚举已定义完整（FreeFlying/DirectView/LocalOrbit/WorldOrbit） |
| `CesiumDISNetworkSubsystem.*` | 网络层不受影响 |
| `CesiumDISPduRouter.*` | PDU 路由不受影响 |
| `CesiumDISEntityVisualSettings.*` | 视觉映射不受影响 |

---

## 6. 验收标准

### 6.1 功能验收

| 测试项 | 预期行为 | 通过条件 |
|--------|----------|----------|
| 启动 PIE | 玩家自动 Possess `AGlobeAwareDefaultPawn` | WASD 可移动，鼠标右键可环视 |
| 按 N | 从任意视角切换到 Free Flying | 视角平滑过渡到 Pawn |
| 按 M | 选中下一个实体并进入 Direct View | 视角切换到实体前方 |
| 按 Tab | 循环切换 DirectView→LocalOrbit→WorldOrbit→DirectView | 每按一次切换一次模式 |
| LocalOrbit 右键拖拽 | 相机围绕实体旋转 | Pitch/Yaw 平滑跟随鼠标 |
| WorldOrbit 右键拖拽 | 相机围绕实体旋转（不随实体旋转） | 实体旋转时相机角度保持世界固定 |
| 滚轮（Orbit 模式） | 缩放环绕距离 | 距离在 250~12000 之间平滑变化 |
| 滚轮（FreeFlying 模式） | 调整移动速度 | 速度倍率可增减 |
| 选中实体被移除 | 自动回退到 Free Flying | 视角平滑过渡，不卡死 |
| 实体列表"选择下一个"按钮 | 循环选中实体 | 选中实体标记 `>` 变化 |
| 实体列表"锁定单位"按钮 | 进入 LocalOrbit | 视角切换到实体环绕 |
| 实体列表"自由视角"按钮 | 回到 Free Flying | 视角平滑过渡到 Pawn |
| 实体列表"聚焦单位"按钮 | 进入 DirectView | 视角切换到实体前方 |

### 6.2 编译验收

- 项目可成功编译（Development Editor | Win64）
- 无新增编译警告
- 现有自动化测试全部通过

### 6.3 性能验收

- 60 FPS 下相机平滑无抖动
- 120 FPS 下相机平滑无过冲
- 30 FPS 下相机平滑无跳变

---

## 7. 风险与注意事项

### 7.1 GlobeAwareDefaultPawn 兼容性

**风险**: Cesium Marketplace 版本的 `AGlobeAwareDefaultPawn` 可能与 UE 5.7 存在兼容性问题。

**缓解**: 如果 `#include "GlobeAwareDefaultPawn.h"` 找不到头文件，可以：
1. 在 Build.cs 中确认 `CesiumRuntime` 模块依赖已正确添加（当前已有）
2. 使用 `ConstructorHelpers::FClassFinder<APawn>` 在蓝图层面设置 DefaultPawnClass
3. 或在关卡蓝图中手动添加 `GlobeAwareDefaultPawn` 并设置 PlayerStart

### 7.2 输入冲突

**风险**: `AGlobeAwareDefaultPawn` 自带鼠标右键拖拽环视功能，与 Orbit 模式的右键拖拽可能冲突。

**缓解**: 
- FreeFlying 模式下，DemoManager::Tick 不处理鼠标输入（已设计为仅 LocalOrbit/WorldOrbit 处理）
- 切换到 Orbit 模式时，`SetViewTargetWithBlend` 将视角切到实体 Actor，Pawn 的输入不再影响画面
- 切回 FreeFlying 时，`SetViewTargetWithBlend` 回到 Pawn，Pawn 的鼠标输入恢复

### 7.3 EnhancedInput 兼容性

**风险**: 当前项目配置了 `DefaultPlayerInputClass=/Script/EnhancedInput.EnhancedPlayerInput`，传统 Action/Axis Mapping 是否兼容？

**缓解**: EnhancedInput 的 `UEnhancedInputComponent` 继承自 `UInputComponent`，兼容传统的 `BindAction`/`BindAxis`。传统映射在 `DefaultInput.ini` 中定义后，EnhancedInput 会自动加载并兼容。因此可以直接使用传统方式。

### 7.4 Cesium 原点重定位

**风险**: Cesium 运行时会在相机远离原点时进行 Origin Rebasing，可能影响 SpringArm 的相对旋转计算。

**缓解**: 
- `LocalOrbit` 使用 `SetRelativeRotation`，不受 Origin Rebasing 影响
- `WorldOrbit` 使用 `SetWorldRotation`，需要验证在 Rebasing 后是否仍然正确
- 如果 WorldOrbit 在 Rebasing 后出现问题，可改为在 Tick 中每帧重新计算世界旋转

### 7.5 实体 Actor 的 Camera 被其他实体遮挡

**风险**: 切换到实体视角时，如果有其他实体在相机和目标实体之间，会遮挡画面。

**缓解**: 当前不处理此问题。后续可考虑：
- 在 CameraBoom 上启用碰撞检测（`bDoCollisionTest = true`）
- 或在 Camera Component 上设置 `bLockToHmd = false` 和适当的碰撞通道

---

## 附录: 示例项目参考资料

### DISForUnrealExample-ue5 的输入映射

| 映射名 | 类型 | 按键 | 用途 |
|--------|------|------|------|
| `FreeView` | Action | N | 切换自由飞行 |
| `NextDirectView` | Action | M | 下一个实体直接视角 |
| `SwitchCamera` | Action | Tab | 切换相机模式 |
| `ChangeVisuals` | Action | 0/NumPadZero | 切换可视化面板 |
| `ZoomIn` | Action | MouseScrollUp | 放大 |
| `ZoomOut` | Action | MouseScrollDown | 缩小 |
| `MoveForward` | Axis | W/S/Up/Down | 前后移动 |
| `MoveRight` | Axis | D/A/Right/Left | 左右移动 |
| `LookRight` | Axis | MouseX | 水平视角 |
| `LookUp` | Axis | MouseY | 垂直视角 |
| `Turn` | Axis | MouseX | 转向 |

### cesium2 的 OrbitCameraPawn 参数参考

| 参数 | 默认值 | 可参考设置 |
|------|--------|------------|
| MinOrbitDistance | 500 cm | 250 cm（当前已设） |
| MaxOrbitDistance | 50000 cm | 12000 cm（当前已设） |
| RotationSensitivity | 0.5 | 0.18（当前已设） |
| ZoomSensitivity | 1000 | 160.0（当前已设） |
| FollowLerpSpeed | 5.0 | 12.0（当前已设） |
| MaxPitchAngle | 85° | 85°（当前已设，-85°~10°） |
| FreeMoveSpeed | 250000 cm/s | 由 GlobeAwareDefaultPawn 管理 |
