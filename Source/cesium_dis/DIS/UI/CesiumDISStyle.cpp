#include "CesiumDISStyle.h"

// ===== Panel Colors =====
const FLinearColor CesiumDISStyle::PanelDark(0.025f, 0.027f, 0.024f, 0.95f);
const FLinearColor CesiumDISStyle::PanelBorder(0.10f, 0.16f, 0.12f, 0.60f);

// ===== Text Colors =====
const FLinearColor CesiumDISStyle::TacticalGreen(0.45f, 0.63f, 0.40f, 1.0f);
const FLinearColor CesiumDISStyle::Amber(0.85f, 0.65f, 0.20f, 1.0f);
const FLinearColor CesiumDISStyle::DimText(0.50f, 0.55f, 0.48f, 1.0f);
const FLinearColor CesiumDISStyle::WarningRed(0.80f, 0.25f, 0.20f, 1.0f);
const FLinearColor CesiumDISStyle::White(1.0f, 1.0f, 1.0f, 1.0f);
const FLinearColor CesiumDISStyle::StatusText(0.84f, 0.92f, 0.80f, 1.0f);

// ===== Force Colors (Background / Bar) =====
const FLinearColor CesiumDISStyle::ForceFriendly(0.20f, 0.45f, 0.90f, 1.0f);
const FLinearColor CesiumDISStyle::ForceHostile(0.80f, 0.20f, 0.20f, 1.0f);
const FLinearColor CesiumDISStyle::ForceNeutral(0.80f, 0.75f, 0.20f, 1.0f);
const FLinearColor CesiumDISStyle::ForceUnknown(0.75f, 0.75f, 0.75f, 1.0f);

// ===== Force Colors (Text — brighter for readability) =====
const FLinearColor CesiumDISStyle::ForceFriendlyText(0.40f, 0.65f, 1.00f, 1.0f);
const FLinearColor CesiumDISStyle::ForceHostileText(1.00f, 0.40f, 0.40f, 1.0f);
const FLinearColor CesiumDISStyle::ForceNeutralText(1.00f, 0.95f, 0.40f, 1.0f);
const FLinearColor CesiumDISStyle::ForceUnknownText(0.85f, 0.85f, 0.85f, 1.0f);

// ===== Main Menu =====
const FLinearColor CesiumDISStyle::MainMenuOverlay(0.02f, 0.04f, 0.03f, 0.48f);
const FLinearColor CesiumDISStyle::MainMenuTitle(0.96f, 0.97f, 0.94f, 1.0f);
const FLinearColor CesiumDISStyle::MainMenuEyebrow(0.63f, 0.75f, 0.59f, 0.4f);
const FLinearColor CesiumDISStyle::MainMenuCategoryDim(0.75f, 0.82f, 0.71f, 0.28f);
const FLinearColor CesiumDISStyle::MainMenuCategoryOn(0.94f, 0.90f, 0.75f, 1.0f);
const FLinearColor CesiumDISStyle::MainMenuRowHover(1.0f, 1.0f, 1.0f, 0.035f);
const FLinearColor CesiumDISStyle::MainMenuValue(0.83f, 0.69f, 0.31f, 0.85f);
const FLinearColor CesiumDISStyle::MainMenuHint(0.59f, 0.67f, 0.55f, 0.28f);

// ===== Force Color Lookup =====

FLinearColor CesiumDISStyle::GetForceColor(uint8 ForceID)
{
    switch (ForceID)
    {
    case 1: case 4:  return ForceFriendly;
    case 2: case 5:  return ForceHostile;
    case 3: case 6:  return ForceNeutral;
    default:         return ForceUnknown;
    }
}

FLinearColor CesiumDISStyle::GetForceTextColor(uint8 ForceID)
{
    switch (ForceID)
    {
    case 1: case 4:  return ForceFriendlyText;
    case 2: case 5:  return ForceHostileText;
    case 3: case 6:  return ForceNeutralText;
    default:         return ForceUnknownText;
    }
}

FString CesiumDISStyle::GetForceText(uint8 ForceID)
{
    switch (ForceID)
    {
    case 1: case 4:  return TEXT("友方");
    case 2: case 5:  return TEXT("敌方");
    case 3: case 6:  return TEXT("中立");
    default:         return TEXT("未知");
    }
}
