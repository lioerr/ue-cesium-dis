# DISForUnrealExample-ue5 可移植借鉴分析与 C++ 实现建议

## 结论

当前项目 `cesium_dis_open` 已经具备更适合作为主线的 C++ 架构：用 `ACesiumDISDemoManager` 接入 GRILL DIS 的 UDP 子系统和 PDU 处理器，用 `ACesiumDISEntityActor` 完成 Cesium ECEF 定位、航位推算、实体显示和跟随相机，用 Slate/C++ 绘制调试与实体面板。因此，不建议把 `DISForUnrealExample-ue5` 的蓝图直接迁移进来。

推荐迁移方向是：保留当前 C++ 管线，把参考项目中的 DIS 配置、实体类型映射、网络选项、实体查看器交互、可视化开关、发送端角色和排障流程，用 C++ 重写为可维护的模块。

## 项目对比

| 项目 | 定位 | 主要实现方式 | 可复用价值 |
| --- | --- | --- | --- |
| `cesium_dis_open` | Cesium + DIS 的 C++ 原型/演示项目 | C++ Actor、Slate、GRILL DIS 子系统、Cesium Globe Anchor | 应作为主线继续演进 |
| `DISForUnrealExample-ue5` | GRILL DIS 插件示例工程 | 大量 Blueprint、配置、插件内容资产，少量 C++ BP 函数库 | 借鉴产品功能和数据组织方式，不直接搬蓝图 |

## 当前项目现状

### 模块与依赖

当前项目模块 `cesium_dis` 已经在 `Source/cesium_dis/cesium_dis.Build.cs` 引入核心依赖：

- `Sockets`、`Networking`：基础 UDP/网络能力。
- `UMG`、`Slate`、`SlateCore`：当前状态面板、选项面板、实体列表面板。
- `Json`、`JsonUtilities`：后续可用于外部配置和实体映射表。
- `CesiumRuntime`：Cesium ECEF 定位和地理空间锚定。
- `DISRuntime`：GRILL DIS 插件运行时类型、UDP 子系统、PDU 处理器、航位推算库。
- `ProceduralMeshComponent`：后续可用于轨迹、图标或动态可视化。

项目插件配置位于 `cesium_dis.uproject`，已启用 `CesiumForUnreal`、`GRILLDISForUnreal`、`GeoReferencing`、`ChaosVehiclesPlugin`。参考项目额外启用了 `LowEntryExtStdLib`，但当前 C++ 目标不应依赖它；它主要服务蓝图便捷函数。

### 主流程

当前主流程集中在 `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`：

1. `BeginPlay` 从 `UGameInstance` 获取 `UUDPSubsystem` 和 `UPDUProcessor`。
2. 绑定 `OnEntityStatePDUProcessed`、`OnEntityStateUpdatePDUProcessed`、`OnRemoveEntityPDUProcessed`。
3. `StartListening` 调用 `UUDPSubsystem::OpenReceiveSocket` 打开接收 socket。
4. 收到 `FEntityStatePDU` 后按 `ExerciseID` 过滤。
5. `FindOrSpawnEntity` 创建或复用 `ACesiumDISEntityActor`。
6. 实体 Actor 负责应用 PDU 状态、显示模型、标签、相机和航位推算。
7. `Tick` 清理超时实体，并处理锁定相机的鼠标输入。

这条链路已经比参考项目更接近“全部 C++ 实现”的目标。

### 实体显示与状态转换

`ACesiumDISEntityActor` 当前承担以下职责：

- 通过 `UCesiumGlobeAnchorComponent::MoveToEarthCenteredEarthFixedPosition` 使用 DIS ECEF 坐标定位。
- 通过 `FCesiumDISStateConverter::MakeEastSouthUpRotation` 将 DIS 姿态转为 Cesium East-South-Up 旋转。
- 通过 `UDeadReckoning_BPFL::DeadReckoning` 进行航位推算。
- 通过 `FCesiumDISVisualProfile` 匹配实体标识/实体类型并应用静态网格、缩放、标签偏移和阵营颜色。
- 通过 `UTextRenderComponent` 显示实体标识。
- 通过 `USpringArmComponent` + `UCameraComponent` 提供跟随/锁定视角。

`FCesiumDISStateConverter` 已提供三个关键保护：

- 拒绝 NaN/Inf ECEF 坐标。
- 拒绝接近零的 ECEF 坐标，避免实体出现在地心。
- 检测过大跳变，避免航位推算中视觉突变。

### UI 与 HUD

当前项目已用 C++/Slate 实现：

- 启动选项面板：接收地址、端口、Exercise ID、实体超时、运动模式、开始/停止/重启/清理。
- 状态面板：监听状态、端口、实体数、上次 PDU、运动模式、警告。
- 实体列表：显示活跃实体、DIS ID、速度、运动模式、更新时间。
- 选中实体详情：显示阵营、实体类型、速度、姿态、ECEF、更新时间。
- 相机操作：选择下一个、锁定单位、自由视角、聚焦单位。

