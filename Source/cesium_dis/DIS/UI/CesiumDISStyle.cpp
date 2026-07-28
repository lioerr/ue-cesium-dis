// 包含对应的头文件
#include "CesiumDISStyle.h"

// ===== 面板颜色定义 =====
const FLinearColor CesiumDISStyle::PanelDark(0.025f, 0.027f, 0.024f, 0.95f);      // 深绿黑色面板背景
const FLinearColor CesiumDISStyle::PanelBorder(0.10f, 0.16f, 0.12f, 0.60f);       // 深绿色边框

// ===== 文字颜色定义 =====
const FLinearColor CesiumDISStyle::TacticalGreen(0.45f, 0.63f, 0.40f, 1.0f);     // 战术绿
const FLinearColor CesiumDISStyle::Amber(0.85f, 0.65f, 0.20f, 1.0f);              // 琥珀色（选中高亮）
const FLinearColor CesiumDISStyle::DimText(0.50f, 0.55f, 0.48f, 1.0f);            // 暗灰绿（次要文字）
const FLinearColor CesiumDISStyle::WarningRed(0.80f, 0.25f, 0.20f, 1.0f);         // 警告红
const FLinearColor CesiumDISStyle::White(1.0f, 1.0f, 1.0f, 1.0f);                 // 白色
const FLinearColor CesiumDISStyle::StatusText(0.84f, 0.92f, 0.80f, 1.0f);         // 浅绿白（状态文字）

// ===== 势力颜色定义（背景/颜色条） =====
const FLinearColor CesiumDISStyle::ForceFriendly(0.20f, 0.45f, 0.90f, 1.0f);     // 友方-蓝色
const FLinearColor CesiumDISStyle::ForceHostile(0.80f, 0.20f, 0.20f, 1.0f);       // 敌方-红色
const FLinearColor CesiumDISStyle::ForceNeutral(0.80f, 0.75f, 0.20f, 1.0f);       // 中立方-黄色
const FLinearColor CesiumDISStyle::ForceUnknown(0.75f, 0.75f, 0.75f, 1.0f);       // 未知-灰色

// ===== 势力颜色定义（文字 — 更亮以提高可读性） =====
const FLinearColor CesiumDISStyle::ForceFriendlyText(0.40f, 0.65f, 1.00f, 1.0f);  // 友方文字-亮蓝
const FLinearColor CesiumDISStyle::ForceHostileText(1.00f, 0.40f, 0.40f, 1.0f);   // 敌方文字-亮红
const FLinearColor CesiumDISStyle::ForceNeutralText(1.00f, 0.95f, 0.40f, 1.0f);   // 中立方文字-亮黄
const FLinearColor CesiumDISStyle::ForceUnknownText(0.85f, 0.85f, 0.85f, 1.0f);   // 未知文字-亮灰

// ===== 主菜单专用颜色定义 =====
const FLinearColor CesiumDISStyle::MainMenuOverlay(0.02f, 0.04f, 0.03f, 0.48f);   // 遮罩背景
const FLinearColor CesiumDISStyle::MainMenuTitle(0.96f, 0.97f, 0.94f, 1.0f);      // 标题色
const FLinearColor CesiumDISStyle::MainMenuEyebrow(0.63f, 0.75f, 0.59f, 0.4f);    // 副标题色
const FLinearColor CesiumDISStyle::MainMenuCategoryDim(0.75f, 0.82f, 0.71f, 0.28f); // 未选中分类色
const FLinearColor CesiumDISStyle::MainMenuCategoryOn(0.94f, 0.90f, 0.75f, 1.0f); // 选中分类色
const FLinearColor CesiumDISStyle::MainMenuRowHover(1.0f, 1.0f, 1.0f, 0.035f);    // 行悬停色
const FLinearColor CesiumDISStyle::MainMenuValue(0.83f, 0.69f, 0.31f, 0.85f);     // 值文字色
const FLinearColor CesiumDISStyle::MainMenuHint(0.59f, 0.67f, 0.55f, 0.28f);      // 提示色

// ===== 势力颜色查询函数 =====

// 根据 ForceID 返回势力背景/颜色条颜色
FLinearColor CesiumDISStyle::GetForceColor(uint8 ForceID)
{
    switch (ForceID)
    {
    case 1: case 4:  return ForceFriendly;   // ForceID 1/4 = 友方，返回蓝色
    case 2: case 5:  return ForceHostile;     // ForceID 2/5 = 敌方，返回红色
    case 3: case 6:  return ForceNeutral;     // ForceID 3/6 = 中立方，返回黄色
    default:         return ForceUnknown;     // 其他 = 未知，返回灰色
    }
}

// 根据 ForceID 返回势力文字颜色（更亮的变体）
FLinearColor CesiumDISStyle::GetForceTextColor(uint8 ForceID)
{
    switch (ForceID)
    {
    case 1: case 4:  return ForceFriendlyText;  // 友方文字色
    case 2: case 5:  return ForceHostileText;    // 敌方文字色
    case 3: case 6:  return ForceNeutralText;    // 中立方文字色
    default:         return ForceUnknownText;    // 未知文字色
    }
}

// 根据 ForceID 返回中文势力名称
FString CesiumDISStyle::GetForceText(uint8 ForceID)
{
    switch (ForceID)
    {
    case 1: case 4:  return TEXT("友方");   // 友方
    case 2: case 5:  return TEXT("敌方");   // 敌方
    case 3: case 6:  return TEXT("中立");   // 中立方
    default:         return TEXT("未知");   // 未知
    }
}
