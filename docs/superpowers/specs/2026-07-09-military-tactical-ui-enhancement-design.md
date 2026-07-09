# 军事战术风格 UI 全面增强设计规格

> **日期**: 2026-07-09  
> **状态**: 设计待审  
> **范围**: Cesium DIS Demo 全部 UI 面板的军事战术风格重构  
> **涉及文件**: `CesiumDISStyle.h`(新建), `CesiumDISEntityLabelWidget.h/cpp`(新建), `CesiumDISDemoManager.h/cpp`, `CesiumDISEntityActor.h/cpp`

---

## 1. 设计目标

将当前项目的功能性 UI 提升为"作战指挥中心"级别的军事战术界面：

- **深色半透明面板**：所有面板使用统一的暗底配色（近黑微绿）
- **阵营色块**：3D 标签、列表行、详情面板头部均按 ForceID 显示红/蓝/黄/白色条
- **等宽字体**：数据展示统一使用 Mono 字体，标题使用 Bold
- **战术绿/琥珀色文字**：正文用战术绿，选中/警告用琥珀色，危险用红色
- **统一边框**：所有面板使用 1px 暗绿描边
- **Billboard 自动化**：3D 标签使用 `UWidgetComponent` + `EWidgetSpace::Screen` 替代手动旋转

---

## 2. Section 1：颜色常量与阵营方案

### 2.1 新建文件：`Source/cesium_dis/DIS/CesiumDISStyle.h`

```cpp
#pragma once

#include "CoreMinimal.h"

/**
 * Centralized military tactical UI style constants.
 * All panels and labels reference these colors for visual consistency.
 */
struct CESIUM_DIS_API CesiumDISStyle
{
    // ===== Panel Colors =====
    static const FLinearColor PanelDark;        // (0.025, 0.027, 0.024, 0.95) — main panel background
    static const FLinearColor PanelBorder;      // (0.10, 0.16, 0.12, 0.60) — 1px border tint

    // ===== Text Colors =====
    static const FLinearColor TacticalGreen;    // (0.45, 0.63, 0.40, 1.0) — primary text
    static const FLinearColor Amber;            // (0.85, 0.65, 0.20, 1.0) — selection / highlight
    static const FLinearColor DimText;          // (0.50, 0.55, 0.48, 1.0) — labels / secondary
    static const FLinearColor WarningRed;       // (0.80, 0.25, 0.20, 1.0) — danger / stale
    static const FLinearColor White;            // (1.0, 1.0, 1.0, 1.0) — high-contrast text

    // ===== Force Colors (Background / Bar) =====
    static const FLinearColor ForceFriendly;    // (0.20, 0.45, 0.90, 1.0) — Blue
    static const FLinearColor ForceHostile;     // (0.80, 0.20, 0.20, 1.0) — Red
    static const FLinearColor ForceNeutral;     // (0.80, 0.75, 0.20, 1.0) — Yellow
    static const FLinearColor ForceUnknown;     // (0.75, 0.75, 0.75, 1.0) — White/Gray

    // ===== Force Colors (Text — brighter for readability) =====
    static const FLinearColor ForceFriendlyText; // (0.40, 0.65, 1.00, 1.0)
    static const FLinearColor ForceHostileText;  // (1.00, 0.40, 0.40, 1.0)
    static const FLinearColor ForceNeutralText;  // (1.00, 0.95, 0.40, 1.0)
    static const FLinearColor ForceUnknownText;  // (0.85, 0.85, 0.85, 1.0)

    // ===== Force Color Lookup =====

    /** Returns the force background/bar color for a raw ForceID value. */
    static FLinearColor GetForceColor(uint8 ForceID);

    /** Returns the force text color (brighter variant) for a raw ForceID value. */
    static FLinearColor GetForceTextColor(uint8 ForceID);

    /** Returns a human-readable Chinese force name. */
    static FString GetForceText(uint8 ForceID);
};
```

### 2.2 阵营色映射表

| ForceID | 阵营 | 背景色 (Bar) | 文字色 (Text) | 中文标签 |
|---------|------|-------------|--------------|---------|
| 1, 4 | 友军 | Blue `(0.20, 0.45, 0.90)` | `(0.40, 0.65, 1.00)` | 友方 |
| 2, 5 | 敌军 | Red `(0.80, 0.20, 0.20)` | `(1.00, 0.40, 0.40)` | 敌方 |
| 3, 6 | 中立 | Yellow `(0.80, 0.75, 0.20)` | `(1.00, 0.95, 0.40)` | 中立 |
| 0, 其他 | 未知 | White `(0.75, 0.75, 0.75)` | `(0.85, 0.85, 0.85)` | 未知 |

### 2.3 实现要点