这些功能覆盖了参考项目 README 中实体查看器的大部分核心价值，但还缺少完整的多相机模式枚举和更丰富的可视化开关。

### 测试覆盖

当前已有 Unreal Automation Tests：

- `Source/cesium_dis/Private/Tests/CesiumDISStateConverterTests.cpp`：验证 ECEF 有效性和跳变检测。
- `Source/cesium_dis/Private/Tests/CesiumDISEntityHudDataTests.cpp`：验证 HUD 文本格式、阵营中文文本、速度和航向换算。

后续所有迁移都应优先补 C++ 自动化测试，尤其是配置解析、实体映射、PDU 过滤和相机模式。

## 参考项目可借鉴内容

### 网络配置模型

参考项目 README 把网络参数暴露为用户可配置项：

- Exercise ID、Site ID、Application ID。
- 是否连接接收 socket。
- 接收端是否使用 multicast。
- 是否允许 loopback。
- 接收 IP 与接收端口。
- 是否连接发送 socket。
- 发送类型：multicast、broadcast、unicast。
- 发送 IP 与发送端口。

当前项目只暴露了接收地址、接收端口、Exercise ID、实体超时和运动模式。建议将参考项目的完整网络选项迁移为 C++ 配置结构，而不是继续堆在 `ACesiumDISDemoManager` 上。

建议新增：

```cpp
USTRUCT(BlueprintType)
struct FCesiumDISNetworkSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    uint8 ExerciseID = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    uint16 SiteID = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    uint16 ApplicationID = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FString ReceiveAddress = TEXT("0.0.0.0");

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 ReceivePort = 3001;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bReceiveLoopback = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bReceiveMulticast = false;
};
```

发送端可拆成 `FCesiumDISSendSettings`，避免接收 Demo Manager 变成全能类。

### DISClassMappings 数据组织

参考项目在 `Config/DefaultGame.ini` 中提供大量 `DISClassMappings`：把 `EntityKind/Domain/Country/Category/Subcategory/Specific/Extra` 映射到实体蓝图。当前项目也拷贝了部分配置，但当前 C++ 代码尚未真正读取这些映射来生成不同实体模型。

示例项目的数据绑定不是按“飞机名称”或 `Marking` 文本直接绑定，而是按 DIS 标准里的 `EntityType` 枚举绑定本地资源。绑定链路如下：

1. UDP 数据进入后，由 GRILL DIS 插件解析成 `FEntityStatePDU` 等 PDU 结构。
2. `DISGameState` / `DISGameManager` 负责 socket 生命周期和实体管理。
3. 收到 Entity State PDU 后，插件读取 PDU 内的 `EntityType`，也就是 `EntityKind`、`Domain`、`Country`、`Category`、`Subcategory`、`Specific`、`Extra` 这组枚举。
4. 插件用这组枚举去查 `DISEnumerationMappings.uasset` 或 `Config/DefaultGame.ini` 里的 `DISClassMappings`。
5. 找到匹配项后，实例化对应的本地实体蓝图，例如 `/Game/Actors/DISEntities/Air/DISEntity_F16.DISEntity_F16_C`。
6. 该本地实体蓝图必须实现 GRILL DIS 插件提供的 DIS Interface，并挂载 DIS Receive Component；Interface 函数需要返回对应的 DIS 组件。
7. 后续同一个 `EntityID` 的 PDU 会继续路由到同一个本地实体实例，由 DIS Receive Component 更新位置、姿态、航位推算和可视化状态。

以 F-16 为例，参考项目配置中有如下映射：

```ini
+DISClassMappings=(DISEntity=/Game/Actors/DISEntities/Air/DISEntity_F16.DISEntity_F16_C,AssociatedDISEnumerations=((EntityKind=1,Domain=2,Country=225,Category=1,Subcategory=3,Specific=0,Extra=0),(EntityKind=1,Domain=2,Country=225,Category=1,Subcategory=3,Specific=3,Extra=1)))
```

这表示：只要收到的 PDU `EntityType` 等于上述任一枚举组合，示例项目就会生成本地 `DISEntity_F16` 资源，而不是生成 A10、C17 或其他实体。若没有任何映射命中，示例项目会在日志中出现类似 `No mapping exists between an actor and the DIS Enumeration of: ...` 的提示，此时需要检查 `DISEnumerationMappings.uasset` 或 `DISClassMappings` 配置。

对当前项目来说，要迁移的是这套“DIS 枚举 -> 本地资源”的绑定机制，而不是蓝图资源本身。当前 C++ 项目应把 `Pdu.EntityType` 作为主 key，把匹配结果绑定到 `ACesiumDISEntityActor` 子类、静态网格、GLB 路径或视觉配置。`Marking` 适合做显示名称或次级匹配，不适合作为主绑定键，因为不同仿真源可能发送相同平台类型但不同标识文本。

