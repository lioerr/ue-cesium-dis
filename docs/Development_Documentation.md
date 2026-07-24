# cesium_dis_open 项目开发文档

## 1. 项目概览

| 属性 | 值 |
|------|-----|
| **项目名称** | cesium_dis |
| **引擎版本** | Unreal Engine 5.7 |
| **构建配置** | BuildSettingsVersion.V6, DX12, SM6, 光线追踪 |
| **项目类型** | C++ 游戏项目（单模块） |
| **核心功能** | 基于 DIS (分布式交互仿真) 协议的 Cesium 3D 地球军事实体可视化系统 |

项目通过 UDP 接收符合 IEEE 1278.1-2012 标准的 DIS PDU 数据，在 Cesium 3D 地球上实时渲染军事实体（飞机、地面车辆、导弹），并提供军事战术风格的 UI 面板。

---

## 2. 目录结构

```
cesium_dis_open/
├── cesium_dis.uproject          # 项目描述文件
├── cesium_dis.sln               # VS 解决方案
├── Config/                      # 项目配置 (INI)
│   ├── DefaultEngine.ini        # 引擎配置：默认地图、GameMode、图形设置
│   ├── DefaultGame.ini          # DIS 实体映射、网络配置、可视化设置
│   └── DefaultInput.ini         # EnhancedInput 输入映射
├── Source/                      # C++ 源码
│   ├── cesium_dis.Target.cs
│   ├── cesium_disEditor.Target.cs
│   └── cesium_dis/
│       ├── cesium_dis.Build.cs  # 模块依赖
│       ├── DIS/                 # 核心业务逻辑 (6 个子目录)
│       └── Private/Tests/       # 13 个自动化测试文件
├── Content/                     # 游戏资产
│   ├── Main.umap                # 唯一关卡
│   ├── Actors/DISEntities/      # DIS 实体 Blueprint (~47个)
│   ├── Aircrafts/               # 14 种飞机资产
│   ├── GroundUnits/             # 9 种地面单位资产
│   ├── Materials/               # 共享材质 (32个)
│   ├── FX/                      # Niagara 拖尾特效
│   ├── Fonts/                   # 字体资产
│   ├── Images/                  # UI 图标和图片
│   └── CesiumSettings/          # Cesium Ion 服务器配置
├── Plugins/
│   └── UE_MCP_Bridge/           # 本地插件：编辑器 AI 工具桥接 (v0.3.0)
├── docs/                        # 技术文档与设计规格
├── tools/
│   └── dis_flight_simulator.py  # Python DIS 飞行模拟器 (558行)
└── .gitignore
```

---

## 3. 插件依赖

### 核心插件

| 插件 | 用途 |
|------|------|
| **CesiumForUnreal** | 3D 地理空间地球渲染、地形、3D Tiles |
| **GRILLDISForUnreal** | DIS 协议实现（UDP、PDU 处理、航位推算） |
| **GeoReferencing** | 坐标系转换（ECEF/LLA/ENU） |
| **ChaosVehiclesPlugin** | 车辆物理（可用但未直接使用） |

### 开发工具插件

| 插件 | 用途 |
|------|------|
| **PythonScriptPlugin** | 编辑器内 Python 脚本 |
| **ModelingToolsEditorMode** | 编辑器建模工具 |
| **UE_MCP_Bridge** | WebSocket 桥接，提供 185+ 编辑器工具 |

---

## 4. C++ 模块架构

### 4.1 模块依赖 (`cesium_dis.Build.cs`)

**公共依赖（15个模块）：**

| 模块 | 用途 |
|------|------|
| `Core`, `CoreUObject`, `Engine` | UE 基础 |
| `DeveloperSettings` | 配置类支持 |
| `InputCore`, `EnhancedInput` | 增强输入系统 |
| `Sockets`, `Networking` | UDP 网络 |
| `UMG`, `Slate`, `SlateCore` | UI 框架 |
| `Json`, `JsonUtilities` | JSON 序列化 |
| `CesiumRuntime` | Cesium 3D 地球 |
| `DISRuntime` | GRILL DIS 协议 |
| `GeoReferencing` | 地理坐标转换 |
| `ProceduralMeshComponent` | 程序化网格 |
| `Niagara` | 粒子特效 |

