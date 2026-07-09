# DIS 实体域级子类架构设计

**日期**: 2026-07-09  
**状态**: 已批准

## 背景

当前所有 DIS 实体共用 `ACesiumDISEntityActor` 一个类，通过 `FCesiumDISVisualProfile` 做 mesh 映射。随着项目扩展，需要根据 DIS 协议的 Domain 字段区分空/陆/海单位，并为不同域添加特有效果组件（战斗机尾焰、坦克尘埃等）。

### 现有架构

- `ACesiumDISEntityActor`：单体类，包含 mesh、label、trail、camera、selection indicator
- `FCesiumDISVisualProfile`：mesh/scale/offset/force-color 配置
- `FCesiumDISEntityTypeVisualMapping`：DIS EntityType → VisualProfile 映射条目
- `UCesiumDISEntityVisualSettings`：开发设置，管理映射表
- `FCesiumDISEntityCatalog`：默认映射表（硬编码的 12 条 aircraft/ground 映射）
- `ACesiumDISDemoManager::FindOrSpawnEntity`：始终 spawn `ACesiumDISEntityActor`

### DIS 协议 Domain 定义

- Domain 1 = Land（陆地）
- Domain 2 = Air（空中）
- Domain 3 = Surface（水面）— 本次不实现，后续扩展

## 设计决策

- **架构**：继承体系，按域拆分子类
- **特效配置**：数据驱动，在 VisualSettings 映射表中配置 Niagara 资源路径
- **特效实现**：全部在子类中，基类不感知特效
- **实现范围**：Air + Land 两个子类，Sea 后续再加

## 架构设计

### 类继承体系

```
ACesiumDISEntityActor (基类, 保留为 fallback)
├── ACesiumDISAirEntity    (Domain=2: 战斗机/直升机/运输机)
└── ACesiumDISLandEntity   (Domain=1: 坦克/车辆/防空)
```

### 新增文件

- `DIS/Entity/CesiumDISAirEntity.h/.cpp`
- `DIS/Entity/CesiumDISLandEntity.h/.cpp`

### 修改文件

| 文件 | 修改内容 |
|------|----------|
| `CesiumDISEntityActor.h` | private 成员提升为 protected；新增 `virtual void TickEffects(float)` |
| `CesiumDISEntityActor.cpp` | Tick 中调用 `TickEffects(DeltaTime)` |
| `CesiumDISVisualProfile.h` | 新增 Niagara 特效资源字段和阈值参数 |
| `CesiumDISEntityVisualSettings.h` | 映射结构体同步新增特效字段 |
| `CesiumDISEntityCatalog.cpp` | 默认映射表补充特效资源配置 |
| `CesiumDISDemoManager.cpp` | `FindOrSpawnEntity` 按 Domain 路由子类 |

## 数据模型

### FCesiumDISVisualProfile 新增字段

```cpp
// Niagara 特效资源 (软引用, 按需加载)
TSoftObjectPtr<UNiagaraSystem> ExhaustFX;     // 尾焰
TSoftObjectPtr<UNiagaraSystem> VaporFX;        // 汽化效果 (高G时蒸汽锥)
TSoftObjectPtr<UNiagaraSystem> DustFX;         // 地面尘埃

// 特效参数
float ExhaustSpeedScale = 1.0f;               // 尾焰速度敏感度倍率
float VaporGThreshold = 7.0f;                 // 汽化触发 G 值阈值
float DustSpeedThreshold = 5.0f;              // 尘埃触发速度阈值 (m/s)
```

### FCesiumDISEntityTypeVisualMapping 同步

映射结构体新增相同字段，编辑器中按 EntityType 配置特效资源。

## 子类实现

### ACesiumDISAirEntity

**自有组件**：
- `UNiagaraComponent* ExhaustComp` — 尾焰，挂在机体后方
- `UNiagaraComponent* VaporComp` — 汽化效果，挂在机体中部

