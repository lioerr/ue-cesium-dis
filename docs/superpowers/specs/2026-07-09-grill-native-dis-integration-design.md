# GRILL 原生 DIS 集成设计

Date: 2026-07-09

## Goal

将航位推算、平滑插值、自动应用位置、PDU 剔除、PDU 类型覆盖五项功能尽可能完全使用 GRILL 插件能力实现，减少项目本身代码复杂度。参照 `DISForUnrealExample-ue5` 示例项目的架构模式，使用 `ADISGameManager` 作为 DIS 协议层中心枢纽，`UDISReceiveComponent` 作为单实体状态处理器，项目代码仅保留 Cesium 适配层和 UI/相机层。

## Current Context

### 当前项目实现

项目当前使用自建的 `UCesiumDISReceiveComponent` 和 `UCesiumDISPduRouter`，部分调用 GRILL 的 `UDeadReckoning_BPFL::DeadReckoning`，但平滑、剔除、PDU 路由、实体生命周期管理均为项目自研代码。

| 功能 | 当前实现 | GRILL 原生能力 |
|------|---------|---------------|
| 航位推算 | 项目 `UCesiumDISReceiveComponent::ComputeStateForTick` 调用 `UDeadReckoning_BPFL::DeadReckoning` | `UDISReceiveComponent::DoDeadReckoning` 内部调用同一 BPFL，附带 culling 和 smoothing |
| 平滑插值 | Actor Tick 中 `FMath::VInterpTo`（ECEF 位置插值） | `SmoothDeadReckoning()` 基于 `DeadReckoningSmoothingPeriodSeconds` 的 Lerp |
| 自动应用位置 | Actor 手动 `GlobeAnchor->MoveToEarthCenteredEarthFixedPosition` | `ApplyToOwner` 通过 `GeoReferencingSystem` + `SetActorLocationAndRotation` |
| PDU 剔除 | `UCesiumDISPduRouter` 仅按 ExerciseID 过滤 | `DISCullingMode`(None/CullDeadReckoning/CullAll) + `DISCullingDistance` 距离剔除 |
| PDU 类型覆盖 | 3 种 (EntityState, EntityStateUpdate, RemoveEntity) | 10 种 (含 Fire, Detonation, StopFreeze, StartResume, Emitter, Designator, Signal) |

### 示例项目架构（DISForUnrealExample-ue5）

示例项目完全基于 GRILL 架构：

1. `ADISGameManager` 放置在关卡中，`BeginPlay` 绑定 `UPDUProcessor` 全部 10 种 PDU 事件
2. `ADISGameManager::Tick` 遍历 `DISActorMappings`，对每个实体调用 `DoDeadReckoning(DeltaTime)`
3. 实体通过 `DISClassMappings` 查找 Actor 类并生成，生成时设置 `SpawnedFromNetwork = true`
4. 实体实现 `IDISInterface::GetActorDISReceiveComponent()` 暴露 GRILL 组件
5. `AutoConnectReceiveAddresses = false`，socket 由 UI 按钮按需打开
6. `ApplyToOwner = true` 自动通过 `GeoReferencingSystem` 应用位置

### 核心矛盾

GRILL 的 `ApplyToOwner` 使用 `GeoReferencingSystem` + 标准 UE Transform，项目使用 Cesium `GlobeAnchorComponent` 做 ECEF 定位——两者不兼容。但 GRILL 的 `OnDeadReckoningUpdate` 事件广播已推算+已平滑的 `FEntityStatePDU`（含 ECEF 位置），项目可监听此事件并应用到 GlobeAnchor。

## Selected Approach

方案 1：完整采用 GRILL GameManager + Cesium 适配层。

- GRILL 负责 DIS 协议层：PDU 解析、路由、过滤、航位推算、平滑、剔除、超时、实体生命周期
- 项目负责 Cesium 适配层：ECEF→GlobeAnchor、视觉模型、标签、相机、UI
- 全部 C++ 实现，零蓝图依赖
- `ApplyToOwner = false`，监听 `OnDeadReckoningUpdate` 事件将 ECEF 应用到 GlobeAnchor

## Architecture

### 改造后数据流

