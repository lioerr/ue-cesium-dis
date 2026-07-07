#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCameraTypes.generated.h"

UENUM(BlueprintType)
enum class ECesiumDISEntityViewMode : uint8
{
	FreeFlying UMETA(DisplayName = "Free Flying"),
	DirectView UMETA(DisplayName = "Direct View"),
	LocalOrbit UMETA(DisplayName = "Orbital View - Local"),
	WorldOrbit UMETA(DisplayName = "Orbital View - World")
};

static FString CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode Mode)
{
	switch (Mode)
	{
	case ECesiumDISEntityViewMode::FreeFlying:
		return TEXT("自由飞行");
	case ECesiumDISEntityViewMode::DirectView:
		return TEXT("直接视角");
	case ECesiumDISEntityViewMode::LocalOrbit:
		return TEXT("本地环绕");
	case ECesiumDISEntityViewMode::WorldOrbit:
		return TEXT("世界环绕");
	}

	return TEXT("未知视角");
}