对当前项目来说，正确迁移方式是：

1. 保留 GRILL DIS 的 `DISRuntimeSettings` 作为兼容数据源。
2. 新增当前项目自己的 C++ 映射结构，例如 `UCesiumDISEntityVisualSettings`。
3. 将 `DISClassMappings` 的思想转换成“实体类型 -> C++ Visual Profile / Actor Class / Mesh / GLB 路径”。
4. 优先使用软引用 `TSoftObjectPtr<UStaticMesh>`、`TSoftClassPtr<ACesiumDISEntityActor>`，避免启动时加载所有资产。
5. 让 `ACesiumDISDemoManager::ResolveVisualProfile` 从配置资产/DeveloperSettings 读取，而不是只依赖 Actor 上手工填的 `VisualProfiles`。

建议目标结构：

```cpp
USTRUCT(BlueprintType)
struct FCesiumDISEntityTypeVisualMapping
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FEntityType EntityType;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TSoftObjectPtr<UStaticMesh> StaticMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FString RuntimeGlbPath;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float Scale = 1.0f;
};
```

当前 `FCesiumDISVisualProfile` 已有 `RuntimeGlbPath` 字段，但还没有加载/使用逻辑。该字段是接入运行时模型加载的自然扩展点。

### 实体查看器交互

参考项目实体查看器提供四类视角：

- Free Flying：自由飞行，不附着实体。
- Direct View：实体前向固定视角。
- Orbital View - Local：围绕实体，随实体旋转。
- Orbital View - World：围绕实体，但不随实体旋转。

当前项目已有自由视角、聚焦单位、锁定单位和 Orbit 输入雏形。建议迁移为 C++ 枚举并下沉到实体 Actor 或专用 Camera Controller：

```cpp
UENUM(BlueprintType)
enum class ECesiumDISEntityViewMode : uint8
{
    FreeFlying,
    DirectView,
    LocalOrbit,
    WorldOrbit
};
```

建议职责划分：

- `ACesiumDISDemoManager`：只维护选中实体和当前视角模式。
- `ACesiumDISEntityActor`：提供相机挂点、前向视角、局部 Orbit 组件。
- `ACesiumDISViewerController` 或 `UCesiumDISCameraRigComponent`：处理鼠标/键盘输入、视角切换、平滑过渡。

这样可以避免当前 `ACesiumDISDemoManager` 持续膨胀。

### 可视化开关

参考项目提供：

- Entity Labels：显示标识、距离、高度。
- Entity Icons：远距离图标。
- Ribbon Trails：轨迹尾迹。

当前项目已有标签和实体列表，但还没有距离/高度、图标和轨迹。建议按优先级迁移：

1. 标签增强：从 ECEF 转经纬高，显示距离玩家、海拔、速度。
2. 图标模式：距离超过阈值时隐藏 Mesh，显示 Billboard 或 Widget Component。
3. 轨迹模式：记录最近 N 个 ECEF/Unreal 坐标点，用 `USplineComponent` 或 `UProceduralMeshComponent` 绘制。
4. Cesium 原点重定位注意事项：参考项目明确说明 Ribbon Trails 在 Cesium 原点重定位时可能有问题。当前项目应优先保存 ECEF 历史点，每帧转换到当前世界坐标，而不是只存 Unreal 世界坐标。

### 发送端角色

参考项目提供 Viewer、Tank、Aircraft 三类角色，其中 Tank/Aircraft 会发送 DIS 包。当前项目目前主要是接收和显示。

建议以 C++ 分阶段迁移：

1. 新增 `UCesiumDISSenderComponent`，负责从拥有者 Actor 读取位置、速度、姿态并构造 `FEntityStatePDU`。
2. 新增 `ACesiumDISLocalEntityActor`，作为本机可控实体基类。
3. 新增 `ACesiumDISGroundVehiclePawn`，对接 Chaos Vehicles 或普通 Pawn Movement。
4. 新增 `ACesiumDISAircraftPawn`，如确实需要高保真飞行，再评估 JSBSim 插件；不要先把 JSBSim 作为接收显示链路的硬依赖。
5. 发送 socket 生命周期由独立 `UCesiumDISNetworkSubsystem` 管理。

### Cesium 配置方式

参考项目的唯一项目级 C++ 代码 `UCustom_BPFL` 只是读取 `Game.ini` 并设置 Cesium Ion/TMS Raster Overlay。该实现是蓝图辅助层，不建议原样迁移。

可以借鉴的是“通过配置驱动 Cesium 数据源”：