### 4.2 源码目录结构

```
Source/cesium_dis/DIS/
├── Core/                        # 核心编排
│   ├── CesiumDISDemoManager.h/.cpp    # 主控制器 (1769行)
│   ├── CesiumDISGameMode.h/.cpp       # 游戏模式
│   └── CesiumDISSettings.h            # 开发者设置
├── Entity/                      # 实体类与数据
│   ├── CesiumDISEntityActor.h/.cpp    # 基础实体 (IDISInterface)
│   ├── CesiumDISAirEntity.h/.cpp      # 空中实体子类
│   ├── CesiumDISLandEntity.h/.cpp     # 地面实体子类
│   ├── CesiumDISTrailComponent.h/.cpp # 拖尾组件
│   ├── CesiumDISEntityLabelWidget.h/.cpp # 3D标签控件
│   ├── CesiumDISEntityVisualSettings.h/.cpp # 可视化映射设置
│   ├── CesiumDISEntityCatalog.h/.cpp  # 默认实体目录
│   ├── CesiumDISEntityHudData.h       # HUD 数据结构
│   └── CesiumDISVisualProfile.h       # 可视化配置结构
├── Network/                     # 网络层
│   ├── CesiumDISNetworkSubsystem.h/.cpp # UDP 子系统
│   ├── CesiumDISNetworkTypes.h         # Socket 状态结构
│   └── CesiumDISStateConverter.h/.cpp  # ECEF 验证与旋转数学
├── Camera/                      # 摄像机系统
│   ├── CesiumDISCameraRigComponent.h/.cpp # 视图模式控制
│   └── CesiumDISCameraTypes.h           # 视图模式枚举
├── UI/                          # Slate UI 样式
│   ├── CesiumDISStyle.h/.cpp           # 军事战术颜色常量
│   └── CesiumDISStatusTypes.h          # 状态快照结构
└── Utils/                       # 地理空间工具
    └── CesiumDISGeoUtils.h/.cpp        # ECEF 格式化与转换
```

---

## 5. 类继承体系

```
UGameInstanceSubsystem
  └── UCesiumDISNetworkSubsystem          — UDP Socket 管理

UDeveloperSettings
  ├── UCesiumDISSettings                  — 主配置 (接收/摄像机/可视化)
  └── UCesiumDISEntityVisualSettings      — 实体可视化映射配置

AGameModeBase
  └── ACesiumDISGameMode                  — 设置 GlobeAwareDefaultPawn

AActor
  ├── ACesiumDISDemoManager               — 中央编排器 + UI 管理
  └── ACesiumDISEntityActor (IDISInterface)  — 基础 DIS 实体
        ├── ACesiumDISAirEntity           — 空中实体 (尾焰/水汽 FX)
        └── ACesiumDISLandEntity          — 地面实体 (扬尘 FX)

UActorComponent
  ├── UCesiumDISTrailComponent            — ECEF 轨迹点存储
  └── UCesiumDISCameraRigComponent        — 视图模式切换

UUserWidget
  └── UCesiumDISEntityLabelWidget         — 3D 屏幕空间标签
```

---

## 6. 核心系统详解

### 6.1 网络子系统 (`UCesiumDISNetworkSubsystem`)

**类型：** `UGameInstanceSubsystem`（生命周期跟随游戏实例）

- 封装 GRILL 的 `UUDPSubsystem` 管理 UDP 接收 Socket
- 提供 `StartReceive()` / `StopReceive()` 蓝图可调用函数
- 支持配置：回环地址、游戏线程接收、地址/端口
- 默认监听：`0.0.0.0:3001`

**数据流：**

```
UDP Socket (port 3001)
  → GRILL UUDPSubsystem (数据接收)
  → GRILL UPDUProcessor (PDU 解析)
  → GRILL ADISGameManager (实体生命周期)
  → UDISReceiveComponent (航位推算 + 事件分发)
  → ACesiumDISEntityActor (位置更新 + 渲染)
```

