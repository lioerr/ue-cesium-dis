# 示例项目交互逻辑总结文档

> **日期**: 2026-07-08
> **参考项目**: `DISForUnrealExample-ue5` (GRILL DIS 示例项目) + `cesium2` (Cesium 参考项目)
> **当前项目**: `cesium_dis_open`

---

## 目录

1. [DISForUnrealExample-ue5 交互逻辑](#1-disforunrexample-ue5-交互逻辑)
2. [cesium2 交互逻辑](#2-cesium2-交互逻辑)
3. [当前项目 cesium_dis_open 交互逻辑](#3-当前项目-cesium_dis_open-交互逻辑)
4. [三者对比分析](#4-三者对比分析)
5. [改进建议](#5-改进建议)

---

## 1. DISForUnrealExample-ue5 交互逻辑

### 1.1 项目概述

GRILL DIS 示例项目是一个以 **Blueprint 为主** 的演示工程，展示如何使用 GRILL DIS for Unreal 插件。核心交互逻辑分布在 UMG Widget 蓝图、GameMode/GameState/PlayerController 蓝图和 `DefaultInput.ini` 中。

### 1.2 用户角色系统

示例项目定义了三种用户角色（枚举 `UserRole`）：

| 角色 | 描述 | DIS 行为 | 控制方式 |
|------|------|----------|----------|
| **Viewer** | 自由观察者 | 不发送 DIS PDU | 自由飞行相机 |
| **Tank** | 地面载具驾驶员 | 发送 DIS PDU | APC Stryker 载具控制 |
| **Aircraft** | 飞行器驾驶员 | 发送 DIS PDU | F-16 + JSBSim 飞行模型 |

角色选择在主菜单 `MainMenuSubWidgets/RoleSelectionButtons` 中完成，选择后由 `DISPlayerController` 蓝图执行 Possess 和输入绑定。

### 1.3 输入映射

`Config/DefaultInput.ini` 定义了完整的 Action 和 Axis 映射：

#### Action Mappings（按键动作）

| Action 名称 | 按键 | 用途 |
|-------------|------|------|
| `ChangeVisuals` | `0` / `NumPadZero` / `OculusTouch_Left_Y_Click` | 切换可视化选项面板 |
| `FreeView` | `N` | 切换到自由飞行视角 |
| `NextDirectView` | `M` | 切换到下一个实体的直接视角 |
| `SwitchCamera` | `Tab` / `Gamepad_Special_Left` | 切换相机模式 |
| `ZoomIn` | `MouseScrollUp` | 放大视角 |
| `ZoomOut` | `MouseScrollDown` | 缩小视角 |
| `OpenReturnToMenu` | `BackSpace` | 返回主菜单 |
| `Fire` | `LeftMouseButton` / `Gamepad_RightTrigger` | 发射武器 |
| `Handbrake` | `SpaceBar` / `Gamepad_LeftShoulder` | 手刹 |
| `Jump` | `SpaceBar` / `Gamepad_FaceButton_Bottom` | 跳跃 |

#### Axis Mappings（轴向输入）

| Axis 名称 | 按键 | 缩放 | 用途 |
|-----------|------|------|------|
| `MoveForward` | `W`/`Up` (+1), `S`/`Down` (-1), `Gamepad_LeftY` (+1) | 1.0 | 前后移动 |
| `MoveRight` | `D`/`Right` (+1), `A`/`Left` (-1), `Gamepad_LeftX` (+1) | 1.0 | 左右移动 |
| `LookRight` | `MouseX` (+1), `Gamepad_RightX` (+1) | 1.0 | 水平视角 |
| `LookUp` | `MouseY` (+1) | 1.0 | 垂直视角 |
| `Turn` / `TurnRate` | `MouseX`, `Left`/`Right` | 1.0 | 转向 |
| `ThrottleIncrease` | `I` (+1), `K` (-1) | 1.0 | 油门增减 |
| `PitchIncrease` | `W` (+1), `S` (-1) | 1.0 | 俯仰增减 |
| `RollIncrease` | `D` (+1), `A` (-1) | 1.0 | 横滚增减 |
| `YawIncrease` | `L` (+1), `J` (-1) | 1.0 | 偏航增减 |

### 1.4 相机视角模式

示例项目通过 `CameraTypes` 枚举定义四种相机模式：

| 视角模式 | 描述 | 相机行为 |
|----------|------|----------|
| **Free Flying** | 自由飞行 | 不附着实体，用户控制 WASD 移动 + 鼠标拖拽观察 |
| **Direct View** | 直接视角 | 固定在实体前方，随实体移动和旋转 |
| **Orbital View - Local** | 本地环绕 | 围绕实体旋转，**随实体旋转**，可额外手动环绕 |
| **Orbital View - World** | 世界环绕 | 围绕实体旋转，**不随实体旋转**，可手动环绕 |

#### 相机切换逻辑

1. **实体列表双击** → 直接进入 Direct View
2. **选中实体 + 相机下拉菜单切换** → 进入选定视角
3. **快捷键** `N` → FreeView，`M` → NextDirectView，`Tab` → SwitchCamera
4. **一旦相机下拉菜单离开 Free Flying**，后续点击实体自动切换到该实体的当前相机视角

#### 相机移动控制

| 模式 | 鼠标 | 键盘 | 滚轮 |
|------|------|------|------|
| Free Flying | 按住拖拽 → 环视 | WASD → 移动 | 增减速 |
| Orbital (Local/World) | 按住拖拽 → 环绕 | — | 缩放 |
| Tank | 按住拖拽 → 环视 | WASD → 驾驶 | — |
| Aircraft | 按住拖拽 → 环视 | WS→俯仰, AD→横滚, JL→偏航, IK→油门 | — |

### 1.5 UI 面板结构

```
DesktopHUD
├── MainMenu
│   ├── MainMenuButtons
│   ├── RoleSelectionButtons (Viewer/Tank/Aircraft)
│   └── QuitMenu
├── DISOptionsWidgets
│   ├── AllDISOptions
│   ├── DISOptions_Networking (Exercise/Site/App ID, Recv/Send Socket, IP/Port, Multicast, Loopback)
│   ├── DISOptions_Visuals (Labels, Icons, RibbonTrails)
│   ├── IPV4Address / IPAddressOctetEntry
│   └── SixteenBitTextEntry
├── DISInfoWidgets
│   ├── DISEntityLabel (标记、距离、高度)
│   └── AdditionalDISInfo (实体详情)
├── CameraWidgets
│   ├── SingleCameraView
│   ├── CameraAttachOptionsList
│   └── CameraAttachOptionEntry
├── ReturnToMainMenu
└── WidgetButton
```

### 1.6 网络配置

`DISGameState` 蓝图负责 UDP Socket 生命周期管理。网络配置选项包括：

- **Exercise ID / Site ID / Application ID**：DIS 过滤参数
- **Connect Recv Socket**：是否连接接收 socket
- **Receive Use Multicast**：是否使用组播
- **Receive Loopback**：是否监听本地回环
- **Receive IP Address / Port**：接收地址和端口
- **Connect Send Socket**：是否连接发送 socket
- **Send Connection Type**：Multicast / Broadcast / Unicast
- **Send IP Address / Port**：发送地址和端口

### 1.7 可视化开关

通过 `DISOptions_Visuals` 面板控制：

| 开关 | 枚举 | 描述 |
|------|------|------|
| Entity Labels | `DISEntityLabelMode` | 头顶图标显示标记、距离、高度，可点击查看详情 |
| Entity Icons | — | 远距离时用图标替代模型 |
| Entity Ribbon Trails | `DISEntityRibbonTrailMode` | 尾迹轨迹（Cesium 原点重定位时有 bug） |

### 1.8 碰撞通道

`DefaultEngine.ini` 定义了两个自定义碰撞通道：

- `DISEntity` (ECC_GameTraceChannel1)：DIS 实体碰撞
- `CesiumTerrain` (ECC_GameTraceChannel2)：Cesium 地形追踪

### 1.9 关键设计特点

1. **蓝图驱动**：核心逻辑在 `.uasset` 蓝图中，C++ 仅有 `UCustom_BPFL`（读取 Game.ini 和设置 Cesium Overlay）
2. **角色与输入绑定**：不同角色拥有完全不同的输入映射和 Pawn 行为
3. **UMG + 鼠标交互**：UI 区域是交互边界，不会穿透到视口
4. **实体映射通过 DISClassMappings**：`EntityType` → 蓝图实体类
5. **固定帧率 120 FPS**：为 JSBSim 飞行模型设置

---

## 2. cesium2 交互逻辑

### 2.1 项目概述

`cesium2` 是一个 **C++ 驱动** 的 Cesium + DIS 可视化项目。交互逻辑集中在 `AOrbitCameraPawn` 和 `AFlightDemoPlayerController` 两个 C++ 类中。

### 2.2 架构设计

```
AFlightDemoPlayerController (PlayerController)
  ├── 输入处理：左键拖拽、滚轮、WASD
  ├── 模式管理：bOrbitMode (环绕/自由)
  ├── 实体聚焦：FocusOnEntity / ClearFocus
  └── Possess: AOrbitCameraPawn

AOrbitCameraPawn (Pawn)
  ├── OrbitRoot (USceneComponent) → 跟随目标位置
  ├── SpringArm (USpringArmComponent) → 控制距离和旋转
  ├── Camera (UCameraComponent) → 最终画面
  ├── FocusTarget (TWeakObjectPtr<AActor>) → 聚焦目标
  └── 平滑过渡：VInterpTo / InterpEaseInOut
``### 2.3 输入处理

#### PlayerController 输入绑定

```cpp
// SetupInputComponent 中绑定
InputComponent->BindAxis("MouseWheelAxis", this, &OnMouseWheel);
InputComponent->BindAction("OrbitDrag", IE_Pressed, this, &OnMouseButtonDown);
InputComponent->BindAction("OrbitDrag", IE_Released, this, &OnMouseButtonUp);
InputComponent->BindAxis("MoveForward", this, &OnMoveForward);
InputComponent->BindAxis("MoveRight", this, &OnMoveRight);
InputComponent->BindAxis("MoveUp", this, &OnMoveUp);
```

#### 鼠标拖拽逻辑

```cpp
// Tick 中处理拖拽
if (bIsDragging)
{
    FVector2D CurrentMousePos;
    GetMousePosition(CurrentMousePos.X, CurrentMousePos.Y);
    FVector2D Delta = CurrentMousePos - LastMousePos;
    LastMousePos = CurrentMousePos;
    OrbitPawn->OrbitRotate(Delta.X, Delta.Y);  // X→Yaw, Y→Pitch
}
```

**关键设计**：使用 `GetMousePosition` 而非 `GetInputMouseDelta`，自行计算位移量。

#### 滚轮逻辑

```cpp
void OnMouseWheel(float Value)
{
    if (bOrbitMode || OrbitPawn->IsFocusingTarget())
        OrbitPawn->OrbitZoom(Value);      // 环绕模式：缩放距离
    else
        OrbitPawn->AdjustFreeMoveSpeed(Value);  // 自由模式：调整移动速度
}
```

#### WASD 自由移动

```cpp
void OnMoveForward(float Value)
{
    if (bOrbitMode || |Value| < 0.01f) return;  // 环绕模式下禁用
    FVector Forward = OrbitPawn->GetCameraForwardVector();  // Z归零
    OrbitPawn->AddActorWorldOffset(Forward * Value * FreeMoveSpeed * DeltaSeconds);
}
```

### 2.4 相机控制

#### OrbitCameraPawn 参数

| 参数 | 默认值 | 说明 |
|------|--------|------|
| `MinOrbitDistance` | 500 cm | 最小环绕距离 |
| `MaxOrbitDistance` | 50000 cm | 最大环绕距离 |
| `DefaultOrbitDistance` | 10000 cm | 默认环绕距离 |
| `FocusedOrbitDistance` | 5000 cm | 聚焦时距离 |
| `RotationSensitivity` | 0.5 | 旋转灵敏度 |
| `ZoomSensitivity` | 1000 | 缩放灵敏度 |
| `FollowLerpSpeed` | 5.0 | 跟随插值速度 |
| `MaxPitchAngle` | 85° | Pitch 限制 |
| `FreeMoveSpeed` | 250000 cm/s | 自由模式速度 |
| `FreeMoveSpeedWheelScale` | 1.25 | 滚轮调速倍率 |

#### 环绕旋转

```cpp
void OrbitRotate(float YawDelta, float PitchDelta)
{
    CurrentYaw += YawDelta * RotationSensitivity;
    CurrentPitch -= PitchDelta * RotationSensitivity;  // 注意取反
    CurrentPitch = FMath::Clamp(CurrentPitch, -MaxPitchAngle, MaxPitchAngle);
    // Yaw 归一化到 [-180, 180]
}
```

#### 平滑跟随目标

```cpp
void UpdateCameraTransform(float DeltaTime)
{
    if (FocusTarget.IsValid())
    {
        if (bIsTransitioning)
        {
            // ease-in-out 曲线平滑过渡
            TransitionAlpha += DeltaTime / TransitionDuration;
            float Alpha = FMath::InterpEaseInOut(0.0f, 1.0f, TransitionAlpha, 2.0f);
            FVector NewPos = FMath::Lerp(TransitionStartPos, TransitionTargetPos, Alpha);
            SetActorLocation(NewPos);
        }
        else
        {
            // 持续平滑跟随
            FVector NewPos = FMath::VInterpTo(CurrentPos, TargetPos, DeltaTime, FollowLerpSpeed);
            SetActorLocation(NewPos);
        }
    }
    SpringArm->SetRelativeRotation(FRotator(CurrentPitch, CurrentYaw, 0.0f));
    SpringArm->TargetArmLength = CurrentDistance;
}
```

### 2.5 模式切换

```cpp
bool ToggleOrbitMode()
{
    if (bOrbitMode)
        ClearFocus();           // → 自由模式
    else
        FocusOnFirstEntity();   // → 环绕模式
    return bOrbitMode;
}
```

### 2.6 输入模式

```cpp
// BeginPlay 中设置
FInputModeGameAndUI InputMode;
InputMode.SetHideCursorDuringCapture(false);
InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
SetInputMode(InputMode);
bShowMouseCursor = true;
bEnableClickEvents = true;
bEnableMouseOverEvents = true;
DefaultMouseCursor = EMouseCursor::Crosshairs;
```

### 2.7 关键设计特点

1. **左键拖拽环绕**：使用 `OrbitDrag` Action 映射，而非右键
2. **双模式智能滚轮**：环绕模式缩放距离，自由模式调整速度
3. **平滑过渡**：聚焦目标时使用 `InterpEaseInOut` 曲线过渡
4. **持续跟随**：`VInterpTo` 每帧平滑跟随目标位置
5. **独立 Pawn 架构**：相机逻辑完全在 Pawn 中，Controller 只管输入和模式切换
6. **鼠标光标始终可见**：GameAndUI 模式，Crosshairs 光标，拖拽时变 GrabHandClosed

---

## 3. 当前项目 cesium_dis_open 交互逻辑

### 3.1 架构设计

```
ACesiumDISDemoManager (Actor)
  ├── 网络管理：StartListening / StopListening
  ├── PDU 路由：UCesiumDISPduRouter → UPDUProcessor
  ├── 实体注册表：TMap<FEntityID, ACesiumDISEntityActor*>
  ├── Slate UI：Options / Status / Entities / SelectedEntity 面板
  ├── 相机管理：UCesiumDISCameraRigComponent
  └── Tick：处理 LocalOrbit 模式下的鼠标输入

ACesiumDISEntityActor (Actor)
  ├── UCesiumGlobeAnchorComponent → ECEF 定位
  ├── UCesiumDISReceiveComponent → 航位推算
  ├── UStaticMeshComponent / USkeletalMeshComponent → 模型
  ├── UTextRenderComponent → 标签
  ├── USpringArmComponent + UCameraComponent → 跟随相机
  ├── UCesiumDISTrailComponent → 轨迹
  └── 相机控制：AddCameraOrbitInput / AddCameraZoomInput / FInterpTo

UCesiumDISCameraRigComponent (ActorComponent)
  ├── SetViewMode → SetViewTargetWithBlend
  ├── RestoreFreeView → 恢复之前视角
  └── 状态：ViewMode + TrackedEntity + PreviousViewTarget
```

### 3.2 视角模式

```cpp
enum class ECesiumDISEntityViewMode : uint8
{
    FreeFlying,    // 自由飞行
    DirectView,    // 直接视角 (CameraBoom: 850cm, -8° pitch)
    LocalOrbit,    // 本地环绕 (随实体旋转)
    WorldOrbit     // 世界环绕 (不随实体旋转)
};
```

### 3.3 相机切换

| UI 按钮 | 调用 | 结果 |
|---------|------|------|
| 选择下一个 | `HandleSelectNextEntityClicked` | 循环选中实体 |
| 锁定单位 | `HandleLockSelectedEntityClicked` → `CameraRig->SetViewMode(LocalOrbit)` | `SetViewTargetWithBlend(EntityActor, 0.35s)` |
| 自由视角 | `HandleFreeViewClicked` → `CameraRig->RestoreFreeView` | `SetViewTargetWithBlend(PreviousViewTarget, 0.35s)` |
| 聚焦单位 | `HandleFocusSelectedEntityClicked` → `CameraRig->SetViewMode(DirectView)` | 直接视角 |

### 3.4 鼠标输入处理（Tick 中）

```cpp
// ACesiumDISDemoManager::Tick
if (CameraRig->GetViewMode() == ECesiumDISEntityViewMode::LocalOrbit)
{
    PlayerController->GetInputMouseDelta(MouseX, MouseY);
    if (PlayerController->IsInputKeyDown(EKeys::RightMouseButton))
    {
        EntityActor->AddCameraOrbitInput(MouseX * 0.18f, MouseY * 0.18f);
    }
    const float WheelDelta = PlayerController->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    if (!FMath::IsNearlyZero(WheelDelta))
    {
        EntityActor->AddCameraZoomInput(-WheelDelta * 160.0f);
    }
}
```

### 3.5 平滑插值

```cpp
// ACesiumDISEntityActor::UpdateFollowCameraTransform
CameraOrbitYawDegrees = FMath::FInterpTo(CameraOrbitYawDegrees, TargetOrbitYawDegrees, 0.016f, 12.0f);
CameraOrbitPitchDegrees = FMath::FInterpTo(CameraOrbitPitchDegrees, TargetOrbitPitchDegrees, 0.016f, 12.0f);
CameraOrbitDistance = FMath::FInterpTo(CameraOrbitDistance, TargetCameraDistance, 0.016f, 12.0f);
```

**问题**：使用硬编码 `0.016f` 作为 DeltaTime，未使用实际帧时间。

### 3.6 输入模式管理

```cpp
void EnableUiInputMode()
{
    FInputModeGameAndUI InputMode;
    InputMode.SetHideCursorDuringCapture(false);
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PlayerController->SetInputMode(InputMode);
    PlayerController->bShowMouseCursor = true;
}
```

### 3.7 DefaultInput.ini 现状

当前项目的 `Config/DefaultInput.ini` **没有任何 Action/Axis 映射**，只有基础的轴配置和 EnhancedInput 设置。所有交互都通过 Slate 按钮和 Tick 中直接读取鼠标状态实现。

---

## 4. 三者对比分析

### 4.1 相机模式对比

| 特性 | DISForUnrealExample | cesium2 | cesium_dis_open |
|------|---------------------|---------|-----------------|
| Free Flying | ✅ WASD + 鼠标拖拽 | ✅ WASD + 左键拖拽 | ❌ 无 WASD 移动 |
| Direct View | ✅ 随实体前向 | ❌ 无 | ✅ 固定 850cm, -8° |
| Local Orbit | ✅ 随实体旋转 | ✅ 随目标位置 | ✅ SpringArm 相对旋转 |
| World Orbit | ✅ 不随实体旋转 | ❌ 无 | ✅ SetWorldRotation |
| 平滑过渡 | 蓝图实现 | ✅ InterpEaseInOut | ✅ FInterpTo |
| 持续跟随 | 蓝图实现 | ✅ VInterpTo | ❌ 依赖 SetViewTargetWithBlend |

### 4.2 鼠标操作对比

| 操作 | DISForUnrealExample | cesium2 | cesium_dis_open |
|------|---------------------|---------|-----------------|
| 环绕旋转 | 按住拖拽 (任意键) | **左键** 拖拽 | **右键** 拖拽 |
| 缩放 | MouseScrollUp/Down | 滚轮 | 滚轮 |
| 自由模式调速 | 滚轮 | 滚轮 | ❌ 无 |
| 光标显示 | 取决于 UMG | ✅ Crosshairs → GrabHand | ✅ 始终可见 |
| 拖拽检测方式 | 蓝图节点 | GetMousePosition 差值 | GetInputMouseDelta |

### 4.3 键盘快捷键对比

| 功能 | DISForUnrealExample | cesium2 | cesium_dis_open |
|------|---------------------|---------|-----------------|
| 自由视角 | `N` | ToggleOrbitMode | ❌ 仅 UI 按钮 |
| 下一个实体 | `M` | — | ❌ 仅 UI 按钮 |
| 切换相机 | `Tab` | — | ❌ 仅 UI 按钮 |
| 可视化选项 | `0` / `NumPadZero` | — | ❌ 仅 UI 按钮 |
| 返回菜单 | `BackSpace` | — | ❌ |
| WASD 移动 | ✅ | ✅ | ❌ |
| 空格/Ctrl 上下 | — | ✅ | ❌ |

### 4.4 UI 交互对比

| 特性 | DISForUnrealExample | cesium2 | cesium_dis_open |
|------|---------------------|---------|-----------------|
| UI 技术 | UMG Widget | Slate | Slate |
| 实体列表点击 | ✅ 可点击选择 | ❌ 无列表 | ❌ 纯文本显示 |
| 实体列表双击 | ✅ 进入 Direct View | — | ❌ |
| 相机模式下拉 | ✅ Dropdown 切换 | — | ❌ 仅按钮 |
| 可视化开关面板 | ✅ Labels/Icons/Trails | — | ❌ 配置文件控制 |
| 网络配置面板 | ✅ 完整 (Recv+Send) | — | ✅ 仅 Recv |
| 角色选择 | ✅ Viewer/Tank/Aircraft | — | ❌ |
| 输入穿透阻止 | ✅ UMG 自动处理 | ✅ Slate | ✅ SCesiumDISInputBlocker |

### 4.5 架构对比

| 特性 | DISForUnrealExample | cesium2 | cesium_dis_open |
|------|---------------------|---------|-----------------|
| 实现方式 | Blueprint 为主 | C++ 为主 | C++ 为主 |
| 相机宿主 | 实体蓝图自带相机 | 独立 OrbitCameraPawn | 实体 Actor 自带相机 |
| 相机管理器 | PlayerController 蓝图 | FlightDemoPlayerController | UCesiumDISCameraRigComponent |
| 输入处理 | PlayerController + Input.ini | PlayerController + Input.ini | DemoManager::Tick 直接读取 |
| 实体选择 | UMG 列表点击 | EquipmentManager | DemoManager 按钮循环 |
| 状态管理 | 蓝图变量 | bOrbitMode + FocusTarget | ViewMode + TrackedEntity |

---

## 5. 改进建议

### 5.1 高优先级（交互体验直接提升）

#### 5.1.1 将环绕操作从右键改为左键拖拽

**现状**：当前项目使用右键拖拽环绕，与 cesium2 的左键拖拽方案不一致，用户体验不直观。

**参考 cesium2 方案**：
- 使用 `OrbitDrag` Action（左键 Pressed/Released）控制拖拽状态
- 在 Tick 中通过 `GetMousePosition` 差值计算旋转量
- 拖拽时切换光标为 `GrabHandClosed`

#### 5.1.2 添加键盘快捷键

**参考 DISForUnrealExample 的 `DefaultInput.ini`**，建议添加：

```ini
+ActionMappings=(ActionName="FreeView",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=N)
+ActionMappings=(ActionName="NextEntity",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=M)
+ActionMappings=(ActionName="SwitchCamera",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=Tab)
+ActionMappings=(ActionName="ToggleVisuals",bShift=False,bCtrl=False,bAlt=False,bCmd=False,Key=V)
+AxisMappings=(AxisName="MoveForward",Scale=1.000000,Key=W)
+AxisMappings=(AxisName="MoveForward",Scale=-1.000000,Key=S)
+AxisMappings=(AxisName="MoveRight",Scale=-1.000000,Key=A)
+AxisMappings=(AxisName="MoveRight",Scale=1.000000,Key=D)
```

#### 5.1.3 添加 Free Flying 模式的 WASD 移动

**参考 cesium2 的 `FlightDemoPlayerController`**：
- 在 FreeFlying 模式下启用 WASD 移动
- 使用相机的水平前向/右向向量（Z 归零）
- 滚轮在自由模式下调整移动速度，在环绕模式下缩放距离
- Space/Ctrl 控制上下移动

#### 5.1.4 修复 FInterpTo 的 DeltaTime 硬编码

**现状**：
```cpp
CameraOrbitYawDegrees = FMath::FInterpTo(..., 0.016f, 12.0f);
```

**应改为**：
```cpp
CameraOrbitYawDegrees = FMath::FInterpTo(..., DeltaTime, 12.0f);
```

将 `DeltaTime` 从 `Tick` 传入 `UpdateFollowCameraTransform`。

### 5.2 中优先级（功能完善）

#### 5.2.1 实体列表可点击选择

**参考 DISForUnrealExample**：实体列表中每行可点击选择，双击进入 Direct View。

当前项目实体列表是纯 `STextBlock`，应改为可点击的 `SButton` 或自定义 `SListView`。

#### 5.2.2 添加相机模式下拉菜单

**参考 DISForUnrealExample 的 `CameraAttachOptionsList`**：
- 在实体面板中添加相机模式下拉菜单
- 支持 Free Flying / Direct View / Local Orbit / World Orbit 切换
- 一旦离开 Free Flying，点击实体自动切换视角

#### 5.2.3 添加可视化开关 UI

**参考 DISForUnrealExample 的 `DISOptions_Visuals`**：
- Entity Labels 开关
- Entity Icons 开关
- Ribbon Trails 开关
- 当前项目已有配置文件控制，但缺少运行时 UI

#### 5.2.4 添加实体销毁时自动回退自由视角

**参考 DISForUnrealExample 和设计文档**：
- 选中实体超时或被 Remove Entity PDU 移除时
- 自动调用 `CameraRig->RestoreFreeView`
- 避免视角停留在已销毁的 Actor 上

### 5.3 低优先级（架构优化）

#### 5.3.1 输入处理从 DemoManager::Tick 中分离

**现状**：鼠标输入直接在 `ACesiumDISDemoManager::Tick` 中读取，与网络、PDU、UI 逻辑混在一起。

**建议**：参考 cesium2，创建专用的 `UCesiumDISInputRouterComponent` 或在 `UCesiumDISCameraRigComponent` 中处理输入。

#### 5.3.2 考虑独立相机 Pawn 方案

**参考 cesium2 的 `AOrbitCameraPawn`**：
- 将相机逻辑从实体 Actor 中分离到独立 Pawn
- 优势：自由模式下相机不依赖实体，切换更平滑
- 实体 Actor 只负责显示，不持有相机组件

#### 5.3.3 添加角色系统

**参考 DISForUnrealExample 的 UserRole 枚举**：
- Viewer：纯接收显示（当前行为）
- Sender：可发送 DIS PDU
- 为后续发送端功能预留架构空间

---

## 附录：文件索引

### DISForUnrealExample-ue5

| 文件 | 用途 |
|------|------|
| `Config/DefaultInput.ini` | 完整的 Action/Axis 输入映射 |
| `Config/DefaultEngine.ini` | 碰撞通道、固定帧率、GameMode |
| `Config/DefaultGame.ini` | DISClassMappings、网络默认值 |
| `Content/Enums/CameraTypes.uasset` | 相机模式枚举 |
| `Content/Enums/UserRole.uasset` | 用户角色枚举 |
| `Content/Enums/OrbitCameraRotationModes.uasset` | 环绕旋转模式 |
| `Content/Widgets/DesktopHUD.uasset` | 主 HUD |
| `Content/Widgets/CameraWidgets/*` | 相机视角切换 UI |
| `Content/Widgets/DISOptionsWidgets/*` | 网络/可视化选项 UI |
| `Content/GameModeBPs/DISGameState.uasset` | Socket 生命周期管理 |
| `Content/GameModeBPs/DISPlayerController.uasset` | 输入和相机控制 |
| `Source/GRILLDISExample/Custom_BPFL.h/.cpp` | Cesium 配置读取 |

### cesium2

| 文件 | 用途 |
|------|------|
| `Source/cesium2/OrbitCameraPawn.h/.cpp` | 环绕相机 Pawn（SpringArm + Camera） |
| `Source/cesium2/FlightDemoPlayerController.h/.cpp` | 输入处理、模式切换、实体聚焦 |

### cesium_dis_open (当前项目)

| 文件 | 用途 |
|------|------|
| `Source/cesium_dis/DIS/CesiumDISDemoManager.h/.cpp` | 主管理器（网络、UI、实体、相机输入） |
| `Source/cesium_dis/DIS/CesiumDISEntityActor.h/.cpp` | 实体 Actor（模型、相机、航位推算） |
| `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h/.cpp` | 相机模式管理组件 |
| `Source/cesium_dis/DIS/CesiumDISCameraTypes.h` | 视角模式枚举 |
| `Config/DefaultInput.ini` | 输入配置（当前无 Action/Axis 映射） |
| `Config/DefaultGame.ini` | DIS 实体映射配置 |