```
UDP → UUDPSubsystem → UPDUProcessor
  → ADISGameManager (GRILL原生, 10种PDU, ExerciseID+Site+App过滤)
  → 实体查找/生成 (DISClassMappings → ACesiumDISEntityActor)
  → ACesiumDISEntityActor (实现 IDISInterface)
    → UDISReceiveComponent (GRILL原生)
      ├── DoDeadReckoning() ← ADISGameManager::Tick 调用
      │   ├── DeadReckoning BPFL (航位推算)
      │   ├── SmoothDeadReckoning() (GRILL原生平滑)
      │   ├── DISCullingMode 距离剔除
      │   └── Broadcast OnDeadReckoningUpdate
    → Actor 监听 OnDeadReckoningUpdate → ApplyStateToCesium (GlobeAnchor)
    → Actor 监听 OnReceivedEntityStatePDU → 应用VisualProfile + 初始位置
```

### 组件职责划分

| 组件 | 职责 | 来源 |
|------|------|------|
| `ADISGameManager` | PDU 路由(10种) + ExerciseID/Site/App 过滤 + 实体生成 + DoDeadReckoning 调度 + 超时管理 + 实体 Map 维护 | GRILL 原生 |
| `UDISReceiveComponent` | 航位推算 + 平滑插值 + 距离剔除 + PDU 事件广播 + 超时 + 实体状态存储 | GRILL 原生 |
| `ACesiumDISEntityActor` | Cesium GlobeAnchor 锚定 + 视觉模型/标签 + 相机 + IDISInterface + VisualProfile 解析 + 跳变检测 | 项目（简化） |
| `ACesiumDISDemoManager` | UI(Slate) + 相机控制 + 实体选择 + socket 管理 + GameManager Spawn/配置 | 项目（简化） |

## Five Features — GRILL Delegation Details

### 1. 航位推算 (Dead Reckoning)

**GRILL 路径：**
- `ADISGameManager::Tick(DeltaTime)` 遍历 `DISActorMappings`
- 对每个实体调用 `UDISReceiveComponent::DoDeadReckoning(DeltaTime)`
- `DoDeadReckoning` 内部调用 `UDeadReckoning_BPFL::DeadReckoning(MostRecentEntityStatePDU, DeltaTimeSinceLastPDU, OutPdu)`
- 结果存入 `MostRecentDeadReckonedEntityStatePDU` 并广播 `OnDeadReckoningUpdate`

**项目变化：**
- 删除 `UCesiumDISReceiveComponent::ComputeStateForTick()`
- 删除 `ACesiumDISEntityActor::Tick` 中的 `ComputeStateForTick` 调用
- Actor 绑定 `OnDeadReckoningUpdate` → `ApplyStateToCesium(Pdu, false)`

**配置：** `PerformDeadReckoning = true`, `SpawnedFromNetwork = true`（GameManager 设置）

### 2. 平滑插值 (Smooth Interpolation)

**GRILL 路径：**
- `DoDeadReckoning` 内部检查 `PerformDeadReckoningSmoothing && NumberEntityStatePDUsReceived > 1 && DeltaTimeSinceLastPDU <= DeadReckoningSmoothingPeriodSeconds`
- 调用 `SmoothDeadReckoning()`：
  - `alpha = MapRangeClamped(DeltaTimeSinceLastPDU, 0, SmoothingPeriod, 0, 1)`
  - `SmoothedEcefLocation = DeadReckonPDU.EcefLocation - Lerp(EntityECEFLocationDifference, Zero, alpha)`
  - `SmoothedOrientation = DeadReckonPDU.Orientation - Lerp(EntityRotationDifference, Zero, alpha)`
- 平滑后的 PDU 通过 `OnDeadReckoningUpdate` 广播

**项目变化：**
- 删除 `ACesiumDISEntityActor::Tick` 中的 `FMath::VInterpTo` 自定义平滑
- 删除 `SmoothedEcefLocation` 和 `bHasSmoothedLocation` 成员变量
- `ECesiumDISMovementMode` 简化：`RawPDU` / `DeadReckoning`（平滑由 GRILL 配置控制）

**配置：** `PerformDeadReckoningSmoothing = true`, `DeadReckoningSmoothingPeriodSeconds = 0.5f`

### 3. 自动应用位置 (Automatic Position Application)

**矛盾处理：** GRILL `ApplyToOwner` 使用 `GeoReferencingSystem` + `SetActorLocationAndRotation`，与 Cesium `GlobeAnchorComponent` 不兼容。

**适配方案：**
- `ApplyToOwner = false`（禁用 GRILL 自动应用）
- 监听 `OnDeadReckoningUpdate` 事件，在回调中执行 Cesium 锚定：