### 6.2 演示管理器 (`ACesiumDISDemoManager`)

**类型：** `AActor`，关卡中的中央控制器（1769行，项目最大类）

**职责：**

- **基础设施生成：** 自动 Spawn `ADISGameManager`、`AGeoReferencingSystem`
- **实体管理：** 维护 `TMap<FEntityID, ACesiumDISEntityActor*> EntityActors`
- **PDU 路由：** 根据 DIS Domain 字段分发到对应子类（空中/地面/基础）
- **视觉映射：** 通过 `FCesiumDISEntityTypeVisualMapping` 解析网格、特效、缩放、偏移
- **UI 系统：** 创建四个 Slate 视口控件
  - Options Panel（设置覆盖层）
  - Status Panel（左上角状态栏）
  - Entities Panel（右下角实体列表，SListView）
  - Selected Entity Detail Panel（左下角详情视图）
- **键盘快捷键：** N=自由视图, M=下一个实体, F=聚焦, O=切换选项

**DIS GameManager 初始化（关键模式）：**

使用 **延迟 Spawn**（Deferred Spawning），因为 `BeginPlay()` 会处理 `DISClassEnum` 构建映射表。必须在 `FinishSpawningActor()` 前设置好 `ExerciseID` 和通配符映射。

### 6.3 实体系统

#### 基础实体 (`ACesiumDISEntityActor`)

实现 `IDISInterface`（GRILL 插件接口），包含 9 个组件：

| 组件 | 类型 | 用途 |
|------|------|------|
| Root | `USceneComponent` | 场景根 |
| Mesh | `UStaticMeshComponent` | 默认锥体网格，被可视化配置替换 |
| SkeletalMesh | `USkeletalMeshComponent` | 动画飞机模型 |
| LabelWidgetComponent | `UWidgetComponent` | 屏幕空间实体标签 |
| GlobeAnchor | `UCesiumGlobeAnchorComponent` | Cesium 地球定位 (ECEF) |
| CameraBoom | `USpringArmComponent` | 跟随摄像机臂 |
| FollowCamera | `UCameraComponent` | 实体附加摄像机 |
| GrDISReceiveComponent | `UDISReceiveComponent` | GRILL DIS 接收（航位推算） |
| TrailComponent | `UCesiumDISTrailComponent` | ECEF 轨迹 |

**关键行为：**

- 首次收到 PDU：调用 `InitializeFromEntityState()` 解析可视化配置、设置网格、注册到 DemoManager
- 后续 PDU：通过 `GlobeAnchor->MoveToEarthCenteredEarthFixedPosition(ECEF)` 更新位置
- 旋转：通过 `FCesiumDISStateConverter::MakeEastSouthUpRotation()` 将 DIS 航向转换为 East-South-Up
- 跳变检测：拒绝超过 `MaxSingleUpdateMeters`（默认50km）的 ECEF 跳变
- 跟随摄像机：插值轨道（yaw/pitch/distance），使用 `FInterpTo` 平滑

#### 空中实体 (`ACesiumDISAirEntity`)

扩展基础实体，增加：

- **Exhaust 尾焰** Niagara 粒子：强度随速度缩放（0.1~1.0，300m/s 参考）
- **Vapor 水汽** Niagara 粒子：垂直 G 力超过阈值（默认7G）时激活
- 静态工具函数：`CalculateExhaustIntensity()`、`CalculateVerticalG()` — 暴露用于单元测试

#### 地面实体 (`ACesiumDISLandEntity`)

扩展基础实体，增加：

- **Dust 扬尘** Niagara 粒子：速度超过阈值（默认5m/s）时激活
- 静态工具函数：`ShouldActivateDust()` — 暴露用于单元测试

#### 拖尾组件 (`UCesiumDISTrailComponent`)

- 简单 `TArray<FVector>` 存储 ECEF 点
- 可配置最大轨迹点数（默认120，最小2）
- 超出时 FIFO 移除

#### 实体标签 (`UCesiumDISEntityLabelWidget`)