- `CesiumDISStyle.h` 为纯头文件，所有 `static const` 成员在 `.h` 中内联定义（`inline static` 或在配套 `.cpp` 中定义）
- 若使用 `.cpp`，需新建 `Source/cesium_dis/DIS/CesiumDISStyle.cpp`
- `GetForceColor()` / `GetForceTextColor()` 使用 `switch` 语句，与 `ACesiumDISEntityActor::GetForceColor()` 逻辑一致但返回 `FLinearColor`

### 2.4 `ACesiumDISEntityActor::GetForceColor()` 颜色修正

当前实现使用 **Green** 表示友军，需改为 **Blue** 以匹配 DIS 标准：

```cpp
FColor ACesiumDISEntityActor::GetForceColor() const
{
    if (VisualProfile.bOverrideForceColor)
    {
        return VisualProfile.ForceColorOverride;
    }

    switch (static_cast<uint8>(ForceID))
    {
    case 1: case 4:  return FColor(51, 115, 230);   // Blue (友方)
    case 2: case 5:  return FColor(204, 51, 51);    // Red (敌方)
    case 3: case 6:  return FColor(204, 191, 51);   // Yellow (中立)
    default:         return FColor(191, 191, 191);  // White (未知)
    }
}
```

**影响**：3D 世界中实体标签文字颜色、列表色条颜色、详情面板色标头颜色将统一使用 Blue 表示友军。

---

## 3. Section 2：3D 实体标签 Widget 设计

### 3.1 问题分析

当前使用 `UTextRenderComponent` 显示实体标识：

- **缺点 1**：无法绘制半透明矩形背景
- **缺点 2**：每帧在 `UpdateLabel()` 中手动计算相机四元数旋转实现 Billboard（约 30 行代码）
- **缺点 3**：文字颜色单一，无法在同一标签中混合阵营色 + 白色

### 3.2 方案：`UWidgetComponent` + `EWidgetSpace::Screen`

用 `UWidgetComponent` 替代 `UTextRenderComponent`：

- **`EWidgetSpace::Screen`** 自带 Billboard 效果，自动始终面向屏幕，**无需手动旋转代码**
- **`UUserWidget` 子类**：在 C++ 中构建 Slate 树，包含半透明阵营色背景矩形 + 白色等宽文字
- **Draw Size**：根据相机距离动态调整（保留当前 `UpdateLabel()` 中的距离缩放逻辑）

### 3.3 新建文件：`CesiumDISEntityLabelWidget.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CesiumDISEntityLabelWidget.generated.h"

UCLASS()
class CESIUM_DIS_API UCesiumDISEntityLabelWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetLabelText(const FString& Text);
    void SetForceID(uint8 InForceID);
    void SetForceColor(const FLinearColor& Color);

protected:
    virtual void NativeConstruct() override;

private:
    void RebuildStyle();

    FString LabelText;
    uint8 ForceIDRaw = 0;
    FLinearColor ForceColor = FLinearColor::White;
};
```

### 3.4 新建文件：`CesiumDISEntityLabelWidget.cpp`

**Slate 树结构**：

```
UUserWidget (Root)
└─ SOverlay
   ├─ Slot[0]: SBorder (半透明阵营色背景, 圆角=2px, Padding=8,3)
   │   .BorderBackgroundColor = ForceColor with alpha 0.65
   │   .Padding = FMargin(8, 3, 8, 3)
   └─ Slot[1]: STextBlock (白色等宽文字)
       .Text = LabelText
       .ColorAndOpacity = White
       .Font = Mono 11
```

```cpp
#include "CesiumDISEntityLabelWidget.h"
#include "CesiumDISStyle.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/Overlay.h"

void UCesiumDISEntityLabelWidget::NativeConstruct()
{
    Super::NativeConstruct();
    RebuildStyle();
}

void UCesiumDISEntityLabelWidget::SetLabelText(const FString& Text)
{
    LabelText = Text;
    if (UTextBlock* TextBlock = Cast<UTextBlock>(GetWidgetFromName(TEXT("LabelTextBlock"))))
    {
        TextBlock->SetText(FText::FromString(Text));
    }
}

void UCesiumDISEntityLabelWidget::SetForceID(uint8 InForceID)
{
    ForceIDRaw = InForceID;
    ForceColor = CesiumDISStyle::GetForceColor(InForceID);
    RebuildStyle();
}