- `WorldTerrainCesiumURL`
- `WorldTerrainCesiumIonToken`
- `WorldTerrainCesiumIonAssetID`
- `PhotogrammetryCesiumURL`
- `PhotogrammetryCesiumIonToken`
- `PhotogrammetryCesiumIonAssetID`

当前项目应改为 C++ `UDeveloperSettings` 或 `UGameInstanceSubsystem`：

- `UCesiumDISWorldSettings`：保存 Terrain/Photogrammetry 的 URL、Ion Token、Asset ID。
- `UCesiumDISWorldBootstrapSubsystem`：启动时查找场景中的 Cesium Tileset/Raster Overlay 并应用配置。
- 敏感 token 不应提交到 `DefaultGame.ini`，只放本机 `Saved/Config/.../Game.ini` 或环境变量。

## 不建议直接迁移的内容

- 不直接迁移参考项目的蓝图 `DISEntity_BPBase`、`DISEntity_ExampleSending`、`DISGameState`。它们的职责应转成 C++ Actor/Component/Subsystem。
- 不引入 `LowEntryExtStdLib`，除非后续发现某个插件强依赖；当前 C++ 路线不需要。
- 不把参考项目的 UI 资产作为主实现。当前项目已用 Slate/C++，应继续统一。
- 不依赖参考项目的内容资产路径，例如 `/Game/Actors/DISEntities/...`，因为当前项目未包含这些蓝图实体。
- 不把 `DISForUnrealExample-ue5` 的重复配置段全部复制。参考项目同时存在旧的 `UEOpenDIS.UEOpenDISRuntimeSettings` 和新的 `DISRuntime.DISRuntimeSettings`，当前项目只应保留实际插件使用的配置段。

## 深度挖掘后的细节难点

### 参考项目自身的可信度风险

参考项目不能简单视为“可直接运行的权威实现”，当前检出的工程存在多处版本和依赖矛盾：

- README 写的是 Unreal Engine `5.4`，但 `GRILLDISExample.uproject` 的 `EngineAssociation` 是 `5.7`。
- `.gitmodules` 声明了 `Plugins/DISPluginForUnreal` 子模块，但当前工程目录下没有该插件源码。
- README 强调应使用子模块版 GRILL DIS，不要用 Marketplace 版；但 `.uproject` 实际启用的是 `GRILLDISForUnreal` Marketplace 插件名。
- 工程本地有 `CesiumForUnreal`、`LowEntryExtStdLib`、`JSBSimFlightDynamicsModel`，但 Cesium/LowEntry 插件描述仍标注 UE `5.4.0`。
- 项目 `GRILLDISExample.Build.cs` 设置 `CppStandard = CppStandardVersion.Cpp17`，UE 5.7 下需要改为允许的标准，否则会遇到构建限制。
- `JSBSimFlightDynamicsModel` 有本地源码和 Win64 第三方库，但没有在 `.uproject` 插件列表里启用；若要迁移 Aircraft 角色，需要单独确认启用、编译和 DLL staging。

迁移前必须先确认目标机实际加载的是哪个 GRILL DIS 插件版本，以及插件模块名到底是 `DISRuntime`、`UEOpenDIS` 还是其他名称。当前项目已经依赖 `DISRuntime`，因此文档和代码应以当前项目实际可编译的模块为准，不要从参考项目的重复配置中猜测。

### 配置重复与默认值陷阱

参考项目的 `DefaultGame.ini` 同时存在：

- `[/Script/UEOpenDIS.UEOpenDISRuntimeSettings]`
- `[/Script/DISRuntime.DISRuntimeSettings]`

两段内容高度重复。迁移时如果把两段都复制到当前项目，会造成“看起来配置了映射，但运行时读取了另一个 Settings 类”的隐性错误。当前项目应只保留当前 GRILL 插件实际读取的命名空间，并在启动时打印最终生效的 Exercise ID、Site ID、Application ID、ReceiveAddress、ReceivePort、映射数量。

默认值也不一致：参考项目和当前项目配置里 `AutoReceivePort` 常见为 `3000`，当前 C++ `ACesiumDISDemoManager` 默认端口是 `3001`；参考配置里 `ExerciseID=0`，当前 C++ 默认 `ExerciseID=1`。这些差异会直接导致“Wireshark 能看到包，但游戏没有实体”。

建议迁移后固定一套默认值：

- `ReceiveAddress=0.0.0.0`
- `ReceivePort=3001`
- `ExerciseID=1`
- `AutoConnectReceive=False`，由当前项目的 C++ Manager/Subsystem 控制 socket 启停
- `SiteID`、`ApplicationID` 用于发送端和过滤时再启用，不要先混入接收显示主线

### 蓝图逻辑不可静态查看

参考项目真正的接收、发送、UI 和角色逻辑主要在 `.uasset` 蓝图中，静态文件只能看到资源名和配置，不能看到蓝图节点实现。尤其需要在编辑器里人工审计：