- 纯 C++ `UUserWidget`（无 Blueprint）
- 编程构建控件树：`UBorder` > `UTextBlock`
- 阵营着色文本（友军/敌军/中立）
- 使用 `FSlateFontMeasure` 精确像素尺寸测量

### 6.4 摄像机系统 (`UCesiumDISCameraRigComponent`)

**视图模式：**

- `FreeFlying`：使用 Cesium 的 `AGlobeAwareDefaultPawn`，WASD 自由飞行
- `Focus`：聚焦到选中实体，轨道跟随

**控制参数：**

- `OrbitRotationSensitivity` — 轨道旋转灵敏度
- `ZoomSensitivity` — 缩放灵敏度
- 使用 `FInterpTo` 实现平滑过渡

### 6.5 Cesium 集成模式

**地球定位：**

- 每个实体拥有 `UCesiumGlobeAnchorComponent`
- 位置设置：`GlobeAnchor->MoveToEarthCenteredEarthFixedPosition(EcefLocation)`
- 朝向设置：`GlobeAnchor->SetEastSouthUpRotation(Quat)`
- `SetAdjustOrientationForGlobeWhenMoving(true)` — 跨球面移动时自动调整朝向
- `SetTeleportWhenUpdatingTransform(true)` — 瞬移更新（无插值）

**默认 Pawn：**

- `ACesiumDISGameMode` 使用 Cesium 的 `GlobeAwareDefaultPawn`
- 支持任意纬度/经度的正确 WASD 移动
- 运行时禁用碰撞以允许任意高度自由飞行

**坐标转换：**

- `FCesiumDISGeoUtils::EcefToLla()` — 使用 WGS-84 椭球参数手动 ECEF→LLA 转换
- 用于 HUD 显示实体地理坐标

### 6.6 DIS 集成（GRILL 插件）

**航位推算模式（`ECesiumDISMovementMode`）：**

| 模式 | PerformDeadReckoning | Smoothing | 说明 |
|------|---------------------|-----------|------|
| RawPDU | false | - | 仅使用原始 PDU 位置 |
| DeadReckoning | true | false | 航位推算，无平滑 |
| DeadReckoningSmoothed | true | true (0.5s) | 航位推算 + 平滑 |

**跳变检测：**

- 阈值：`MaxSingleUpdateMeters = 50000.0f`（50km）
- 仅对航位推算更新生效；原始 PDU 更新始终通过

---

## 7. 配置系统

### 7.1 `UCesiumDISSettings`（主配置）

存储于 `DefaultGame.ini`，在 Project Settings 中可编辑：

**接收设置：**

| 属性 | 说明 | 默认值 |
|------|------|--------|
| `ExerciseID` | DIS 演习 ID | - |
| `AutoConnect` | 自动连接 | - |
| `Address` | 接收地址 | `0.0.0.0` |
| `Port` | 接收端口 | `3001` |
| `Loopback` | 回环模式 | - |

**可视化设置：**

| 属性 | 说明 |
|------|------|
| `ShowLabels` | 显示标签 |
| `ShowTrails` | 显示轨迹 |
| `MaxTrailPoints` | 最大轨迹点数 |

**摄像机设置：**

| 属性 | 说明 |
|------|------|
| `OrbitRotationSensitivity` | 轨道旋转灵敏度 |
| `ZoomSensitivity` | 缩放灵敏度 |

**其他：**

| 属性 | 说明 | 默认值 |
|------|------|--------|
| `EntityTimeoutSeconds` | 实体超时 | 30秒 |
| `MovementMode` | 运动模式 | DeadReckoningSmoothed |

### 7.2 `UCesiumDISEntityVisualSettings`（可视化映射）

独立的 `UDeveloperSettings`，映射 DIS EntityType 枚举到网格和特效：

- `TArray<FCesiumDISEntityTypeVisualMapping>` — 可配置映射表
- 回退到 `FCesiumDISEntityCatalog::MakeDefaultMappings()`（12个硬编码映射）
- 支持 Static Mesh、Skeletal Mesh、Niagara 特效

### 7.3 `DefaultGame.ini` 中的实体映射