void UCesiumDISEntityLabelWidget::RebuildStyle()
{
    // Apply force color as background with alpha
    if (UBorder* Border = Cast<UBorder>(GetWidgetFromName(TEXT("BackgroundBorder"))))
    {
        FLinearColor BgColor = ForceColor;
        BgColor.A = 0.65f;
        Border->SetBrushColor(BgColor);
    }
}
```

> **替代方案（纯 Slate，无需 UMG 资产）**：如果 `UUserWidget` 需要蓝图资产，可改为在 `UWidgetComponent` 中直接设置 `SWidget`：

```cpp
// 在 CesiumDISEntityActor 中直接设置 WidgetComponent 的 Slate Widget
LabelWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
LabelWidgetComponent->SetDrawSize(FVector2D(200, 30));
// 通过 SetSlateWidget() 或自定义 UUserWidget 设置内容
```

### 3.5 `ACesiumDISEntityActor` 改造

**头文件变更**：

```cpp
// 移除
// class UTextRenderComponent;
// UPROPERTY(...) TObjectPtr<UTextRenderComponent> Label;

// 新增
class UWidgetComponent;
class UCesiumDISEntityLabelWidget;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
TObjectPtr<UWidgetComponent> LabelWidgetComponent;
```

**构造函数变更**：

```cpp
// 移除 UTextRenderComponent 创建代码
// 新增 UWidgetComponent 创建
LabelWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("LabelWidget"));
LabelWidgetComponent->SetupAttachment(Root);
LabelWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
LabelWidgetComponent->SetDrawSize(FVector2D(220.0f, 32.0f));
LabelWidgetComponent->SetVisibility(false);
LabelWidgetComponent->SetCastShadow(false);

// 设置 Widget Class（C++ UUserWidget 不需要蓝图资产）
LabelWidgetComponent->SetWidgetClass(UCesiumDISEntityLabelWidget::StaticClass());
```

**`UpdateLabel()` 简化**：

```cpp
void ACesiumDISEntityActor::UpdateLabel()
{
    if (!LabelWidgetComponent)
    {
        return;
    }

    // Update text and force color on the widget
    if (UCesiumDISEntityLabelWidget* LabelWidget = Cast<UCesiumDISEntityLabelWidget>(LabelWidgetComponent->GetUserWidgetObject()))
    {
        const FString EntityName = Marking.IsEmpty()
            ? FString::Printf(TEXT("%d:%d:%d"), EntityID.Site, EntityID.Application, EntityID.Entity)
            : Marking;
        LabelWidget->SetLabelText(EntityName);
        LabelWidget->SetForceID(static_cast<uint8>(ForceID));
    }

    // Dynamic size: scale DrawSize based on camera distance
    if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
    {
        if (APlayerCameraManager* CameraManager = PC ? PC->PlayerCameraManager : nullptr)
        {
            const float Distance = FMath::Max(
                FVector::Distance(CameraManager->GetCameraLocation(),
                                  LabelWidgetComponent->GetComponentLocation()), 1.0f);
            constexpr float ReferenceDistance = 5000.0f;
            const float ScaleFactor = FMath::Clamp(Distance / ReferenceDistance, 0.5f, 3.0f);
            LabelWidgetComponent->SetDrawSize(FVector2D(220.0f * ScaleFactor, 32.0f * ScaleFactor));
        }
    }

    // EWidgetSpace::Screen handles billboard rotation automatically — NO manual rotation code needed
}
```

**移除的代码**：

- 构造函数中 `UTextRenderComponent` 创建（约 7 行）
- `UpdateLabel()` 中手动 Billboard 旋转计算（约 15 行：相机四元数、逆 Actor 四元数、FlipQuat 等）
- `#include "Components/TextRenderComponent.h"`

**新增依赖**：

- `#include "Components/WidgetComponent.h"`（模块 `UMG` 已在 Build.cs 中）

### 3.6 标签可见性逻辑

与当前逻辑一致，不受 Widget 替换影响：

- `bShowLabels` 控制可见性
- `ApplyCameraViewMode(Focus)` 隐藏当前焦点实体标签
- `ApplyCameraViewMode(FreeFlying)` 恢复标签

```cpp
void ACesiumDISEntityActor::SetVisualizationOptions(bool bInShowLabels, bool bInShowIcons, bool bInShowTrails, int32 MaxTrailPoints)
{
    bShowTrails = bInShowTrails;
    bShowLabels = bInShowLabels;
    if (LabelWidgetComponent)
    {
        const bool bShouldShow = bShowLabels && CurrentCameraViewMode != ECesiumDISEntityViewMode::Focus;
        LabelWidgetComponent->SetVisibility(bShouldShow);
    }
}
```

### 3.7 `ApplyVisualProfile()` 更新

```cpp
if (LabelWidgetComponent)
{
    LabelWidgetComponent->SetRelativeLocation(VisualProfile.LabelOffset);
}
```

---

## 4. Section 3：实体列表与详情面板重构

### 4.1 当前问题分析