```cpp
void ACesiumDISEntityActor::ApplyStateToCesium(const FEntityStatePDU& Pdu, bool bAllowJumpReset)
{
    if (!GlobeAnchor || !FCesiumDISStateConverter::IsValidEntityState(Pdu)) return;
    if (!bAllowJumpReset && ShouldRejectJump(Pdu.EcefLocation)) return;
    GlobeAnchor->MoveToEarthCenteredEarthFixedPosition(Pdu.EcefLocation);
    GlobeAnchor->SetEastSouthUpRotation(FCesiumDISStateConverter::MakeEastSouthUpRotation(Pdu));
}
```

**项目保留：** 跳变检测 (`MaxSingleUpdateMeters`) 是项目特有需求，GRILL 无等价功能，保留在 `ApplyStateToCesium` 中。

### 4. PDU 剔除 (PDU Filtering/Culling)

**两层剔除，全部由 GRILL 处理：**

**层 1 - PDU 级过滤（ADISGameManager 内部）：**
- EntityState/Update/Fire/Detonation/Emitter/Designator/Signal：按 `ExerciseID` 过滤
- RemoveEntity/StopFreeze/StartResume：按 `ExerciseID + SiteID + ApplicationID` 过滤
- 无需项目代码

**层 2 - 距离剔除（UDISReceiveComponent 内部）：**
- `DISCullingMode = EDISCullingMode::CullDeadReckoning`
- `DISCullingDistance`（Unreal 单位）
- `DoDeadReckoning` 内部检查实体到相机距离，超出距离时跳过航位推算计算，仅广播最近一次状态

**项目变化：**
- 删除 `UCesiumDISPduRouter` 及 `FCesiumDISPduFilter`
- 删除 `ACesiumDISDemoManager` 中的 `PduRouter` 成员和绑定代码

### 5. PDU 类型覆盖 (PDU Type Coverage)

**GRILL 原生覆盖 10 种 PDU：**

| PDU 类型 | UPDUProcessor 事件 | 路由依据 |
|---------|-------------------|---------|
| Entity State | `OnEntityStatePDUProcessed` | EntityID |
| Entity State Update | `OnEntityStateUpdatePDUProcessed` | EntityID |
| Remove Entity | `OnRemoveEntityPDUProcessed` | ReceivingEntityID |
| Fire | `OnFirePDUProcessed` | FiringEntityID |
| Detonation | `OnDetonationPDUProcessed` | MunitionEntityID |
| Stop/Freeze | `OnStopFreezePDUProcessed` | ReceivingEntityID |
| Start/Resume | `OnStartResumePDUProcessed` | ReceivingEntityID |
| Electromagnetic Emissions | `OnElectromagneticEmissionsPDUProcessed` | EmittingEntityID |
| Designator | `OnDesignatorPDUProcessed` | DesignatingEntityID |
| Signal | `OnSignalPDUProcessed` | EntityID |

- `ADISGameManager::BeginPlay()` 自动绑定全部 10 种（GRILL 内部代码）
- 实体 `UDISReceiveComponent` 自动接收对应 PDU（通过 `IDISInterface` 路由）
- 第一阶段确保 PDU 正确路由到实体，不强制实现所有 PDU 的视觉响应
- 后续可监听 `OnReceivedFirePDU`、`OnReceivedDetonationPDU` 等事件用于特效触发

## ACesiumDISEntityActor Changes

### 头文件变化

```cpp
#include "DISInterface.h"
#include "DISReceiveComponent.h"

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISEntityActor : public AActor, public IDISInterface
{
    // === IDISInterface 实现 ===
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL DIS")
    UDISReceiveComponent* GetActorDISReceiveComponent();
    virtual UDISReceiveComponent* GetActorDISReceiveComponent_Implementation() override
    { return GrDISReceiveComponent; }

protected:
    // 替换：UCesiumDISReceiveComponent* → UDISReceiveComponent*
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UDISReceiveComponent> GrDISReceiveComponent;

    // === 新增事件回调 ===
    UFUNCTION()
    void HandleDeadReckoningUpdate(FEntityStatePDU DeadReckonedPdu);

    UFUNCTION()
    void HandleReceivedEntityState(FEntityStatePDU Pdu);

    UFUNCTION()
    void HandleReceivedRemoveEntity(FRemoveEntityPDU Pdu);

    // === 删除的成员 ===
    // FVector SmoothedEcefLocation;       ← GRILL SmoothDeadReckoning 替代
    // bool bHasSmoothedLocation;          ← GRILL SmoothDeadReckoning 替代
    // ECesiumDISMovementMode MovementMode  ← 简化（GRILL 配置替代）

    // === 保留的成员 ===
    // GlobeAnchor, Mesh, SkeletalMesh, LabelWidget, CameraBoom, FollowCamera
    // TrailComponent, SelectionIndicator
    // MaxSingleUpdateMeters (跳变检测，GRILL 无此功能)
    // bHasInitialized (标记是否已应用 VisualProfile)

private:
    bool bHasInitialized = false;
};
```