- `Content/GameModeBPs/DISGameState.uasset`：socket 连接、断开、错误状态、自动连接逻辑。
- `Content/GameModeBPs/DISGameMode.uasset` 和 `DISPlayerController.uasset`：角色选择、输入模式、菜单切换。
- `Content/Actors/DISEntities/DISEntity_BPBase.uasset`：DIS Interface 实现、DIS Receive Component、标签、图标、轨迹、生命周期事件。
- `Content/Actors/DISEntities/*_DISSender.uasset`：本机实体如何生成和发送 PDU。
- `Content/Widgets/DISOptionsWidgets/*`、`Content/Widgets/DISInfoWidgets/*`、`Content/Widgets/CameraWidgets/*`：UI 状态如何驱动网络、可视化和相机模式。

因此迁移不能只看 `DefaultGame.ini`。正确做法是把蓝图职责拆成 C++ 组件清单，再逐项重写；如果某个蓝图节点来自 GRILL 插件，应优先找对应 C++ API，而不是模拟节点行为。

### 实体映射覆盖不完整

参考项目 Content 下存在很多实体资源，但默认 `DISClassMappings` 只覆盖一部分。已映射的主要包括 A10、AH64、C130、C17、F15、F16、F18、MiG29、MQ9、SU33、M1973、SA6、Soldier 和一批导弹；但 Content 中还能看到 AWACS、F22、SU27、Tu95、Stryker、M2Bradley、SA2、SNR75、SS1Scud、Ural375、ZIL157、Soldier_Parachute 等资源。

这意味着“本地有模型”不等于“收到 PDU 会生成该模型”。当前项目迁移时要把实体资产分成三类：

1. 已有本地资源且已有 EntityType 映射。
2. 已有本地资源但缺 EntityType 映射。
3. 有 EntityType 需求但当前项目没有资源，只能 fallback。

建议新增一个 C++ 校验工具，在启动时扫描 `UCesiumDISEntityVisualSettings`：输出映射数量、重复 EntityType、空 Mesh/GLB、无法加载的软引用，以及未命中时的 fallback 策略。

### 发送端资源命名与 README 不一致

README 提到 `DISEntity_ExampleSending`，但当前资源命名更像是：

- `Stryker_DISSender.uasset`
- `F16_DISSender.uasset`
- `AH64_StaticDISSender.uasset`

这说明 README 可能滞后于内容资产。发送端迁移不要按 README 名称找一个“标准发送蓝图”，而应在编辑器中打开实际 sender 资源，确认它们如何读取本机 Transform、速度、姿态、EntityID、ExerciseID、SiteID、ApplicationID，以及发送频率。

### 输入、角色和相机模式是隐藏工作量

参考项目的角色不仅是 UI 按钮，背后还有输入映射和不同 Pawn/Actor 行为：

- Viewer：自由观察，不发送 PDU。
- Tank：地面载具，发送 PDU。
- Aircraft：飞行器，可能依赖 JSBSim，并要求较高帧率。

`DefaultInput.ini` 中存在 `ChangeVisuals`、`FreeView`、`NextDirectView`、`SwitchCamera`、`OpenReturnToMenu`、`ThrottleIncrease`、`PitchIncrease`、`RollIncrease`、`YawIncrease` 等映射。当前项目如果只迁移 UI 文本，不迁移输入状态机，会出现按钮、快捷键和相机行为不一致。

建议当前项目把输入和相机模式单独建模：`ECesiumDISUserRole`、`ECesiumDISEntityViewMode`、`UCesiumDISCameraRigComponent`、`UCesiumDISInputRouterComponent`。不要继续让 `ACesiumDISDemoManager` 直接处理全部鼠标、键盘、Slate 和 ViewTarget 状态。

### 固定帧率和 JSBSim 不是普通配置

参考项目 `DefaultEngine.ini` 全局启用了 `bUseFixedFrameRate=True` 和 `FixedFrameRate=120`。README 只说明 F-16 在 120 FPS 下表现更好，但配置实际上影响整个项目。

迁移时要明确：

- 接收显示链路不应要求 120 FPS。
- 航位推算和插值要基于 DeltaTime，不依赖固定帧率。
- 如果 Aircraft/JSBSim 需要 120 FPS，应只在飞行器仿真组件里处理固定步长或子步进，不要强制整个 Cesium 场景固定帧率。
- JSBSim 当前第三方构建逻辑偏 Win64，跨平台前要检查 `JSBSim.lib`、`JSBSim.dll` 和 RuntimeDependencies。

### 碰撞通道与 Cesium Terrain

参考项目定义了自定义碰撞通道 `DISEntity` 和 `CesiumTerrain`，还重写了大量默认 Collision Profiles。这个细节不影响“收到 PDU 并显示模型”的第一步，但会影响：