| 面板 | 当前状态 | 问题 |
|------|----------|------|
| **实体列表** | `SListView` + 单行 `STextBlock`（Mono 12） | 无阵营色条，行高紧凑无分隔，选中仅琥珀色背景，按钮为默认 UE 样式 |
| **选中详情** | 单个 `STextBlock` + `MakeSelectedEntityPanelText()` 纯文本堆叠 | 无结构化布局，无阵营色标，无字段标签/值分列，视觉层次为零 |
| **状态面板** | 单行 `STextBlock`（Bold 13）白色字 | 缺少状态指示色（监听/停止/警告），无图标或色块 |
| **选项面板** | 英文标签 + 默认 `SEditableTextBox` / `SButton` | 缺乏统一军事风格，按钮无色区分 |
| **`FEntityListItemData`** | 无 `ForceID` 字段 | 关键缺失：无法在列表行中显示阵营色条 |

### 4.2 `FEntityListItemData` 数据结构增强

```cpp
struct FEntityListItemData
{
    FEntityID EntityID;
    FString Marking;
    FString DisIdText;
    float SpeedMps = 0.0f;
    FString MovementModeText;
    float SecondsSinceUpdate = 0.0f;
    FString MappedClassName;
    bool bIsSelected = false;

    // === 新增字段 ===
    uint8 ForceIDRaw = 0;       // 原始 ForceID 值（用于色条颜色查找）
    FString ForceText;          // 阵营中文文本（友方/敌方/中立/未知）
    FString EntityTypeText;     // 实体类型文本（如 1.2.0.1.0.0.0）
};
```

在 `RefreshEntityListItems()` 中填充新字段：

```cpp
Item->ForceIDRaw = static_cast<uint8>(LastEntityStatePdus.FindRef(Pair.Key).ForceID);
Item->ForceText = Data.ForceText;
Item->EntityTypeText = Data.EntityTypeText;
```

### 4.3 实体列表行 Widget 重构（`HandleGenerateEntityListRow`）

**目标布局**：

```
┌─┬────────────────────────────────────────────────────────┐
│█│ > F22-EAGLE-01    1:2:300   340.2 m/s  航位推算  0.3s  │
│█│   F-15C Eagle                                           │
└─┴────────────────────────────────────────────────────────┘
  ↑ 阵营色条（4px宽，按 ForceID 着色）
```

**行 Widget 结构**：

```
STableRow
└─ SBorder (行背景: 选中=琥珀半透明, 未选=透明)
   └─ SHorizontalBox
      ├─ Slot[0]: SBox (WidthOverride=4.0f)  ← 阵营色条
      │   └─ SBorder (BackgroundColor = ForceColor)
      └─ Slot[1]: SVerticalBox (Padding=6,2)
         ├─ Slot[0]: STextBlock (主行: Marking + DIS ID + 速度 + 模式 + 更新时间)
         │   Font = Mono 12, Color = 选中 ? 琥珀 : 按阵营着色
         └─ Slot[1]: STextBlock (副行: 映射资源名 + 实体类型)
              Font = Mono 10, Color = 暗灰 (0.5, 0.55, 0.48)
```

**阵营色条颜色映射**：

```cpp
FLinearColor ForceBarColor = CesiumDISStyle::GetForceColor(Item->ForceIDRaw);
FLinearColor TextColor = Item->bIsSelected
    ? CesiumDISStyle::Amber
    : CesiumDISStyle::GetForceTextColor(Item->ForceIDRaw);
```

**主行格式字符串**：

```cpp
FString::Printf(TEXT("%s %-16s %-12s %7.1f m/s  %-8s  %5.1fs"),
    Item->bIsSelected ? TEXT("▶") : TEXT(" "),
    *Item->Marking.Left(16),
    *Item->DisIdText,
    Item->SpeedMps,
    *Item->MovementModeText,
    Item->SecondsSinceUpdate);
```

**副行格式**：

```cpp
FString::Printf(TEXT("%s  |  %s"),
    *Item->MappedClassName,
    *Item->EntityTypeText);
```

### 4.4 实体列表面板容器优化（`CreateEntitiesPanel`）

**变更点**：

1. **面板标题行**：加入实时实体计数

```cpp
SNew(STextBlock)
.Text_Lambda([this]() {
    return FText::FromString(FString::Printf(
        TEXT("▣ DIS 实体列表  [N=%d]"), EntityActors.Num()));
})
.ColorAndOpacity(CesiumDISStyle::TacticalGreen)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
```

2. **面板边框**：添加 1px 暗绿描边

```cpp
SNew(SBorder)
.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
.BorderBackgroundColor(CesiumDISStyle::PanelBorder)
.Padding(1.0f)
[
    SNew(SCesiumDISInputBlocker)
    .BackgroundColor(CesiumDISStyle::PanelDark)
    .Padding(12.0f)
    [...]
]
```

3. **按钮战术风格化**：

| 按钮 | 文字色 | 说明 |
|------|--------|------|
| 选择下一个 (M) | Amber | 琥珀 |
| 聚焦单位 (F) | Amber | 琥珀 |
| 自由视角 (N) | TacticalGreen | 绿 |
| 取消选中 | DimText | 灰 |