配置了 16 个 DIS EntityType → Blueprint 类映射：

- **空中（12种）：** A-10, AH-64, C-130, C-17, F-15, F-16, F-18, MiG-29, MQ-9, SU-33, F-22 等
- **地面（4种）：** M-1973, SA-6, Soldier 等

---

## 8. 输入系统

使用 **Enhanced Input** 系统：

| 动作 | 按键 | 用途 |
|------|------|------|
| FreeView | N | 恢复自由飞行摄像机 |
| NextDirectView | M | 循环到下一个实体 |
| Focus | F | 聚焦到选中实体 |
| ToggleOptions | O | 显示/隐藏选项面板 |
| MoveForward/Back | W/S | 前进/后退 |
| MoveRight | A/D | 左移/右移 |
| MoveUp/Down | Space/LCtrl, E/Q | 上升/下降 |
| Turn/Look | 方向键 | 摄像机旋转 |

---

## 9. UI 系统（Slate）

主 UI 完全使用 C++ Slate 构建（非 UMG）：

**四个面板：**

1. **Options Panel** — 设置覆盖层（接收配置、可视化选项）
2. **Status Panel** — 左上角状态栏（连接状态、实体计数）
3. **Entities Panel** — 右下角实体列表（SListView，双击选择）
4. **Selected Entity Detail** — 左下角选中实体详情

**样式特点：**

- 军事战术配色：绿色/琥珀色/红色（通过 `CesiumDISStyle` 常量）
- 所有 UI 文本为中文
- 自定义 `SCesiumDISInputBlocker` 拦截鼠标事件，防止穿透面板
- 使用 `Text_Lambda` 实现动态文本更新
- 输入模式切换：`FInputModeGameOnly`（自由摄像机）↔ `FInputModeGameAndUI`（面板交互）

---

## 10. 资产清单

### 10.1 飞机资产（14种）

| 飞机 | 类型 | 资产内容 |
|------|------|----------|
| A10 | 对地攻击 | 骨骼网格、13动画、6材质、18纹理 |
| AH64 | 武装直升机 | 骨骼网格、ABP、BP、物理、损伤变体、特效 |
| C130 | 运输机 | 静态网格、2主材质、纹理 |
| C17 | 战略运输机 | 静态网格、纹理 |
| AWACS | 预警机 | 28资产（模块化网格部件） |
| F15C | 空优战斗机 | 骨骼网格、ABP、11动画、3混合空间、9材质、24纹理 |
| F16 | 多用途战斗机 | 骨骼网格、ABP、16动画、4混合空间、5材质、21纹理 |
| F18C | 舰载战斗机 | 骨骼网格、ABP、物理、LOD、损伤变体、特效 |
| F22 | 隐身战斗机 | 5资产（网格、3材质、1纹理） |
| MQ9 | 无人机 | 骨骼网格、3动画、7材质、导弹静态网格、20+纹理 |
| MiG29 | 多用途战斗机 | 骨骼网格、ABP、11动画、3混合空间、6材质 |
| Su30 | 多用途战斗机 | 骨骼网格、ABP、物理、5动画、2材质 |
| SU33 | 舰载战斗机 | 骨骼网格、ABP、15动画、3混合空间、8材质 |
| TU95 | 战略轰炸机 | 骨骼网格、物理、4材质、15纹理 |

### 10.2 地面单位资产（9种）

| 单位 | 类型 |
|------|------|
| West_APC_Stryker | 装甲运兵车 |
| West_IFV_M2A3Bradley | 步兵战车 |
| West_Truck_M923 | 运输卡车 |
| East_MLRS_Smerch | 多管火箭炮 |
| M-1973 (2S3 Akatsia) | 自行火炮 |
| SA-2 | 防空导弹系统 |
| SA-6 | 防空导弹系统 |
| SCUD | 战术弹道导弹 |
| SNR-75 | 雷达系统 |

### 10.3 DIS 实体 Blueprint（~47个）

