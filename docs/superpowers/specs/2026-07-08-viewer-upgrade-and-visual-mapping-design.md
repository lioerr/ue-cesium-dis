# 查看器升级与实体视觉映射补全设计

> **日期**: 2026-07-08
> **项目**: cesium_dis_open
> **状态**: 已批准
> **覆盖阶段**: 第二阶段（实体视觉映射补全）+ 第三阶段（查看器升级）

---

## 1. 概述

本设计合并两个阶段的工作：

- **第二阶段**：补全实体视觉映射，使不同 DIS EntityType 能正确显示对应的 StaticMesh 或 SkeletalMesh 模型
- **第三阶段**：查看器交互升级，包括视角模式精简、可点击实体列表、选中/聚焦模型重构、标签可见性逻辑修复、自由视角高度修复

### 1.1 参考项目对比

| 维度 | `DISForUnrealExample-ue5` | 当前项目 `cesium_dis_open` |
|------|-------------------------|------------------------|
| 实体生成 | 蓝图驱动：`DISClassMappings` → 蓝图 Actor 类 | C++ 驱动：`FindOrSpawnEntity` → `ACesiumDISEntityActor` + VisualProfile |
| UI 框架 | UMG 蓝图 | Slate C++ |
| 相机系统 | 蓝图/PlayerController 配置 | `UCesiumDISCameraRigComponent`，3 模式 |
| Entity 映射 | 26 条 `DISClassMappings`（含 Air/Ground/Missiles/Soldier） | 12 条默认映射（硬编码） |
| 额外内容 | JSBSim 飞控、导弹实体、完整 UMG UI | 纯可视化 + DIS 接收 |

### 1.2 迁移阶段进度

| 阶段 | 状态 |
|------|------|
| 第一阶段：配置与网络统一 | ✅ 已完成 |
| Viewer 交互修复 | ✅ 已完成 |
| 第二阶段：实体视觉映射补全 | 📋 本次实现 |
| 第三阶段：查看器升级 | 📋 本次实现 |
| 第四阶段：可视化增强 | ⏳ 未开始 |
| 第五阶段：发送端 | ⏳ 未开始 |

---

## 2. 第二阶段：实体视觉映射补全

### 2.1 映射结构变更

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

### 2.2 Entity Actor 变更

`ACesiumDISEntityActor` 中 `SkeletalMesh` 组件已存在，`ApplyVisualProfile()` 已支持双组件切换。此部分已完成，无需额外修改。

### 2.3 默认目录填充

#### `FCesiumDISEntityCatalog`（`CesiumDISEntityCatalog.h` / `.cpp`）

**移除**：`MakeActorMapping` 函数

**新增**：`MakeSkeletalMeshMapping` 函数

**`MakeDefaultMappings()` 返回的映射**（12 条）：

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

### 2.4 配置文件

**`DefaultGame.ini`**：
- `[/Script/cesium_dis.CesiumDISEntityVisualSettings]` 段：保持 `bUseDefaultEntityCatalog=True`，不填 `EntityTypeMappings`
- `[/Script/DISRuntime.DISRuntimeSettings]` 段：保留不动

---

## 3. 第三阶段：视角模式合并

### 3.1 变更：3 模式 → 2 模式

**当前**：`FreeFlying`、`DirectView`、`LocalOrbit`
**目标**：`FreeFlying`、`Focus`

### 3.2 详细变更

#### `CesiumDISCameraTypes.h`