所有按钮统一 `Mono 11` 字体，`Padding(8,4)`，暗底。

### 4.5 选中实体详情面板重构（`ShowSelectedEntityPanel`）

**目标布局**：

```
┌─ 选中单位详情 ──────────────────────────────┐
│ █ 友方  F22-EAGLE-01                        │  ← 色标头
│ F-15C Eagle | 1:2:300                       │
├─────────────────────────────────────────────┤
│ 相机模式    │ Focus                         │
│ DIS ID      │ 1:2:300                       │
│ 阵营        │ 友方 (ForceID=1)              │
│ 实体类型    │ 1.2.0.1.0.0.0                 │
│ 映射资源    │ F-15C Eagle                    │
│ 速度        │ 340.2 m/s                      │
│ 航向/俯仰   │ 090.0 / 2.0 / -5.0 deg        │
│ 经纬高      │ 39.92°N 116.39°E  Alt 8000m   │
│ ECEF        │ X:...  Y:...  Z:...           │
│ 最后PDU     │ 0.32s 前                       │
└─────────────────────────────────────────────┘
```

**面板 Widget 树**：

```
SOverlay
└─ SBox (WidthOverride=560)
   └─ SBorder (1px PanelBorder 描边)
      └─ SCesiumDISInputBlocker (PanelDark)
         └─ SVerticalBox
            ├─ Slot: 标题行 (SHorizontalBox)
            │   ├─ SBox (4px 阵营色条)
            │   └─ STextBlock ("选中单位详情" Bold 14, TacticalGreen)
            │
            ├─ Slot: 阵营信息行 (SHorizontalBox)
            │   ├─ STextBlock (ForceText, Bold 13, ForceColor)
            │   └─ STextBlock (Marking, Mono 13, White)
            │
            ├─ Slot: 分隔线 (SBorder, 1px, 暗绿)
            │
            └─ Slot: 详情网格 (SVerticalBox, 每行=SHorizontalBox)
               ├─ Row: [标签 110px] [值 Fill]
               ├─ Row: ...
               └─ ...
```

**详情行生成辅助函数**：

```cpp
static TSharedRef<SWidget> MakeDetailRow(
    const FString& Label,
    const FText& Value,
    const FSlateColor& ValueColor = CesiumDISStyle::TacticalGreen)
{
    return SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
          .Padding(FMargin(0.0f, 2.0f, 12.0f, 2.0f))
          [
              SNew(SBox).WidthOverride(110.0f)
              [
                  SNew(STextBlock)
                  .Text(FText::FromString(Label))
                  .ColorAndOpacity(CesiumDISStyle::DimText)
                  .Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
              ]
          ]
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
          [
              SNew(STextBlock)
              .Text(Value)
              .ColorAndOpacity(ValueColor)
              .Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
          ];
}
```

**动态数据更新**：由于 `ShowSelectedEntityPanel()` 在选中时创建一次面板，后续数据更新通过 `_Lambda` 动态绑定。`MakeSelectedEntityPanelText()` 方法将被**移除**。

**详情面板字段列表**：

| 标签 | 值来源 | 特殊色条件 |
|------|--------|-----------|
| 相机模式 | `CesiumDISEntityViewModeToText(CameraRig->GetViewMode())` | — |
| DIS ID | `Data.DisIdText` | — |
| 阵营 | `Data.ForceText + "(ForceID=" + ForceIDRaw + ")"` | ForceColor |
| 实体类型 | `Data.EntityTypeText` | — |
| 映射资源 | `Data.MappedClassName` | — |
| 速度 | `Data.SpeedMetersPerSecond` m/s | — |
| 航向/俯仰/横滚 | Heading / Pitch / Roll deg | — |
| 经纬高 | `Data.LlaSummaryText` | — |
| ECEF | `Data.EcefSummaryText` | — |
| 最后PDU | `Data.SecondsSinceUpdate`s 前 | > 5s → WarningRed |

### 4.6 状态面板战术风格增强

**改进点**：

1. **状态指示灯**：8x8px 色块，监听=绿，停止=灰
2. **文字色**：从纯白改为战术绿 `(0.84, 0.92, 0.80)`
3. **字体**：从 Bold 13 改为 Mono 12
4. **面板背景**：从 40% 黑改为 88% PanelDark + 1px 暗绿描边

