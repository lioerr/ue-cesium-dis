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
    static const FLinearColor StatusText;       // (0.84, 0.92, 0.80, 1.0) — status panel text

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

    // ===== Main Menu =====
    static const FLinearColor MainMenuOverlay;      // (0.02, 0.04, 0.03, 0.48)
    static const FLinearColor MainMenuTitle;        // (0.96, 0.97, 0.94, 1)
    static const FLinearColor MainMenuEyebrow;      // (0.63, 0.75, 0.59, 0.4)
    static const FLinearColor MainMenuCategoryDim;  // (0.75, 0.82, 0.71, 0.28)
    static const FLinearColor MainMenuCategoryOn;   // (0.94, 0.90, 0.75, 1)
    static const FLinearColor MainMenuRowHover;     // (1, 1, 1, 0.035)
    static const FLinearColor MainMenuValue;        // (0.83, 0.69, 0.31, 0.85)
    static const FLinearColor MainMenuHint;         // (0.59, 0.67, 0.55, 0.28)
    static constexpr float MainMenuBlurStrength = 28.f;
    static constexpr float MainMenuContentWidthFraction = 0.88f;
    static constexpr float MainMenuContentMaxWidth = 1280.f;
};