```cpp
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

#### `CesiumDISEntityActor::ApplyCameraViewMode`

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

    if (!CameraBoom) return;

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

#### `CesiumDISEntityActor::UpdateFollowCameraTransform`

移除 DirectView 分支，Focus 模式使用相对旋转（当前 LocalOrbit 行为）：

```cpp
void ACesiumDISEntityActor::UpdateFollowCameraTransform(float DeltaTime)
{
    if (!CameraBoom) return;

    CameraOrbitYawDegrees = FMath::FInterpTo(CameraOrbitYawDegrees, TargetOrbitYawDegrees, DeltaTime, 12.0f);
    CameraOrbitPitchDegrees = FMath::FInterpTo(CameraOrbitPitchDegrees, TargetOrbitPitchDegrees, DeltaTime, 12.0f);
    CameraOrbitDistance = FMath::FInterpTo(CameraOrbitDistance, TargetCameraDistance, DeltaTime, 12.0f);

    CameraBoom->TargetArmLength = CameraOrbitDistance;
    CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
}
```

#### `CesiumDISDemoManager::Tick`

鼠标输入处理条件从 `LocalOrbit` 改为 `Focus`：

```cpp
if (Mode == ECesiumDISEntityViewMode::Focus)
{
    // ... mouse drag orbit + wheel zoom handling
}
```

#### `UCesiumDISCameraRigComponent::RestoreFreeView`

**关键修复**：在重置追踪实体前，恢复其标签可见性：

```cpp
void UCesiumDISCameraRigComponent::RestoreFreeView(APlayerController* PlayerController)
{
    if (!PlayerController) return;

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

---

## 4. 可点击实体列表

### 4.1 数据结构

新增到 `CesiumDISDemoManager.h`：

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

### 4.2 DemoManager 新增成员

```cpp
// CesiumDISDemoManager.h 新增
TArray<TSharedPtr<FEntityListItemData>> EntityListItems;
TSharedPtr<SListView<TSharedPtr<FEntityListItemData>>> EntityListViewWidget;
TSet<FString> LastEntityKeySet;  // 用于检测实体列表是否变化

TSharedRef<ITableRow> HandleGenerateEntityListRow(
    TSharedPtr<FEntityListItemData> Item,
    const TSharedRef<STableViewBase>& OwnerTable);
void HandleEntityListDoubleClicked(TSharedPtr<FEntityListItemData> Item);
void RefreshEntityListItems();
```

### 4.3 列表 Widget 替换

`CreateEntitiesPanel()` 中，将 `STextBlock` 替换为 `SListView`：

```cpp
EntityListViewWidget = SNew(SListView<TSharedPtr<FEntityListItemData>>)
    .ListItemsSource(&EntityListItems)
    .OnGenerateRow(this, &ACesiumDISDemoManager::HandleGenerateEntityListRow)
    .OnMouseButtonDoubleClick(this, &ACesiumDISDemoManager::HandleEntityListDoubleClicked)
    .SelectionMode(ESelectionMode::Single)
    .IsEnabled(true);
```

### 4.4 行生成回调

每行生成一个军事风格的可点击 Widget：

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
                    ? FLinearColor(0.8f, 0.6f, 0.1f, 0.3f)  // 琥珀色高亮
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
                        ? FSlateColor(FLinearColor(1.0f, 0.85f, 0.4f, 1.0f))  // 琥珀色文字
                        : FSlateColor(FLinearColor(0.73f, 0.78f, 0.69f, 1.0f));  // 默认绿色
                })
                .Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
            ]
        ];
}
```

### 4.5 数据源管理

在 `Tick()` 中检测实体列表是否变化并更新：

```cpp
void ACesiumDISDemoManager::RefreshEntityListItems()
{
    // 生成当前实体键集合用于比较
    TSet<FString> CurrentKeySet;
    for (const auto& Pair : EntityActors)
    {
        CurrentKeySet.Add(FString::Printf(TEXT("%d:%d:%d"),
            Pair.Key.Site, Pair.Key.Application, Pair.Key.Entity));
    }

    // 仅在实体列表变化时重建
    if (CurrentKeySet == LastEntityKeySet && EntityListItems.Num() == EntityActors.Num())
    {
        // 只更新数据内容（速度、时间等），不重建 Widget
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

    // 实体列表变化，完全重建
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

在 `Tick()` 中调用：

```cpp
void ACesiumDISDemoManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    RemoveStaleEntities();
    RefreshEntityListItems();  // 新增
    // ... existing mouse input handling
}
```

### 4.6 点击处理

使用 `OnMouseButtonDoubleClick` 回调实现双击选中：

```cpp
void ACesiumDISDemoManager::HandleEntityListDoubleClicked(TSharedPtr<FEntityListItemData> Item)
{
    if (!Item.IsValid()) return;

    SelectedEntityID = Item->EntityID;
    bHasSelectedEntity = true;
    ShowSelectedEntityPanel();  // 确保左侧面板可见
}
```

---

## 5. 选中/聚焦模型重构

### 5.1 状态模型

| 操作 | 选中状态 | 聚焦状态 | 标签可见性 | 左侧面板 |
|------|---------|---------|-----------|---------|
| 点击列表项 | ✓ 选中 | 不变 | 不变 | 显示 |
| 点击"聚焦" | ✓ 自动选中 | ✓ 聚焦 | 聚焦单位隐藏标题 | 显示 |
| 点击"自由视角" | 不变 | ✗ 取消聚焦 | 全部显示标题 | 不变 |
| 点击"取消选中" | ✗ 取消 | ✗ 取消聚焦 | 全部显示标题 | 隐藏 |

### 5.2 代码变更

#### `HandleFocusSelectedEntityClicked`

```cpp
FReply ACesiumDISDemoManager::HandleFocusSelectedEntityClicked()
{
    if (!bHasSelectedEntity)
    {
        HandleSelectNextEntityClicked();
    }

    if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(SelectedEntityID))
    {
        // 聚焦时自动选中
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

#### `HandleFreeViewClicked`

```cpp
FReply ACesiumDISDemoManager::HandleFreeViewClicked()
{
    if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
    {
        if (CameraRig)
        {
            CameraRig->RestoreFreeView(PC);
        }
    }
    RestoreGameInputMode();
    // 注意：不清除 bHasSelectedEntity，保持选中状态
    return FReply::Handled();
}
```

#### `HandleDeselectEntityClicked`

```cpp
FReply ACesiumDISDemoManager::HandleDeselectEntityClicked()
{
    bHasSelectedEntity = false;
    if (CameraRig)
    {
        CameraRig->RestoreFreeView(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
    }
    RestoreGameInputMode();
    HideSelectedEntityPanel();  // 隐藏左侧面板
    return FReply::Handled();
}
```

### 5.3 左侧面板动态可见性

新增方法：

```cpp
void ACesiumDISDemoManager::ShowSelectedEntityPanel()
{
    if (SelectedEntityPanelWidget.IsValid() || !GetWorld()) return;

    // 创建与当前 CreateEntitiesPanel 中相同的 SelectedEntityPanelWidget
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

初始状态：`BeginPlay()` 中**不创建** `SelectedEntityPanelWidget`，仅在选中时创建。

---

## 6. 标签可见性逻辑

### 6.1 修复点

1. **`RestoreFreeView` 中恢复标签**：在 `TrackedEntity.Reset()` 前调用 `ApplyCameraViewMode(FreeFlying)` 恢复标签可见性（已在 Section 3.2 中描述）
2. **`ApplyCameraViewMode(Focus)`**：隐藏当前实体标签
3. **`ApplyCameraViewMode(FreeFlying)`**：恢复标签（`bShowLabels` 控制）
4. **其他实体**：不受影响（它们始终处于 `FreeFlying` 模式，标签保持可见）

### 6.2 `SetVisualizationOptions` 更新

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
    // ... trail logic unchanged
}
```

---

## 7. 自由视角最低高度修复

### 7.1 根因

`GlobeAwareDefaultPawn` 继承自 `ADefaultPawn`，其 `UCapsuleComponent`（默认半径 40cm，半高 80cm）与 Cesium 3D Tileset 地形碰撞。由于胶囊体较大，相机（位于 Pawn 中心）无法接近地面，导致最低飞行高度过高。

### 7.2 修复方案：缩小胶囊体尺寸

**不禁用碰撞**，而是将胶囊体缩小到极小尺寸（半径 5cm，半高 5cm），使相机能接近地面同时仍被地形阻挡，不会穿透到地下。

由于 `BeginPlay()` 时 Pawn 可能尚未生成，采用 `Tick` 中一次性检查的方式实现：

```cpp
// 在 .h 中新增
bool bPawnCollisionAdjusted = false;

// 在 Tick 中（RemoveStaleEntities 之后）
if (!bPawnCollisionAdjusted)
{
    if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
    {
        if (APawn* Pawn = PC->GetPawn())
        {
            if (UCapsuleComponent* Capsule = Pawn->FindComponentByClass<UCapsuleComponent>())
            {
                // 缩小胶囊体：半径 5cm，半高 5cm
                // 保留碰撞使 Pawn 停在地形表面，不会穿透到地下
                Capsule->SetCapsuleRadius(5.0f);
                Capsule->SetCapsuleHalfHeight(5.0f);
            }
            bPawnCollisionAdjusted = true;
        }
    }
}
```

此代码在每帧 Tick 中检查，直到 Pawn 生成并调整胶囊体后停止。一旦 `bPawnCollisionAdjusted = true`，后续 Tick 不再执行此逻辑。

**效果**：
- 相机可以下降到距地面约 5cm 的位置（相比原来的约 80cm）
- 碰撞仍然生效，Pawn 接触地形表面时停止，不会穿透到地下
- 不影响与其他物体的碰撞检测

---

## 8. UI 按钮精简

### 8.1 按钮变更

**当前**（5个）：
```
[选择下一个 (M)] [锁定单位]
[自由视角 (N)]  [聚焦单位]
[取消选中]
```

**目标**（4个）：
```
[选择下一个 (M)] [聚焦单位]
[自由视角 (N)]  [取消选中]
```

### 8.2 移除的方法

- `HandleLockSelectedEntityClicked()` — 从 `.h` 和 `.cpp` 中移除
- `HandleLocalOrbitShortcut()` — 改为调用 `HandleFocusSelectedEntityClicked()`

### 8.3 快捷键更新

**`Config/DefaultInput.ini`**：
- `LocalOrbit` Action 改名为 `Focus`，键位从 L 改为 F
- 或者保留 L 键但改名为 `Focus`

```ini
; 旧
+ActionMappings=(ActionName="LocalOrbit",...,Key=L)
; 新
+ActionMappings=(ActionName="Focus",...,Key=F)
```

**`CesiumDISDemoManager.cpp`** — `BindKeyboardShortcuts()`:
```cpp
PC->InputComponent->BindAction(TEXT("Focus"), IE_Pressed, this, &ACesiumDISDemoManager::HandleFocusShortcut);
```

新增方法：
```cpp
void ACesiumDISDemoManager::HandleFocusShortcut()
{
    HandleFocusSelectedEntityClicked();
}
```

### 8.4 状态面板快捷键提示更新

```cpp
// 旧
TEXT("CESIUM DIS | %s | %d 单位 | %s | Keys: N=Free M=Next L=Orbit O=Options")
// 新
TEXT("CESIUM DIS | %s | %d 单位 | %s | Keys: N=Free M=Next F=Focus O=Options")
```

### 8.5 状态面板视角模式文本更新

```cpp
// 旧
case ECesiumDISEntityViewMode::DirectView:
    ViewModeText = TEXT("Direct");
    break;
case ECesiumDISEntityViewMode::LocalOrbit:
    ViewModeText = TEXT("Orbit");
    break;
// 新
case ECesiumDISEntityViewMode::Focus:
    ViewModeText = TEXT("Focus");
    break;
```

---

## 9. 后续扩展指南：添加新的 Entity 映射

当需要为新类型的 DIS 实体添加模型映射时，有两种方式：

### 方式 A：修改 C++ 默认目录（推荐用于项目内置实体）

1. 在 `CesiumDISEntityCatalog.cpp` 的 `MakeDefaultMappings()` 中添加新条目
2. 使用 `MakeStaticMeshMapping()` 或 `MakeSkeletalMeshMapping()` 函数
3. 需要查找该实体的 DIS 标准 EntityType 值（EntityKind/Domain/Country/Category/Subcategory/Specific/Extra）
4. 重新编译项目

示例：
```cpp
Mappings.Add(MakeSkeletalMeshMapping(
    FEntityType(1, 2, 225, 1, 6, 0, 0),  // F-22 Raptor
    TEXT("/Game/Aircrafts/F22/F22.F22"),
    1.0f,
    FVector(0.0f, 0.0f, 420.0f)
));
```

### 方式 B：通过配置文件扩展（推荐用于运行时扩展，无需重新编译）

1. 在 `Config/DefaultGame.ini` 的 `[/Script/cesium_dis.CesiumDISEntityVisualSettings]` 段添加 `EntityTypeMappings`
2. 也可通过编辑器 Project Settings → Cesium DIS Entity Visuals 面板可视化添加
3. ini 配置优先于默认目录被解析

示例：
```ini
[/Script/cesium_dis.CesiumDISEntityVisualSettings]
+EntityTypeMappings=(EntityType=(EntityKind=1,Domain=2,Country=225,Category=1,Subcategory=6,Specific=0,Extra=0),StaticMesh=None,SkeletalMesh=/Game/Aircrafts/F22/F22.F22,Scale=1.0,LabelOffset=(X=0.0,Y=0.0,Z=420.0))
```

### 查找 DIS EntityType 值

- 参考 GRILL DIS 插件的 `DISEnumerationMappings` 资产
- 参考 IEEE 1278.1-2012 标准
- 参考参考项目 `DISForUnrealExample-ue5` 的 `DefaultGame.ini` 中 `DISClassMappings` 段
- 未找到标准值的实体不强行映射，使用 fallback Cone 显示

---

## 10. 涉及文件汇总

| 文件 | 改动类型 | 涉及部分 |
|------|----------|----------|
| `Config/DefaultInput.ini` | 重命名 LocalOrbit→Focus，键位 L→F | Section 8 |
| `Source/.../CesiumDISCameraTypes.h` | 移除 DirectView/LocalOrbit，新增 Focus | Section 3 |
| `Source/.../CesiumDISCameraRigComponent.cpp` | RestoreFreeView 恢复标签 | Section 3, 6 |
| `Source/.../CesiumDISDemoManager.h` | 新增 FEntityListItemData、列表成员、bPawnCollisionAdjusted、方法声明 | Section 4, 5, 7, 8 |
| `Source/.../CesiumDISEntityActor.cpp` | ApplyCameraViewMode/UpdateFollowCamera 简化 | Section 3, 6 |
| `Source/.../CesiumDISEntityVisualSettings.h` | 移除 ActorClass/RuntimeGlbPath，新增 SkeletalMesh | Section 2 |
| `Source/.../CesiumDISEntityVisualSettings.cpp` | ResolveFromMappings/ValidateMappings 更新 | Section 2 |
| `Source/.../CesiumDISVisualProfile.h` | 移除 RuntimeGlbPath，新增 SkeletalMesh | Section 2 |
| `Source/.../CesiumDISEntityCatalog.h/.cpp` | 移除 MakeActorMapping，新增 MakeSkeletalMeshMapping，12 条映射 | Section 2 |
| `Source/.../CesiumDISDemoManager.cpp` | 主要改动文件 | 全部 |
| `Source/.../Private/Tests/CesiumDISEntityCatalogTests.cpp` | 移除 MakeActorMapping 测试，新增 SkeletalMesh 测试 | Section 2 |
| `Source/.../Private/Tests/CesiumDISEntityVisualSettingsTests.cpp` | 移除 ActorClass/RuntimeGlbPath 测试 | Section 2 |
| `Source/.../Private/Tests/CesiumDISCameraModeTests.cpp` | 移除 DirectView/LocalOrbit 测试，新增 Focus 测试 | Section 3 |

---

## 11. 测试验证

### 11.1 功能测试

| 测试项 | 预期行为 |
|--------|----------|
| 点击列表中的实体行 | 该实体被选中，左侧显示详情面板，列表行高亮 |
| 点击"聚焦单位" | 相机切换到 Focus 模式，跟随单位移动，可鼠标拖拽环绕、滚轮缩放，被聚焦单位标题隐藏 |
| 点击"自由视角" | 相机回到自由飞行，被聚焦单位标题恢复显示，选中状态保持 |
| 点击"取消选中" | 选中取消，左侧面板隐藏，相机回到自由飞行 |
| 按 F 键 | 触发聚焦（等效于点击"聚焦单位"按钮） |
| 按 N 键 | 回到自由飞行 |
| 自由飞行模式下降 | 相机可下降到接近地面，不受地形碰撞限制 |
| 聚焦模式下其他单位 | 其他单位标题正常显示 |
| 不同 EntityType 的实体 | 显示对应的 StaticMesh 或 SkeletalMesh 模型 |
| 未匹配 EntityType 的实体 | 使用 fallback Cone，日志提示 |

### 11.2 回归测试

- 网络监听/停止功能正常
- 实体接收和显示正常
- 实体超时移除后自动恢复自由视角
- 航位推算三种模式正常切换
- Billboard 标签始终面朝相机
- 灵敏度配置面板正常工作

---

## 12. 不在本次范围内的内容

- 旧代码移除（`ADISVisualizationManager`、`ADISSmoothEntityActor`、`UCesiumDISStatusWidget`）
- 未知 EntityType 资产的手动查找（F22、AWACS、Su-30、Tu-95、SA-2、SCUD、SNR-75、Stryker、Bradley、M923、MLRS Smerch）
- 第四阶段（可视化增强）
- 第五阶段（发送端）
- 端到端 PDU→实体生成→Mesh 显示测试
- 性能测试（大量实体时的帧率影响）

---

## 13. 验收标准

1. 不同 DIS EntityType 的 PDU 能显示对应的 StaticMesh 或 SkeletalMesh 模型
2. 默认目录包含 12 条有效映射，无引用不存在资产的条目
3. `ActorClass` 和 `RuntimeGlbPath` 字段从映射结构中完全移除
4. 实体列表可点击选中，选中行高亮，左侧显示详情面板
5. 聚焦模式下相机跟随单位 + 可鼠标环绕 + 滚轮缩放
6. 聚焦模式下仅被聚焦单位标题隐藏，其他单位标题正常显示
7. 自由视角模式下全部单位标题正常显示
8. "取消选中"取消选中状态、聚焦状态、隐藏左侧面板
9. 自由视角模式下相机可下降到接近地面位置，碰撞地形表面时停止，不会穿透到地下
10. UI 仅保留 4 个按钮：选择下一个、聚焦单位、自由视角、取消选中
11. 所有现有测试通过，新增测试覆盖 Focus 模式和 SkeletalMesh 映射
