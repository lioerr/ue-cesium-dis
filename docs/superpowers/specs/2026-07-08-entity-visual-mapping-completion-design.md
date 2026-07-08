# 实体视觉映射补全设计（第二阶段）

## 背景

当前项目 `cesium_dis_open` 已完成迁移指南第一阶段（配置与网络统一）的大部分工作，第二阶段（实体映射与视觉配置）也已初步搭建，但存在以下关键缺口：

1. **SkeletalMesh 不支持** — 项目 Content 下大多数飞机和地面单位资产是 SkeletalMesh（如 `SK_SU_33_D_Flanker`、`sk_Jet`），但映射结构只支持 `TSoftObjectPtr<UStaticMesh>`，导致默认目录中的映射实际会加载失败。
2. **ActorClass 字段未使用** — `FCesiumDISEntityTypeVisualMapping::ActorClass` 已声明但 `FindOrSpawnEntity` 不读取它，且默认目录中引用的蓝图路径在当前项目不存在。
3. **RuntimeGlbPath 未实现** — 字段声明存在但无运行时加载逻辑，引入了死代码。
4. **默认目录覆盖不完整** — 只有 5 条映射，且其中 2 条引用不存在的蓝图路径。
5. **DefaultGame.ini 中 EntityTypeMappings 为空** — 完全依赖硬编码默认目录。

## 目标

补全第二阶段实体视觉映射，使不同 DIS EntityType 能正确显示对应的 StaticMesh 或 SkeletalMesh 模型。

## 设计决策

### 决策 1：移除 ActorClass 和 RuntimeGlbPath

**理由**：
- 当前 `ACesiumDISEntityActor` 已通过 `ApplyVisualProfile()` 泛化处理不同 Mesh/Scale/LabelOffset，大多数实体类型不需要不同 Actor 子类。
- 项目未引入 glTF 运行时加载库，保留未实现的字段只会制造死代码和混淆。
- 符合 YAGNI 原则 — 在实际需要不同 C++ 行为之前（如第五阶段飞行器仿真），不引入子类机制。

### 决策 2：同时支持 StaticMesh 和 SkeletalMesh

**理由**：
- 项目 Content 下约 80% 的飞机/地面单位资产是 SkeletalMesh，只支持 StaticMesh 将导致大部分模型无法使用。
- SkeletalMesh 可以不播放动画（用 T-pose 显示），但仍需要 `USkeletalMeshComponent` 来加载和渲染。
- 采用双组件方案：在 Actor 中同时挂载 `UStaticMeshComponent` 和 `USkeletalMeshComponent`，根据映射类型激活对应组件。

### 决策 3：默认目录硬编码已知映射，ini 中不填 EntityTypeMappings

**理由**：
- 默认目录通过 `MakeDefaultMappings()` 硬编码，覆盖已知 EntityType 的核心资产。
- 如果用户需要覆盖或扩展，可通过 Project Settings → Cesium DIS Entity Visuals 面板添加 `EntityTypeMappings`，这些会优先于默认目录被解析。
- `bUseDefaultEntityCatalog=True` 保持不变。

## 变更详情

### 1. 映射结构变更

#### `FCesiumDISEntityTypeVisualMapping`（`CesiumDISEntityVisualSettings.h`）

**移除字段**：
- `TSoftClassPtr<ACesiumDISEntityActor> ActorClass`
- `FString RuntimeGlbPath`

**新增字段**：
- `TSoftObjectPtr<USkeletalMesh> SkeletalMesh`

**保留不变**：
- `FEntityType EntityType` — 主键
- `TSoftObjectPtr<UStaticMesh> StaticMesh` — 静态网格软引用
- `float Scale = 1.0f` — 缩放
- `FVector LabelOffset = FVector(0.0, 0.0, 220.0)` — 标签偏移

变更后结构：