```cpp
StatusPanelWidget =
    SNew(SOverlay)
    + SOverlay::Slot()
    .HAlign(HAlign_Left).VAlign(VAlign_Top)
    .Padding(FMargin(2.0f))
    [
        SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(CesiumDISStyle::PanelBorder)
        .Padding(1.0f)
        [
            SNew(SCesiumDISInputBlocker)
            .BackgroundColor(FLinearColor(0.02f, 0.025f, 0.02f, 0.88f))
            .Padding(16.0f, 6.0f, 16.0f, 6.0f)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [
                    SNew(SBox).WidthOverride(8.0f).HeightOverride(8.0f)
                    [
                        SNew(SBorder)
                        .BorderBackgroundColor_Lambda([WeakThis]() {
                            return WeakThis.IsValid() && WeakThis->GetStatusSnapshot().bListening
                                ? CesiumDISStyle::TacticalGreen
                                : CesiumDISStyle::DimText;
                        })
                    ]
                ]
                + SHorizontalBox::Slot().FillWidth(1.0f).Padding(8, 0, 0, 0)
                [
                    SNew(STextBlock)
                    .Text_Lambda(MakeStatusText)
                    .ColorAndOpacity(FSlateColor(FLinearColor(0.84f, 0.92f, 0.80f, 1.0f)))
                    .Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
                ]
            ]
        ]
    ];
```

### 4.7 选项面板战术风格增强

**改进点**：

1. **标题**：`DIS OPTIONS` → `▣ DIS 作战配置`
2. **字段标签**：英文标签旁加中文注释（如 `Receive IP (接收地址)`）
3. **按钮色分**：

| 按钮 | 文字色 | 说明 |
|------|--------|------|
| Start Capture | TacticalGreen | 绿 |
| Stop Capture | WarningRed | 红 |
| Restart | Amber | 琥珀 |
| Clear Entities | DimText | 灰 |
| Hide Options | DimText | 灰 |

4. **输入框样式**：暗底 + 战术绿光标色
5. **面板边框**：1px 暗绿描边（与实体面板统一）

### 4.8 `ForceIdToChineseText()` 统一

当前 `FCesiumDISEntityHudData::ForceIdToChineseText()` 返回 "友方/敌方/中立/其他"，需改为与 `CesiumDISStyle::GetForceText()` 一致，返回 "友方/敌方/中立/未知"。

```cpp
static FString ForceIdToChineseText(EForceID ForceID)
{
    switch (static_cast<uint8>(ForceID))
    {
    case 1: case 4: return TEXT("友方");
    case 2: case 5: return TEXT("敌方");
    case 3: case 6: return TEXT("中立");
    default:        return TEXT("未知");
    }
}
```

> **注意**：当前实现仅检查 case 1/2/3，遗漏了 4/5/6。修正后 4/5/6 也会正确映射。需要同步更新自动化测试 `CesiumDISEntityHudDataTests.cpp` 中对 ForceID=4/5/6 的验证。

---

## 5. Section 4：DIS 目录结构重组

### 5.1 当前问题

`Source/cesium_dis/DIS/` 目录下有 34 个文件全部扁平放置，难以快速定位和维护。

### 5.2 目标目录结构

```
DIS/
├── Core/                    # 游戏框架、Demo 管理器、全局设置
│   ├── CesiumDISGameMode.h/cpp
│   ├── CesiumDISDemoManager.h/cpp
│   └── CesiumDISSettings.h
│
├── Entity/                  # 实体 Actor、视觉配置、标签 Widget、轨迹
│   ├── CesiumDISEntityActor.h/cpp
│   ├── CesiumDISEntityCatalog.h/cpp
│   ├── CesiumDISEntityHudData.h
│   ├── CesiumDISEntityVisualSettings.h/cpp
│   ├── CesiumDISVisualProfile.h
│   ├── CesiumDISEntityLabelWidget.h/cpp        (新增)
│   ├── CesiumDISTrailComponent.h/cpp
│   ├── DISSmoothEntityActor.h/cpp               (legacy)
│   └── DISVisualizationManager.h/cpp           (legacy)
│
├── Network/                 # PDU 路由、网络子系统、状态转换
│   ├── CesiumDISNetworkSubsystem.h/cpp
│   ├── CesiumDISNetworkTypes.h
│   ├── CesiumDISPduRouter.h/cpp
│   ├── CesiumDISReceiveComponent.h/cpp
│   └── CesiumDISStateConverter.h/cpp
│
├── Camera/                  # 相机机臂组件与类型
│   ├── CesiumDISCameraRigComponent.h/cpp
│   └── CesiumDISCameraTypes.h
│
├── UI/                      # 风格常量、状态 Widget、状态类型
│   ├── CesiumDISStyle.h/cpp                    (新增)
│   ├── CesiumDISStatusWidget.h/cpp
│   └── CesiumDISStatusTypes.h
│
└── Utils/                   # 地理工具
    └── CesiumDISGeoUtils.h/cpp
```

### 5.3 实现策略

#### 5.3.1 Build.cs 更新

在 `cesium_dis.Build.cs` 中将 `PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS"))` 替换为子目录路径列表：

```csharp
PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Core"));
PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Entity"));
PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Network"));
PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Camera"));
PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "UI"));
PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Utils"));
```