- 地面实体贴地或地形检测。
- 鼠标点选实体。
- 摄像机碰撞。
- 轨迹、图标、标签是否参与 Trace。

当前项目迁移可视化和地面载具前，应先决定是否复制这些通道，或用当前项目自己的 Trace Channel。不要整段复制参考项目 CollisionProfile，因为它会覆盖引擎默认配置，容易引入不可预期的碰撞行为。

### Cesium 坐标与可视化的坑

参考项目已经提醒 Ribbon Trails 在 Cesium 原点重定位时会有问题。当前项目还需要额外注意：

- DIS ECEF 单位应按米处理，不能混用 Unreal 厘米世界坐标。
- 姿态转换要确认 DIS yaw/pitch/roll 与 Cesium East-South-Up、Unreal 坐标轴、左右手系的关系。
- `Pdu.EcefLocation` 为零时通常是地心，不应显示为有效实体。
- 轨迹历史应保存 ECEF 或经纬高，不应只保存当前帧 Unreal 世界坐标。
- Label/Icon 距离计算应明确基于 Cesium globe anchor 还是相机世界坐标。
- Origin Rebasing 后，任何缓存的世界坐标都可能失效。

当前 `FCesiumDISStateConverter` 已有 ECEF 有效性和跳变检测，但还缺姿态转换、原点重定位、轨迹坐标和高度/距离显示的专项测试。

### 当前项目实现与目标设计的差距

当前项目已经有 C++ 主线，但和完整迁移目标仍有这些差距：

- `ACesiumDISEntityActor` 没有实例化或绑定 `UDISReceiveComponent`。
- `DeadReckoningSmoothed` 当前只是 `UDeadReckoning_BPFL::DeadReckoning` 加跳变拒绝，并没有 GRILL Receive Component 的平滑或项目自定义插值。
- `RuntimeGlbPath` 已声明但未使用，当前只应用 `StaticMesh`、`Scale`、`LabelOffset`。
- `DISClassMappings` 当前不是实体生成依据；`ResolveVisualProfile` 仍主要依赖 Actor 上配置的 `VisualProfiles`。
- Slate 面板直接切换全局 `GameAndUI` / `GameOnly` 输入模式，后续和 Cesium 右键视角、实体 Orbit、菜单 Modal 可能冲突。
- `UDPSocketReceiver`、`DISPduParser`、`DISTypes` 是空占位，容易误导后续开发去走自研协议栈。

这些都应作为迁移任务，而不是假设当前项目已经具备。

### 建议补充的测试清单

当前测试只覆盖 ECEF 有效性、跳变检测和 HUD 格式。继续迁移前建议新增：

- Settings 默认值测试：C++ 默认值与 `DefaultGame.ini` 生效值一致。
- EntityType 映射测试：精确匹配、未命中 fallback、重复映射检测。
- `FCesiumDISVisualProfile::Matches` 测试：通配 Marking、默认 EntityType、完整 EntityType 匹配。
- `ResolveVisualProfile` 测试：配置优先级、软引用为空、GLB 未实现时的 fallback。
- Movement Mode 测试：`RawPDU`、`DeadReckoning`、`DeadReckoningSmoothed` 行为差异必须可验证。
- Remove Entity 测试：确认使用正确的 EntityID key 删除实体。
- 相机状态测试：选中实体销毁后回到自由视角，输入模式恢复。
- Cesium 坐标测试：姿态符号、非有限 orientation、ECEF 零点、轨迹点重算。

## 推荐 C++ 目标架构

### 运行时模块划分

| 模块/类 | 类型 | 职责 |
| --- | --- | --- |
| `UCesiumDISNetworkSubsystem` | `UGameInstanceSubsystem` | 管理接收/发送 UDP socket，统一打开、关闭、重连、错误状态 |
| `UCesiumDISPduRouter` | `UObject` 或 Subsystem 内部成员 | 订阅 GRILL `UPDUProcessor` 事件，按 Exercise/Site/Application 过滤并广播项目事件 |
| `ACesiumDISDemoManager` | `AActor` | 演示入口、UI 入口、实体注册表、选中实体，不再直接承担全部网络细节 |
| `ACesiumDISEntityActor` | `AActor` | 远端实体显示、Cesium 锚定、模型、标签、相机挂点 |
| `UCesiumDISReceiveComponent` | `UActorComponent` | 单实体接收状态、航位推算、PDU 应用，可替代当前 Actor 内的状态代码 |
| `UCesiumDISSenderComponent` | `UActorComponent` | 本地实体发送 Entity State PDU |
| `UCesiumDISEntityVisualSettings` | `UDeveloperSettings` | EntityType/Marking 到 Mesh/GLB/颜色/缩放/标签配置 |
| `UCesiumDISWorldSettings` | `UDeveloperSettings` | Cesium Ion/TMS 配置 |
| `UCesiumDISCameraRigComponent` | `UActorComponent` | Direct/LocalOrbit/WorldOrbit/FreeFlying 视角切换 |