### 构造函数变化

```cpp
ACesiumDISEntityActor::ACesiumDISEntityActor()
{
    // ... 保留现有组件创建 ...

    // 替换接收组件
    GrDISReceiveComponent = CreateDefaultSubobject<UDISReceiveComponent>(TEXT("GRILLDISReceive"));
    GrDISReceiveComponent->PerformDeadReckoning = true;
    GrDISReceiveComponent->PerformDeadReckoningSmoothing = true;
    GrDISReceiveComponent->DeadReckoningSmoothingPeriodSeconds = 0.5f;
    GrDISReceiveComponent->ApplyToOwner = false;
    GrDISReceiveComponent->DISTimeoutSeconds = 30.0f;
    GrDISReceiveComponent->DISCullingMode = EDISCullingMode::CullDeadReckoning;
    GrDISReceiveComponent->DISCullingDistance = 5000000.0f; // UE 单位(cm)，约 50km
}
```

### Tick 变化

```cpp
void ACesiumDISEntityActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UpdateFollowCameraTransform(DeltaTime);
    UpdateLabel();
    TickEffects(DeltaTime);
    // 删除：ComputeStateForTick + VInterpTo 平滑逻辑
    // DoDeadReckoning 由 ADISGameManager::Tick 调用
}
```

### 事件回调

```cpp
void ACesiumDISEntityActor::HandleDeadReckoningUpdate(FEntityStatePDU DeadReckonedPdu)
{
    ApplyStateToCesium(DeadReckonedPdu, false);
}

void ACesiumDISEntityActor::HandleReceivedEntityState(FEntityStatePDU Pdu)
{
    if (!bHasInitialized)
    {
        InitializeFromEntityState(Pdu);
        bHasInitialized = true;
    }
    ApplyStateToCesium(Pdu, true);
}

void ACesiumDISEntityActor::HandleReceivedRemoveEntity(FRemoveEntityPDU Pdu)
{
    // 通知 DemoManager 进行清理（相机恢复等）
    // 实体销毁由 GRILL SetLifeSpan 超时或 deactivated 自动处理
}
```

### 标签数据源变化

```cpp
void ACesiumDISEntityActor::UpdateLabel()
{
    // 从 GRILL 组件读取（替代项目变量）
    const FString& EntityName = GrDISReceiveComponent->EntityMarking.IsEmpty()
        ? FString::Printf(TEXT("%d:%d:%d"),
            GrDISReceiveComponent->EntityID.Site,
            GrDISReceiveComponent->EntityID.Application,
            GrDISReceiveComponent->EntityID.Entity)
        : GrDISReceiveComponent->EntityMarking;

    if (auto* LabelWidget = Cast<UCesiumDISEntityLabelWidget>(...))
    {
        LabelWidget->SetLabelText(EntityName);
        LabelWidget->SetForceID(static_cast<uint8>(GrDISReceiveComponent->EntityForceID));
    }
    // 距离缩放等逻辑不变
}
```

### VisualProfile 解析移到 Actor 内部

`InitializeFromEntityState` 签名变化：不再从外部接收 Profile 和 MovementMode，改为内部解析。

```cpp
// 旧签名：void InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode);
// 新签名：
void ACesiumDISEntityActor::InitializeFromEntityState(const FEntityStatePDU& Pdu)
{
    const UCesiumDISEntityVisualSettings* Settings =
        GetDefault<UCesiumDISEntityVisualSettings>();
    FCesiumDISVisualProfile Profile =
        Settings->ResolveProfile(Pdu.EntityType, Pdu.Marking);
    ApplyVisualProfile(Profile);

    // 向 DemoManager 注册自己
    if (ACesiumDISDemoManager* Manager = ACesiumDISDemoManager::Get(GetWorld()))
    {
        Manager->RegisterEntity(Pdu.EntityID, this);
    }
}
```