**生命周期**：
- `InitializeFromEntityState`：从 Profile 加载 Niagara 资源，挂载组件
- `Tick` → `TickEffects`：
  - 计算当前速度 → 设置 Niagara 参数 `ExhaustIntensity = Clamp(Speed * ExhaustSpeedScale / MaxRefSpeed, 0.1, 1.0)`
  - 比较帧间速度差 → 计算垂直 G 值 → 超过 `VaporGThreshold` 时激活 VaporComp
  - G 值恢复正常时停止 VaporComp

**G 值计算**：
```
VelocityDelta = CurrentVelocity - PrevVelocity
Acceleration = VelocityDelta / DeltaTime
GForce = Acceleration.Length() / 980.665  (cm/s² → G)
VerticalG = GForce * (Acceleration 归一化 · 实体局部 Z 轴)
```

### ACesiumDISLandEntity

**自有组件**：
- `UNiagaraComponent* DustComp` — 尘埃，挂在机体底部

**生命周期**：
- `InitializeFromEntityState`：从 Profile 加载 Niagara 资源
- `Tick` → `TickEffects`：
  - 计算移动速度 → 超过 `DustSpeedThreshold` 时激活 DustComp
  - 速度低于阈值时淡出（设置 Niagara `DustAlpha` 参数从 1→0）

### 基类 ACesiumDISEntityActor 调整

```cpp
protected:
    // 从 private 提升, 供子类访问
    FString Marking;
    EForceID ForceID;
    FCesiumDISVisualProfile VisualProfile;
    bool bUsingFallbackVisual;
    bool bShowTrails;

    virtual void ApplyVisualProfile();  // 从 private 提升, 允许子类 override
    virtual void TickEffects(float DeltaTime) {}  // 空实现, 子类 override
```

`Tick` 中新增 `TickEffects(DeltaTime)` 调用。

## DemoManager 集成

### FindOrSpawnEntity 路由

```cpp
TSubclassOf<ACesiumDISEntityActor> SpawnClass = EntityActorClass;
if (!SpawnClass.Get())
{
    switch (Pdu.EntityType.Domain)
    {
    case 2:  SpawnClass = ACesiumDISAirEntity::StaticClass();  break;
    case 1:  SpawnClass = ACesiumDISLandEntity::StaticClass(); break;
    default: SpawnClass = ACesiumDISEntityActor::StaticClass(); break;
    }
}
```

- `EntityActorClass` UPROPERTY 优先级最高：若用户指定了自定义类则覆盖
- `ResolveVisualProfile` 逻辑不变，子类通过继承的 `InitializeFromEntityState` 获得 Profile
- 子类在 `InitializeFromEntityState` 中调用 `Super::InitializeFromEntityState` 后自行初始化特效

## 测试策略

### 新增测试

| 测试文件 | 测试内容 |
|----------|----------|
| `CesiumDISAirEntityTests.cpp` | G 值计算逻辑、速度→尾焰强度映射、汽化触发/停止阈值 |
| `CesiumDISLandEntityTests.cpp` | 尘埃激活/淡出阈值、速度检测 |
| `CesiumDISEntityRoutingTests.cpp` | Domain 路由：Domain=2→AirEntity, Domain=1→LandEntity, 其他→基类 |

### 回归保证

- 现有 26 个测试不受影响（基类行为不变）
- `VisualProfile` 新增字段有默认值，现有映射不配置特效时无副作用
- 未映射实体仍使用基类（fallback cone），无特效

## 边界情况

1. **无 Niagara 资源**：Profile 中特效字段为空时，子类跳过特效初始化，不报错
2. **速度为 0**：尾焰强度设为最小值 0.1，不关闭组件
3. **实体被移除**：UE 组件随 Actor 销毁自动清理，无需特殊处理
4. **Niagara 系统异步加载**：使用 `TSoftObjectPtr` + `LoadSynchronous`，简化加载流程
5. **多尾焰喷口**：单架飞机可能有多个引擎。第一阶段只支持单尾焰，后续可通过数组扩展

## 不在本次范围

- SeaEntity（海域实体子类）
- 多引擎多尾焰支持
- 尾焰热扭曲后处理
- 武器发射特效
- 雷达探测范围可视化
