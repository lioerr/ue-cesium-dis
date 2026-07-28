// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"

/**
 * 军事战术 UI 样式常量集合
 * 所有面板和标签都引用这些颜色以保持视觉一致性
 * 采用军事风格的配色方案（深色背景 + 战术绿/琥珀色文字）
 */
struct CESIUM_DIS_API CesiumDISStyle
{
    // ===== 面板颜色 =====
    static const FLinearColor PanelDark;        // (0.025, 0.027, 0.024, 0.95) — 主面板背景色（深绿黑）
    static const FLinearColor PanelBorder;      // (0.10, 0.16, 0.12, 0.60) — 1像素边框色调（深绿）

    // ===== 文字颜色 =====
    static const FLinearColor TacticalGreen;    // (0.45, 0.63, 0.40, 1.0) — 主要文字颜色（战术绿）
    static const FLinearColor Amber;            // (0.85, 0.65, 0.20, 1.0) — 选中/高亮颜色（琥珀色）
    static const FLinearColor DimText;          // (0.50, 0.55, 0.48, 1.0) — 标签/次要文字颜色（暗灰绿）
    static const FLinearColor WarningRed;       // (0.80, 0.25, 0.20, 1.0) — 危险/过期数据颜色（警告红）
    static const FLinearColor White;            // (1.0, 1.0, 1.0, 1.0) — 高对比度文字颜色（白色）
    static const FLinearColor StatusText;       // (0.84, 0.92, 0.80, 1.0) — 状态面板文字颜色（浅绿白）

    // ===== 势力颜色（背景/颜色条） =====
    static const FLinearColor ForceFriendly;    // (0.20, 0.45, 0.90, 1.0) — 友方颜色（蓝色）
    static const FLinearColor ForceHostile;     // (0.80, 0.20, 0.20, 1.0) — 敌方颜色（红色）
    static const FLinearColor ForceNeutral;     // (0.80, 0.75, 0.20, 1.0) — 中立方颜色（黄色）
    static const FLinearColor ForceUnknown;     // (0.75, 0.75, 0.75, 1.0) — 未知势力颜色（灰色）

    // ===== 势力颜色（文字 — 更亮以提高可读性） =====
    static const FLinearColor ForceFriendlyText; // (0.40, 0.65, 1.00, 1.0) — 友方文字色（亮蓝）
    static const FLinearColor ForceHostileText;  // (1.00, 0.40, 0.40, 1.0) — 敌方文字色（亮红）
    static const FLinearColor ForceNeutralText;  // (1.00, 0.95, 0.40, 1.0) — 中立方文字色（亮黄）
    static const FLinearColor ForceUnknownText;  // (0.85, 0.85, 0.85, 1.0) — 未知势力文字色（亮灰）

    // ===== 势力颜色查询 =====

    /** 根据 ForceID 返回势力背景/颜色条颜色 */
    static FLinearColor GetForceColor(uint8 ForceID);

    /** 根据 ForceID 返回势力文字颜色（更亮的变体） */
    static FLinearColor GetForceTextColor(uint8 ForceID);

    /** 根据 ForceID 返回中文势力名称 */
    static FString GetForceText(uint8 ForceID);

    // ===== 主菜单专用颜色 =====
    static const FLinearColor MainMenuOverlay;      // (0.02, 0.04, 0.03, 0.48) — 主菜单遮罩背景色
    static const FLinearColor MainMenuTitle;        // (0.96, 0.97, 0.94, 1) — 主菜单标题颜色
    static const FLinearColor MainMenuEyebrow;      // (0.63, 0.75, 0.59, 0.4) — 主菜单副标题颜色
    static const FLinearColor MainMenuCategoryDim;  // (0.75, 0.82, 0.71, 0.28) — 未选中分类颜色
    static const FLinearColor MainMenuCategoryOn;   // (0.94, 0.90, 0.75, 1) — 选中分类颜色
    static const FLinearColor MainMenuRowHover;     // (1, 1, 1, 0.035) — 行悬停背景色
    static const FLinearColor MainMenuValue;        // (0.83, 0.69, 0.31, 0.85) — 设置值文字颜色
    static const FLinearColor MainMenuHint;         // (0.59, 0.67, 0.55, 0.28) — 提示文字颜色
    static constexpr float MainMenuBlurStrength = 28.f;              // 主菜单背景模糊强度
    static constexpr float MainMenuContentWidthFraction = 0.88f;     // 主菜单内容宽度占视口比例
    static constexpr float MainMenuContentMaxWidth = 1280.f;         // 主菜单内容最大宽度（像素）
};