DemoManager 新增注册/注销方法：
```cpp
void ACesiumDISDemoManager::RegisterEntity(FEntityID ID, ACesiumDISEntityActor* Actor)
{
    EntityActors.Add(ID, Actor);
}

void ACesiumDISDemoManager::UnregisterEntity(FEntityID ID)
{
    EntityActors.Remove(ID);
    // 处理选中实体被销毁的情况
    if (SelectedEntityID == ID)
    {
        bHasSelectedEntity = false;
        // 恢复自由视角
    }
}
```

## ADISGameManager Integration

### Spawn 和配置

在 `ACesiumDISDemoManager::BeginPlay` 中：

```cpp
void ACesiumDISDemoManager::BeginPlay()
{
    Super::BeginPlay();

    // Spawn ADISGameManager
    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    DISGameManager = GetWorld()->SpawnActor<ADISGameManager>(
        ADISGameManager::StaticClass(), FVector::ZeroVector,
        FRotator::ZeroRotator, SpawnParams);

    if (DISGameManager)
    {
        DISGameManager->ExerciseID = ExerciseID;
        DISGameManager->SiteID = 0;
        DISGameManager->ApplicationID = 0;
        DISGameManager->AutoConnectReceiveAddresses = false;

        // C++ 中创建 DISClassEnumMappings（无需蓝图资产）
        UDISClassEnumMappings* EnumMappings = NewObject<UDISClassEnumMappings>();
        FDISClassEnumStruct WildcardMapping;
        WildcardMapping.DISEntity = ACesiumDISEntityActor::StaticClass();
        FEntityType WildcardType; // 全零 = 通配
        WildcardMapping.AssociatedDISEnumerations.Add(WildcardType);
        EnumMappings->DISClassEnumArray.Add(WildcardMapping);
        DISGameManager->DISClassEnum = EnumMappings;
    }

    // Spawn AGeoReferencingSystem（如果关卡中不存在）
    // GRILL 需要 GeoReferencingSystem 用于初始 Spawn 位置计算
    // 项目 Actor 立即用 GlobeAnchor 覆盖位置，精度不影响最终结果

    // 保留：网络子系统、UI 创建、键盘绑定
    // 删除：PduRouter 创建和绑定
}
```

### 实体生命周期协调

GRILL `SpawnNewEntityFromEntityState` 生成实体后，项目通过事件链自动完成初始化：

```
GRILL SpawnNewEntityFromEntityState()
  → SpawnActorDeferred<ACesiumDISEntityActor>()
  → 存入 InitialEntityConditions
  → FinishSpawningActor()
    → UDISReceiveComponent::InitializeComponent()
      → 读取 InitialEntityConditions → 设置 EntityType/ForceID/Marking
  → DISReceiveComponent->HandleEntityStatePDU(PDU)
    → UpdateCommonEntityStateInfo()
    → Broadcast OnReceivedEntityStatePDU
      → ACesiumDISEntityActor::HandleReceivedEntityState()
        → InitializeFromEntityState() (VisualProfile + 初始位置)
```

DemoManager 维护自己的 `TMap<FEntityID, ACesiumDISEntityActor*> EntityActors`。`ACesiumDISEntityActor` 在 `HandleReceivedEntityState` 首次初始化时向 DemoManager 注册自己（`RegisterEntity`），在 `EndPlay` 或 `Destroyed` 时注销（`UnregisterEntity`）。这样 DemoManager 无需访问 GRILL 的 `protected` 成员 `DISActorMappings`。

## ACesiumDISDemoManager Changes

### 删除

- `TObjectPtr<UCesiumDISPduRouter> PduRouter` 及其绑定代码
- `HandleEntityStatePDU`, `HandleEntityStateUpdatePDU`, `HandleRemoveEntityPDU` 方法
- `FindOrSpawnEntity` 方法
- `ResolveVisualProfile` 方法（移到 Actor）
- `RemoveStaleEntities` 方法（GRILL SetLifeSpan 处理）
- `TMap<FEntityID, FEntityStatePDU> LastEntityStatePdus`（GRILL `MostRecentEntityStatePDU` 替代）
- `TMap<FEntityID, float> LastUpdateTimes`（GRILL `LatestEntityStatePDUTimestamp` 替代）

### 新增

- `TObjectPtr<ADISGameManager> DISGameManager`
- `void RegisterEntity(FEntityID ID, ACesiumDISEntityActor* Actor)` — Actor 初始化时注册
- `void UnregisterEntity(FEntityID ID)` — Actor 销毁时注销