```cpp
USTRUCT(BlueprintType)
struct FCesiumDISEntityTypeVisualMapping
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
    FEntityType EntityType;

    UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
    TSoftObjectPtr<UStaticMesh> StaticMesh;

    UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
    TSoftObjectPtr<USkeletalMesh> SkeletalMesh;

    UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ClampMin = "0.001"))
    float Scale = 1.0f;

    UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
    FVector LabelOffset = FVector(0.0, 0.0, 220.0);
};
```

#### `FCesiumDISVisualProfile`（`CesiumDISVisualProfile.h`）

同步变更：
- 移除 `FString RuntimeGlbPath` 字段
- 新增 `TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr` 字段
- `Matches()` 逻辑不变

#### `UCesiumDISEntityVisualSettings::ResolveFromMappings`（`CesiumDISEntityVisualSettings.cpp`）

匹配到映射后，同时加载 StaticMesh 和 SkeletalMesh 到 Profile：

```cpp
OutProfile.StaticMesh = Mapping.StaticMesh.LoadSynchronous();
OutProfile.SkeletalMesh = Mapping.SkeletalMesh.LoadSynchronous();
```

#### `ValidateMappings`（`CesiumDISEntityVisualSettings.cpp`）

校验逻辑更新：
- 移除 ActorClass 校验
- 移除 RuntimeGlbPath 空检查
- 新增 SkeletalMesh 软引用可解析性检查
- "无任何 mesh" 的判定条件改为 `StaticMesh.IsNull() && SkeletalMesh.IsNull()`

### 2. Entity Actor 变更

#### `ACesiumDISEntityActor`（`CesiumDISEntityActor.h` / `.cpp`）

**新增组件**：
- `UProperty(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<USkeletalMeshComponent> SkeletalMesh`

**构造函数变更**：
- 创建 `SkeletalMesh` 组件，挂载到 `Root`
- 初始状态：`Mesh` 可见、`SkeletalMesh` 隐藏

**`ApplyVisualProfile()` 变更**：

根据 VisualProfile 中哪个 mesh 非空来激活对应组件：

```cpp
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
        // Fallback: 使用引擎 Cone
        if (Mesh) Mesh->SetVisibility(true);
        if (SkeletalMesh) SkeletalMesh->SetVisibility(false);
        bUsingFallbackVisual = true;
    }

    // Scale 和 LabelOffset 对两个组件都应用
    if (Mesh) Mesh->SetRelativeScale3D(FVector(VisualProfile.Scale));
    if (SkeletalMesh) SkeletalMesh->SetRelativeScale3D(FVector(VisualProfile.Scale));
    if (Label) Label->SetRelativeLocation(VisualProfile.LabelOffset);
}
```

**不变的部分**：
- `Tick()` — 航位推算和状态应用逻辑不变
- `ApplyStateToCesium()` — GlobeAnchor 定位逻辑不变
- `UpdateLabel()` — 标签逻辑不变
- `ApplyCameraViewMode()` — 相机逻辑不变（相机挂在 Root 上，不依赖 Mesh 类型）
- `SetVisualizationOptions()` — 可视化开关不变

### 3. 默认目录填充

#### `FCesiumDISEntityCatalog`（`CesiumDISEntityCatalog.h` / `.cpp`）

**移除**：
- `MakeActorMapping` 函数

**新增**：
- `MakeSkeletalMeshMapping` 函数

**`MakeDefaultMappings()` 返回的映射**（12 条，替代原有 5 条）：