- **空中实体：** 14个（A10, AH64, AWACS, C130, C17, F15, F16, F18, F22, MiG29, MQ9, SU27, SU33, Tu95）
- **地面实体：** 12个（M1973, M2Bradley, M923, SA2, SA6, SNR75, Soldier, Soldier_Parachute, SS1Scud, Stryker, Ural375, ZIL157）
- **导弹实体：** 15个（AIM-120/7/9, AGM-114/142/65/88, GBU-12, RPG, MIM-104, RIM-116/66, BGM-109/71, RGM-84）
- **基础 BP：** DISEntity_BPBase, DISEntity_BPMissileBase, DISSendEntity_BPBase
- **发送 BP：** AH64_StaticDISSender, F16_DISSender, Stryker_DISSender

### 10.4 其他资产

- **材质：** 32个共享材质（主材质、迷彩、座舱玻璃等）
- **特效：** 3个 Niagara 系统（拖尾）
- **字体：** Bombardier, Proxima Nova (Bold, Regular)
- **UI 图片：** 按钮状态、列表项状态、背景图
- **Cesium 配置：** CesiumIonSaaS 服务器配置
- **总计：** 649 个 .uasset 文件

---

## 11. 自动化测试

13个 C++ 测试文件（`#if WITH_DEV_AUTOMATION_TESTS` 守护）：

| 测试文件 | 测试内容 |
|----------|----------|
| CesiumDISAirEntityTests | 尾焰强度计算、垂直G力计算 |
| CesiumDISLandEntityTests | 扬尘激活阈值 |
| CesiumDISEntityCatalogTests | 默认目录数量(12)、无重复、所有有网格 |
| CesiumDISEntityVisualSettingsTests | 可视化映射解析 |
| CesiumDISEntityRoutingTests | 实体路由逻辑 |
| CesiumDISEntityHudDataTests | PDU→HUD数据构建 |
| CesiumDISGeoUtilsTests | ECEF/LLA 坐标转换 |
| CesiumDISStateConverterTests | ECEF 验证、大跳变检测、ESU 旋转 |
| CesiumDISCameraModeTests | 摄像机视图模式切换 |
| CesiumDISTrailComponentTests | 轨迹追加/清除/最大值管理 |
| CesiumDISSettingsTests | 设置默认值和配置 |
| CesiumDISNetworkTypesTests | Socket 状态结构 |
| CesiumDISGrillIntegrationTests | IDISInterface 实现、跳变拒绝、子类继承 |

---

## 12. 外部工具

### Python DIS 飞行模拟器 (`tools/dis_flight_simulator.py`)

558行 Python 脚本，用于生成真实飞机飞行轨迹：

- 使用 `open-dis` 库发送符合 IEEE 1278.1-2012 的 Entity State PDU
- LLA→ECEF 坐标转换（WGS84）
- 生成包含爬升、俯冲、左右转弯的4阶段飞行路径
- 计算 psi/theta/phi（航向/俯仰/滚转）及协调转弯物理
- 以 20Hz 频率通过 UDP 发送到 `127.0.0.1:3001`
- 命令行可配置起止坐标、速度、机动强度、循环模式

**使用示例：**

```bash
python tools/dis_flight_simulator.py --start-lat 39.9 --start-lon 116.4 --end-lat 25.0 --end-lon 121.5 --speed 100
```

---

## 13. 架构总览图