### 保留（不变）

- `TMap<FEntityID, TObjectPtr<ACesiumDISEntityActor>> EntityActors` — 改为通过 Actor 注册/注销维护
- UI：OptionsPanel, StatusPanel, EntitiesPanel, SelectedEntityPanel
- 相机：CameraRig, 键盘快捷键, Orbit/Focus/FreeView
- 网络：NetworkSubsystem, StartListening/StopListening
- 实体选择：SelectedEntityID, EntityListItems
- 设置：ListenAddress, UDPPort, ExerciseID, EntityTimeoutSeconds

## AGeoReferencingSystem

GRILL 的 `ADISGameManager::SpawnNewEntityFromEntityState` 和 `UDISReceiveComponent::BeginPlay` 都会尝试获取 `AGeoReferencingSystem`。

方案：在 `ACesiumDISDemoManager::BeginPlay` 中 Spawn 一个 `AGeoReferencingSystem`（如果关卡中不存在），配置为 Round Earth 模式。GRILL 用它计算初始 Spawn 位置（UE 坐标），但项目 Actor 立即用 GlobeAnchor 覆盖位置，所以 GeoReferencingSystem 的精度不影响最终结果。

## Files to Delete

| 文件 | 理由 |
|------|------|
| `Source/cesium_dis/DIS/Network/CesiumDISReceiveComponent.h` | 被 GRILL `UDISReceiveComponent` 替代 |
| `Source/cesium_dis/DIS/Network/CesiumDISReceiveComponent.cpp` | 同上 |
| `Source/cesium_dis/DIS/Network/CesiumDISPduRouter.h` | 被 GRILL `ADISGameManager` 替代 |
| `Source/cesium_dis/DIS/Network/CesiumDISPduRouter.cpp` | 同上 |

## Files to Modify

| 文件 | 变化 |
|------|------|
| `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h` | 添加 IDISInterface，替换 ReceiveComponent 类型，删除平滑成员 |
| `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.cpp` | 替换为 GRILL 组件事件回调，删除自定义平滑，VisualProfile 移入 |
| `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h` | 删除 PduRouter/路由方法，添加 GameManager |
| `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp` | 删除路由逻辑，添加 GameManager Spawn/配置 |
| `Source/cesium_dis/cesium_dis.Build.cs` | 确认 DISRuntime 依赖（已有） |
| `Source/cesium_dis/Private/Tests/` | 更新测试以验证 GRILL 组件配置 |

## Testing Strategy

| 测试项 | 验证内容 | 方法 |
|--------|---------|------|
| GRILL 组件配置 | `PerformDeadReckoning`, `Smoothing`, `CullingMode` 正确设置 | Automation Test 验证 Actor 构造后的属性值 |
| IDISInterface 实现 | `GetActorDISReceiveComponent_Implementation()` 返回正确组件 | Automation Test 调用接口验证 |
| GameManager 生成 | `ADISGameManager` 正确 Spawn 且 `DISClassEnum` 已配置 | Automation Test 验证 GameManager 存在且映射数量 > 0 |
| PDU 路由覆盖 | 10 种 PDU 事件均绑定到 GameManager | 验证 `UPDUProcessor` 的 10 个 delegate 绑定状态 |
| 位置应用 | `OnDeadReckoningUpdate` 回调正确应用到 GlobeAnchor | Mock PDU → 验证 GlobeAnchor ECEF 位置 |
| 平滑行为 | GRILL `SmoothDeadReckoning` 在 `SmoothingPeriod` 内生效 | 发送两个 PDU，验证中间帧位置为 Lerp |
| 距离剔除 | `DISCullingMode::CullDeadReckoning` 超出距离时跳过计算 | 设置相机远离实体，验证广播的是旧状态 |
| 超时销毁 | `DISTimeoutSeconds` 到期后实体自动销毁 | 发送 PDU 后等待超时，验证 Actor 被销毁 |
| 实体生命周期 | EntityState 生成 / RemoveEntity 移除 / deactivated 销毁 | 发送各类 PDU，验证 `DISActorMappings` 数量变化 |

## Build Command

```
cmd /c "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat cesium_disEditor Win64 Development -Project=d:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject -WaitMutex"
```

## Test Command

```
cmd /c ""D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe" "d:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -ExecCmds="Automation RunTests cesium_dis; Quit" -Unattended -NoPause -TestExit="Automation Test Queue Empty" -NoSplash -NullRHI -NoSound -Log"
```