| 实体 | EntityType (Kind,Domain,Country,Cat,Sub,Spec,Extra) | Mesh 类型 | 资产路径 | Scale | LabelOffset Z |
| --- | --- | --- | --- | --- | --- |
| A-10 | (1,2,225,2,4,0,0) | Skeletal | `/Game/Aircrafts/A10/Meshes/Warthog.Warthog` | 1.0 | 420 |
| AH-64 | (1,2,225,20,1,4,0) | Skeletal | `/Game/Aircrafts/AH64/SK_West_Heli_AH64D.SK_West_Heli_AH64D` | 1.0 | 420 |
| C-130 | (1,2,225,4,1,0,0) | Static | `/Game/Aircrafts/C130/Meshes/SM_DFA_Models_Gunship1.SM_DFA_Models_Gunship1` | 1.0 | 420 |
| C-17 | (1,2,225,4,9,0,0) | Static | `/Game/Aircrafts/C17/C-17.C-17` | 1.0 | 420 |
| F-15C | (1,2,225,1,5,0,0) | Skeletal | `/Game/Aircrafts/F15C/Meshes/sk_F15c.sk_F15c` | 1.0 | 420 |
| F-16 | (1,2,225,1,3,0,0) | Skeletal | `/Game/Aircrafts/F16/meshes/sk_Jet.sk_Jet` | 1.0 | 420 |
| F/A-18 | (1,2,225,1,9,3,0) | Skeletal | `/Game/Aircrafts/F18/SK_West_Fighter_F18C.SK_West_Fighter_F18C` | 1.0 | 420 |
| MiG-29 | (1,2,222,1,2,0,0) | Skeletal | `/Game/Aircrafts/Mig29/meshes/sk_Jet.sk_Jet` | 1.0 | 420 |
| MQ-9 | (1,2,225,50,34,0,0) | Skeletal | `/Game/Aircrafts/MQ9/SkeletalMeshes/MQ9.MQ9` | 1.0 | 420 |
| Su-33 | (1,2,222,1,20,0,0) | Skeletal | `/Game/Aircrafts/SU33/Meshes/SK_SU_33_D_Flanker.SK_SU_33_D_Flanker` | 1.0 | 420 |
| SA-6 | (1,1,222,28,6,2,0) | Static | `/Game/GroundUnits/SA-6/SA-6.SA-6` | 1.0 | 300 |
| M-1973 | (3,1,225,4,0,0,0) | Skeletal | `/Game/GroundUnits/M-1973/Meshes/SK_East_SPG_2S3Akatsia.SK_East_SPG_2S3Akatsia` | 1.0 | 300 |

**移除的映射**：
- Soldier `(3,1,222,19,0,0,0)` — 引用不存在的蓝图路径，当前项目无对应资产

**未纳入默认目录的资产**（需手动查找 DIS EntityType 后通过 Project Settings 添加）：

| 资产 | 类型 | 备注 |
| --- | --- | --- |
| F22 (`F22.uasset`) | 待确认 | F-22 Raptor |
| AWACS (`AWACS_Body.uasset`) | 待确认 | E-3 Sentry |
| Su-30 (`SK_East_Fighter_Su30`) | Skeletal | Su-30 Flanker |
| Tu-95 (`SK_East_Bomber_Tu95`) | Skeletal | Tu-95 Bear |
| SA-2 (`SA-2.uasset`) | 待确认 | SA-2 Guideline |
| SCUD (`SCUD.uasset`) | 待确认 | SCUD 导弹 |
| SNR-75 (`SNR-75.uasset`) | 待确认 | SNR-75 雷达 |
| Stryker (`SK_West_APC_Stryker`) | Skeletal | 西方装甲运兵车 |
| M2A3 Bradley (`SK_West_IFV_M2A3Bradley`) | Skeletal | 西方步兵战车 |
| M923 Truck (`SK_West_Truck_M923`) | Skeletal | 西方卡车 |
| MLRS Smerch (`SK_East_MLRS_Smerch`) | Skeletal | 东方多管火箭炮 |

这些资产在 `DefaultGame.ini` 的 `DISClassMappings` 中没有对应条目，实现阶段需要查找 DIS 标准枚举值后补充。如果找不到标准值，不强行映射，让实体使用 fallback Cone。

### 4. 配置文件变更

#### `DefaultGame.ini`