#### 5.3.2 Include 路径变更规则

**DIS 内部文件**：当前使用无前缀 include（如 `#include "CesiumDISEntityActor.h"`），由于所有子目录都被添加到 `PublicIncludePaths`，编译器会在所有子目录中搜索头文件，因此**DIS 内部 include 无需修改**。

**Tests 目录文件**：当前使用 `DIS/` 前缀 include（如 `#include "DIS/CesiumDISXxx.h"`），移动文件后此路径失效。需将所有 `#include "DIS/..."` 改为 `#include "..."`（无前缀）：

| 测试文件 | 旧 include | 新 include |
|---------|-----------|-----------|
| `CesiumDISCameraModeTests.cpp` | `#include "DIS/CesiumDISCameraTypes.h"` | `#include "CesiumDISCameraTypes.h"` |
| `CesiumDISCameraModeTests.cpp` | `#include "DIS/CesiumDISCameraRigComponent.h"` | `#include "CesiumDISCameraRigComponent.h"` |
| `CesiumDISEntityCatalogTests.cpp` | `#include "DIS/CesiumDISEntityCatalog.h"` | `#include "CesiumDISEntityCatalog.h"` |
| `CesiumDISEntityHudDataTests.cpp` | `#include "DIS/CesiumDISEntityHudData.h"` | `#include "CesiumDISEntityHudData.h"` |
| `CesiumDISEntityVisualSettingsTests.cpp` | `#include "DIS/CesiumDISEntityVisualSettings.h"` | `#include "CesiumDISEntityVisualSettings.h"` |
| `CesiumDISEntityVisualSettingsTests.cpp` | `#include "DIS/CesiumDISVisualProfile.h"` | `#include "CesiumDISVisualProfile.h"` |
| `CesiumDISGeoUtilsTests.cpp` | `#include "DIS/CesiumDISGeoUtils.h"` | `#include "CesiumDISGeoUtils.h"` |
| `CesiumDISNetworkTypesTests.cpp` | `#include "DIS/CesiumDISNetworkTypes.h"` | `#include "CesiumDISNetworkTypes.h"` |
| `CesiumDISPduRouterTests.cpp` | `#include "DIS/CesiumDISPduRouter.h"` | `#include "CesiumDISPduRouter.h"` |
| `CesiumDISReceiveComponentTests.cpp` | `#include "DIS/CesiumDISReceiveComponent.h"` | `#include "CesiumDISReceiveComponent.h"` |
| `CesiumDISSettingsTests.cpp` | `#include "DIS/CesiumDISSettings.h"` | `#include "CesiumDISSettings.h"` |
| `CesiumDISStateConverterTests.cpp` | `#include "DIS/CesiumDISStateConverter.h"` | `#include "CesiumDISStateConverter.h"` |
| `CesiumDISTrailComponentTests.cpp` | `#include "DIS/CesiumDISTrailComponent.h"` | `#include "CesiumDISTrailComponent.h"` |

#### 5.3.3 文件移动操作

使用 `git mv` 保留 git 历史。共 34 个文件移动到 6 个子目录。

#### 5.3.4 UE Header Tool 考量

- `.generated.h` 文件由 UHT 自动生成在与源 `.h` 相同的目录中
- 移动源文件后，需清理 `Intermediate/` 目录并重新生成项目文件
- 清理命令：删除 `Intermediate/ProjectFiles/` 和 `Intermediate/ShaderAutogen/`

#### 5.3.5 执行顺序

目录重组应在 UI 增强之前作为**独立步骤**执行，以隔离潜在的编译问题：

1. 创建 6 个子目录
2. `git mv` 移动 34 个文件
3. 更新 `Build.cs`
4. 更新 13 个 Test 文件的 include
5. 清理 `Intermediate/`
6. 编译验证
7. 运行自动化测试验证

---

## 6. 变更影响范围