### 数据流

```text
UDP Socket
  -> GRILL UUDPSubsystem
  -> GRILL UPDUProcessor
  -> UCesiumDISPduRouter
  -> ACesiumDISDemoManager entity registry
  -> ACesiumDISEntityActor / UCesiumDISReceiveComponent
  -> FCesiumDISStateConverter
  -> UCesiumGlobeAnchorComponent
  -> Mesh / Label / Trail / Camera
```

### 为什么用 Subsystem

当前 `ACesiumDISDemoManager` 已经超过 1000 行，包含网络、PDU 路由、实体生命周期、Slate UI、相机控制。继续往里面迁移参考项目功能会快速变成难维护的 God Actor。

把网络和配置迁到 `UGameInstanceSubsystem` 的好处：

- 生命周期清晰，跨关卡更稳定。
- UI/Actor 可以只订阅状态，不负责底层 socket。
- 后续发送端、本机实体和自动连接更容易复用。
- 更适合做自动化测试。

## 分阶段迁移计划

### 第一阶段：配置与网络统一

目标：把参考项目的网络配置能力迁入当前 C++ 项目。

建议任务：

1. 新增 `FCesiumDISNetworkSettings`、`FCesiumDISSendSettings`。
2. 新增 `UCesiumDISSettings : UDeveloperSettings`，读取 `DefaultGame.ini` / Project Settings。
3. 统一端口默认值。当前项目 C++ 默认接收端口是 `3001`，`Config/DefaultGame.ini` 中 GRILL `AutoReceivePort` 是 `3000`，需要明确选择一个。
4. 将 `ACesiumDISDemoManager::StartListening` 的 socket 逻辑迁到 `UCesiumDISNetworkSubsystem`。
5. 保持现有 Slate 面板，但改为读写 Settings/Subsystem。
6. 为端口、Exercise ID、地址解析添加自动化测试。

验收标准：

- 不打开蓝图也能通过 C++ 配置启动监听。
- UI 修改网络参数后能重启 socket。
- 默认端口无冲突。
- 接收错误能反馈到状态面板。

### 第二阶段：实体映射与视觉配置

目标：把参考项目 `DISClassMappings` 的思想转为当前项目可用的 C++ Visual Mapping。

建议任务：

1. 新增 `FCesiumDISEntityTypeVisualMapping`。
2. 新增 `UCesiumDISEntityVisualSettings`。
3. 修改 `ResolveVisualProfile`，优先按完整 `FEntityType` 匹配，再按 Marking，最后回退默认 Cone。
4. 实现 `RuntimeGlbPath` 的策略：要么明确暂不支持并从配置中移除，要么接入运行时加载器。
5. 将现有 Content 中飞机/车辆静态网格配置成 C++ 可读映射。

验收标准：

- 不同 DIS EntityType 能显示不同 Mesh/缩放/标签位置。
- 未匹配实体仍使用 fallback，并在状态或日志中提示。
- 映射解析有自动化测试。

### 第三阶段：实体查看器升级

目标：实现参考项目实体查看器的 C++ 等价能力。

建议任务：

1. 新增 `ECesiumDISEntityViewMode`。
2. 将当前“锁定单位/自由视角/聚焦单位”整理成明确状态机。
3. 在 `ACesiumDISEntityActor` 或 `UCesiumDISCameraRigComponent` 中实现 Direct、LocalOrbit、WorldOrbit。
4. 实体列表支持点击选择、双击直达视角。如果继续用 Slate，需要实现可点击行；如果改 UMG，也必须用 C++ Widget 类驱动。
5. 面板增加距离、海拔、经纬度显示。

验收标准：

- 四种视角行为与参考项目 README 描述一致。
- 视角切换不会破坏玩家输入模式。
- 选中实体销毁时能自动回退自由视角。

### 第四阶段：可视化增强

目标：迁移标签、图标、轨迹等体验功能。

建议任务：

1. 标签增加距离、高度、速度，可按距离缩放或隐藏。
2. 新增远距离 Icon/Billboard。
3. 新增 Trail 组件，轨迹历史保存 ECEF 点。
4. 处理 Cesium 原点重定位：每次绘制时从 ECEF 重算世界坐标。
5. 增加 UI 开关：Labels、Icons、Trails。

验收标准：

- Cesium Origin Rebasing 下轨迹不漂移或至少可控降级。
- 可视化开关无需重启监听。
- 大量实体时有数量上限或性能保护。

### 第五阶段：发送端与本机角色

目标：补齐参考项目 Tank/Aircraft 发送 DIS 包的能力。

建议任务：