**`[/Script/DISRuntime.DISRuntimeSettings]` 段**：保留不动。此段的 `DISClassMappings` 是 GRILL DIS 插件的配置，当前项目的 `ResolveMappedClassName` 仍用它做实体类型到友好名称的文本映射。它不再用于实体生成决策。

**`[/Script/cesium_dis.CesiumDISEntityVisualSettings]` 段**：保持 `bUseDefaultEntityCatalog=True`，不填 `EntityTypeMappings`。

**`[/Script/cesium_dis.CesiumDISSettings]` 段**：保持不变。

### 5. DemoManager 变更

#### `ResolveVisualProfile` — 无需修改

现有逻辑已正确：
1. 先查 `UCesiumDISEntityVisualSettings::ResolveVisualProfile`（C++ 映射 + 默认目录）
2. 再查 Actor 上的 `VisualProfiles`
3. 最后 fallback 默认 Cone

#### `FindOrSpawnEntity` — 无需修改

统一使用 `ACesiumDISEntityActor::StaticClass()`（或 Actor 上配置的 `EntityActorClass`）。

#### `EntityActorClass` 属性 — 保留

允许用户在编辑器中指定自定义子类（未来扩展点），但映射中不再包含此字段。

### 6. Build.cs 变更

无需修改。`ProceduralMeshComponent` 已在依赖列表中，`SkeletalMesh` 类型来自引擎核心模块，无需额外依赖。

## 测试计划

### 需要修改的现有测试

#### `CesiumDISEntityVisualSettingsTests.cpp`

- 移除 ActorClass 相关测试用例
- 移除 RuntimeGlbPath 相关测试用例
- 新增 SkeletalMesh 映射解析测试：
  - 映射中只有 SkeletalMesh 时，`ResolveFromMappings` 应返回 true，Profile 中 `SkeletalMesh` 非空
  - 映射中同时有 StaticMesh 和 SkeletalMesh 时，两者都应加载到 Profile
- `ValidateMappings` 测试更新：
  - "无任何 mesh" 的判定改为 `StaticMesh.IsNull() && SkeletalMesh.IsNull()`
  - 新增 SkeletalMesh 软引用不可解析时的警告测试

#### `CesiumDISEntityCatalogTests.cpp`

- 移除 `MakeActorMapping` 相关测试
- 新增 `MakeSkeletalMeshMapping` 测试
- 验证 `MakeDefaultMappings()` 返回的映射数量为 12
- 验证每条映射的 EntityType 不为全零
- 验证每条映射至少有 StaticMesh 或 SkeletalMesh 非空
- 验证无重复 EntityType

### 需要新增的测试

#### `FCesiumDISVisualProfile::Matches` 补充测试

- 通配 Marking + 默认 EntityType → 匹配任意 PDU
- 特定 Marking + 特定 EntityType → 精确匹配
- 特定 Marking + 默认 EntityType → 只匹配 Marking

## 不在本次范围内的内容

- 旧代码移除（`ADISVisualizationManager`、`ADISSmoothEntityActor`、`UCesiumDISStatusWidget`）— 标注为已知技术债
- 未知 EntityType 资产的手动查找 — 实现阶段补充
- 第三阶段（查看器升级）、第四阶段（可视化增强）、第五阶段（发送端）的工作
- 端到端 PDU→实体生成→Mesh 显示测试（需要完整 World + GRILL DIS 运行时）
- 性能测试（大量实体时的帧率影响）

## 验收标准

1. 不同 DIS EntityType 的 PDU 能显示对应的 StaticMesh 或 SkeletalMesh 模型
2. 未匹配 EntityType 的实体仍使用 fallback Cone，并在日志中提示
3. 默认目录包含 12 条有效映射，无引用不存在资产的条目
4. `ActorClass` 和 `RuntimeGlbPath` 字段从映射结构中完全移除
5. `ValidateMappings` 能正确检测 SkeletalMesh 软引用问题
6. 所有现有测试通过，新增测试覆盖 SkeletalMesh 解析和组件切换逻辑