| 文件 | 变更类型 | 说明 |
|------|----------|------|
| `Source/cesium_dis/DIS/UI/CesiumDISStyle.h` | **新增** | 颜色常量与阵营辅助函数 |
| `Source/cesium_dis/DIS/UI/CesiumDISStyle.cpp` | **新增** | 静态成员定义和函数实现 |
| `Source/cesium_dis/DIS/Entity/CesiumDISEntityLabelWidget.h` | **新增** | UUserWidget 子类声明 |
| `Source/cesium_dis/DIS/Entity/CesiumDISEntityLabelWidget.cpp` | **新增** | UUserWidget 实现 |
| `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h` | 修改 | `UTextRenderComponent` → `UWidgetComponent`；移除 `UTextRenderComponent` 前置声明 |
| `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.cpp` | 修改 | 构造函数替换组件；`UpdateLabel()` 简化；`GetForceColor()` 颜色修正；`ApplyVisualProfile()` 更新；`SetVisualizationOptions()` 更新 |
| `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h` | 修改 | `FEntityListItemData` 新增 3 字段 |
| `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp` | 修改 | `HandleGenerateEntityListRow` 重构；`CreateEntitiesPanel` 样式；`ShowSelectedEntityPanel` 重构；`CreateStatusPanel` 样式；`CreateOptionsPanel` 样式；`RefreshEntityListItems` 填充新字段；移除 `MakeSelectedEntityPanelText` |
| `Source/cesium_dis/DIS/Entity/CesiumDISEntityHudData.h` | 修改 | `ForceIdToChineseText()` 补全 4/5/6 + "未知" |
| `Source/cesium_dis/Private/Tests/CesiumDISEntityHudDataTests.cpp` | 修改 | 补充 ForceID=4/5/6 测试用例 |
| `Source/cesium_dis/cesium_dis.Build.cs` | 修改 | 更新 `PublicIncludePaths` 为 6 个子目录 |
| `Source/cesium_dis/Private/Tests/*.cpp` (13 个文件) | 修改 | include 路径从 `DIS/Xxx.h` → `Xxx.h` |
| `Source/cesium_dis/DIS/**` (34 个文件) | **移动** | 从扁平 DIS/ 移动到 6 个子目录 |

### 6.1 不变项

- `SListView` 的事件绑定（`OnGenerateRow` / `OnSelectionChanged`）逻辑不变
- `RefreshEntityListItems()` 的增删检测逻辑不变
- 按钮回调函数签名不变
- 键盘快捷键绑定不变
- `SCesiumDISInputBlocker` 输入拦截机制不变
- `UCesiumDISCameraRigComponent` 视角模式逻辑不变
- `FCesiumDISVisualProfile` 结构不变

---

## 7. 风险与缓解

| 风险 | 影响 | 缓解 |
|------|------|------|
| `UWidgetComponent` 在 `EWidgetSpace::Screen` 下可能遮挡其他 UI | 中 | DrawSize 控制较小，且仅在世界空间渲染 |
| `UUserWidget` 无蓝图资产时 `NativeConstruct` 是否被调用 | 中 | 若不调用，改为在 `InitializeFromEntityState` 中手动调用 `RebuildStyle()` |
| `SButton` 的 `ButtonColorAndOpacity` 在不同 UE 版本行为差异 | 低 | UE 5.7 已确认支持 |
| `ForceIdToChineseText` 修改影响现有测试 | 低 | 同步更新测试文件 |
| `UTextRenderComponent` 移除后，序列化引用可能残留 | 低 | 确保在构造函数中替换，旧蓝图引用会在加载时自动修复 |
| 目录移动后 UHT 生成的 `.generated.h` 路径变化 | 中 | 清理 `Intermediate/` 目录后重新编译 |
| `git mv` 后蓝图资产引用路径变化 | 低 | UE 使用类名而非文件路径进行反射引用，移动不影响蓝图 |
| 大量文件移动导致 diff 难以审查 | 中 | 目录移动作为独立 commit，与 UI 代码变更分开 |

---

## 8. 验收标准

1. **编译通过**：`Build.bat cesium_disEditor Win64 Development` 无错误
2. **自动化测试通过**：`Automation RunTests cesium_dis.DIS` 全绿
3. **视觉验证**（PIE）：
   - 3D 标签显示半透明阵营色背景 + 白色等宽文字，自动面向相机
   - 实体列表行左侧有阵营色条，双行布局
   - 选中详情面板呈结构化键值对网格 + 阵营色标头
   - 状态面板有状态指示灯
   - 选项面板按钮按功能色分
   - 友军=蓝色，敌军=红色，中立=黄色，未知=白色
4. **功能不退化**：
   - 列表点击选中正常
   - 聚焦/自由视角/取消选中正常
   - 选项面板 Start/Stop/Restart/Clear 正常
   - 快捷键 N/M/F/O 正常
5. **目录结构**：
   - DIS/ 下不再有直接放置的 .h/.cpp 文件
   - 6 个子目录各司其职，文件分类合理
   - git history 保留（使用 git mv）

## 9. 实施顺序

1. **Step 1**：目录重组（Section 4）——独立 commit，编译验证
2. **Step 2**：颜色常量与阵营方案（Section 1）——新建 `CesiumDISStyle.h/cpp`
3. **Step 3**：3D 实体标签 Widget（Section 2）——新建 `CesiumDISEntityLabelWidget`，改造 `CesiumDISEntityActor`
4. **Step 4**：UI 面板重构（Section 3）——改造 `CesiumDISDemoManager` 各面板
5. **Step 5**：`ForceIdToChineseText` 修正 + 测试更新
6. **Step 6**：编译 + 自动化测试 + PIE 视觉验证