1. 新增 `UCesiumDISSenderComponent`。
2. 支持按固定频率发送 Entity State PDU。
3. 本机 Actor 从 Cesium/Unreal Transform 生成 DIS ECEF、速度、姿态。
4. 新增 send socket 配置和发送连接类型。
5. 如需要 Aircraft，再单独评估 JSBSim，不把它作为基础 DIS 接收链路依赖。

验收标准：

- Wireshark 能看到合法 Entity State PDU。
- 另一个 DIS 接收端能显示本机实体。
- 发送和接收 socket 生命周期互不影响。

## 当前项目需要先修正/澄清的问题

1. 默认端口不一致：`ACesiumDISDemoManager` 默认 `UDPPort = 3001`，`DefaultGame.ini` 中 `AutoReceivePort = 3000`。建议统一为 `3001`，因为参考项目发送端默认也使用 `3001`。
2. `ExerciseID` 默认不一致：当前 C++ 默认 `1`，配置默认 `0`。需要统一，避免收不到 PDU。
3. `UDPSocketReceiver`、`DISPduParser`、`DISTypes` 看起来是空/占位的自研解析路径。既然当前依赖 GRILL DIS，应删除、标注废弃或移到实验目录，避免后续误用。
4. `ADISVisualizationManager`、`ADISSmoothEntityActor` 是旧原型，应保留兼容但不再作为新迁移目标。
5. `FCesiumDISVisualProfile::Matches` 通过 `ToString()` 判断默认 `FEntityType`，后续做大量映射时建议改为显式比较函数，避免字符串比较成本和不确定性。
6. 当前 `DeadReckoningSmoothed` 名称存在，但实际 `ACesiumDISEntityActor` 中只有 GRILL DeadReckoning 调用和跳变保护，没有额外插值平滑。若要保留该名称，应补充平滑逻辑或改名。

## 文件级迁移参考

| 参考项目位置 | 当前项目落点 | 迁移方式 |
| --- | --- | --- |
| `README.md` 网络选项说明 | `UCesiumDISSettings`、`UCesiumDISNetworkSubsystem`、Slate 选项面板 | 用 C++ 配置和 Subsystem 重写 |
| `README.md` 实体查看器说明 | `ECesiumDISEntityViewMode`、`UCesiumDISCameraRigComponent` | 用 C++ 相机状态机实现 |
| `Config/DefaultGame.ini` 的 `DISClassMappings` | `UCesiumDISEntityVisualSettings`、`FCesiumDISVisualProfile` | 转成实体视觉映射，不依赖蓝图类路径 |
| `Content/GameModeBPs/DISGameState.uasset` | `UCesiumDISNetworkSubsystem` | 用 C++ 管理 socket 生命周期 |
| `Content/Actors/DISEntities/DISEntity_BPBase` | `ACesiumDISEntityActor`、`UCesiumDISReceiveComponent` | 用 C++ 接收组件和实体 Actor 重写 |
| `Content/Actors/DISEntities/DISEntity_ExampleSending` | `UCesiumDISSenderComponent`、本机 Pawn | 用 C++ 发送组件重写 |
| `Custom_BPFL` | `UCesiumDISWorldSettings`、`UCesiumDISWorldBootstrapSubsystem` | 只借鉴配置驱动 Cesium 数据源的思想 |

## 建议优先级

| 优先级 | 工作项 | 原因 |
| --- | --- | --- |
| P0 | 统一端口/ExerciseID 默认值 | 直接影响是否能收到 PDU |
| P0 | 抽出网络 Subsystem | 后续所有接收/发送/重连都依赖它 |
| P1 | 配置化实体视觉映射 | 当前只能粗略 fallback，无法体现参考项目多实体价值 |
| P1 | 完整实体查看器视角模式 | 用户体验提升明显，且当前已有基础 |
| P2 | 标签/图标/轨迹 | 增强可视化，但需注意 Cesium 性能和原点重定位 |
| P2 | 发送端组件 | 需要明确是否要做本机 Tank/Aircraft 仿真 |
| P3 | JSBSim/车辆角色 | 复杂度较高，不应阻塞 DIS 接收显示主线 |

## 最小可落地下一步

如果只做一个最小闭环，建议按以下顺序实现：

1. 新增 `UCesiumDISSettings`，统一 `ReceiveAddress=0.0.0.0`、`ReceivePort=3001`、`ExerciseID=1`。
2. 修改 `ACesiumDISDemoManager` 从 settings 初始化默认值。
3. 把 `StartListening` / `StopListening` 迁入 `UCesiumDISNetworkSubsystem`，Manager 只调用 Subsystem。
4. 新增 `UCesiumDISEntityVisualSettings`，让 `ResolveVisualProfile` 读取 C++ 映射。
5. 为 Settings 默认值、VisualProfile 匹配和 PDU 过滤添加自动化测试。

完成这一步后，当前项目就具备了继续吸收参考项目功能的 C++ 基座，同时避免引入蓝图依赖和示例工程路径耦合。
