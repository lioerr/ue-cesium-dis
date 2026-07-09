#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCameraTypes.generated.h"

UENUM(BlueprintType)
enum class ECesiumDISEntityViewMode : uint8
{
	FreeFlying UMETA(DisplayName = "Free Flying"),
	Focus UMETA(DisplayName = "Focus")
};

static inline FString CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode Mode)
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