```
                        ┌─────────────────────┐
                        │  UCesiumDISSettings  │ (DeveloperSettings)
                        │  UCesiumDISEntityVisual │ (DeveloperSettings)
                        └─────────┬───────────┘
                                  │ 读取配置
                        ┌─────────▼───────────┐
                        │ ACesiumDISGameMode    │ (设置 GlobeAwareDefaultPawn)
                        └──────────────────────┘
                                  │ 生成
    UDP Socket ──────────►┌───────▼────────────────┐    ┌─────────────────────┐
   (GRILL UUDPSubsystem)  │ ACesiumDISDemoManager   │───►│ Slate UI 面板       │
                          │  - 实体管理              │    │ (选项/状态/列表)    │
                          │  - GRILL Spawn           │    └─────────────────────┘
                          │  - 输入处理              │
                          └───────┬────────────────┘
                                  │ 管理
              ┌───────────────────┼───────────────────┐
              ▼                   ▼                   ▼
   ┌──────────────┐   ┌──────────────┐   ┌──────────────┐
   │Entity (Base) │   │AirEntity     │   │LandEntity    │
   │  - GlobeAnchor│   │ - 尾焰 FX    │   │ - 扬尘 FX    │
   │  - DISReceive │   │ - 水汽 FX    │   │              │
   │  - Trail      │   │              │   │              │
   │  - Camera     │   │              │   │              │
   │  - Label      │   │              │   │              │
   └──────┬───────┘   └──────────────┘   └──────────────┘
          │ 接收 PDU 来自
          ▼
   ┌──────────────────┐    ┌──────────────────┐
   │GRILL Plugin      │    │CesiumForUnreal   │
   │ - ADISGameManager│    │ - 地球渲染        │
   │ - UDISReceiveComp│    │ - GlobeAnchor     │
   │ - UPDUProcessor  │    │ - GlobeAwarePawn  │
   └──────────────────┘    └──────────────────┘
```

---

## 14. 开发工作流

### 设计→实现流程

项目采用正式的设计-审查-实现工作流（2026年7月7-9日可见多轮迭代）：

1. **设计规格** (`docs/specs/*.md`) — 详细设计文档
2. **实现计划** (`docs/plans/*.md`) — 对应每个规格的实施计划
3. **验证清单** (`docs/validation/*.md`) — PIE 验证检查表
4. **实现** — C++ 代码编写
5. **测试** — 13个自动化测试文件

### 关键设计决策

1. **C++ 优先：** 几乎所有逻辑在 C++ 中实现（非 Blueprint），便于维护和扩展
2. **实体域子类化：** Air/Land 子类通过 DIS Domain 字段自动选择，支持域特定特效
3. **双设置系统：** 主配置 + 可视化映射分离，均通过 `UDeveloperSettings` 持久化
4. **延迟 Spawn 模式：** GRILL DISGameManager 必须使用延迟生成以正确初始化映射表
5. **Slate UI：** 完全 C++ 构建，避免 Blueprint UI 的维护成本

---

## 15. 扩展点

| 扩展方向 | 方法 |
|----------|------|
| 新增实体类型 | 在 `DefaultGame.ini` 添加 EntityType→Blueprint 映射 |
| 新增可视化配置 | 在 `UCesiumDISEntityVisualSettings` 添加映射条目 |
| 新增空中特效 | 继承 `ACesiumDISAirEntity`，添加 Niagara 组件 |
| 新增地面特效 | 继承 `ACesiumDISLandEntity`，添加 Niagara 组件 |
| 新增 UI 面板 | 在 `ACesiumDISDemoManager` 添加 Slate 控件 |
| 新增 DIS PDU 类型 | 扩展 `ACesiumDISDemoManager` 的 PDU 回调处理 |
| 自定义航位推算 | 修改 `FCesiumDISStateConverter` 逻辑 |

---

## 16. 关键代码文件索引

| 文件 | 行数 | 职责 |
|------|------|------|
| `CesiumDISDemoManager.h/.cpp` | ~1769 | 中央编排器、UI、实体管理 |
| `CesiumDISEntityActor.h/.cpp` | ~412 | 基础 DIS 实体行为 |
| `CesiumDISAirEntity.h/.cpp` | - | 空中实体特效逻辑 |
| `CesiumDISLandEntity.h/.cpp` | - | 地面实体特效逻辑 |
| `CesiumDISNetworkSubsystem.h/.cpp` | - | UDP 网络管理 |
| `CesiumDISStateConverter.h/.cpp` | - | ECEF 坐标验证与转换 |
| `CesiumDISCameraRigComponent.h/.cpp` | - | 摄像机模式管理 |
| `CesiumDISEntityVisualSettings.h/.cpp` | - | 实体可视化映射 |
| `CesiumDISGeoUtils.h/.cpp` | - | 地理坐标工具 |
| `CesiumDISStyle.h/.cpp` | - | UI 样式常量 |
