// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含生成的反射代码头文件
#include "CesiumDISCameraTypes.generated.h"

/**
 * 实体视角模式枚举
 * 用于控制相机如何观察 DIS 实体
 */
UENUM(BlueprintType)
enum class ECesiumDISEntityViewMode : uint8
{
	FreeFlying UMETA(DisplayName = "Free Flying"),  // 自由飞行模式：玩家自由控制相机
	Focus UMETA(DisplayName = "Focus")              // 聚焦模式：相机跟随并环绕选中的实体
};

/**
 * 将视角模式枚举转换为中文显示文本
 * @param Mode - 视角模式枚举值
 * @return 返回对应的中文文本
 */
static inline FString CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode Mode)
{
	switch (Mode)
	{
	case ECesiumDISEntityViewMode::FreeFlying:
		return TEXT("自由飞行");  // 自由飞行模式
	case ECesiumDISEntityViewMode::Focus:
		return TEXT("聚焦");      // 聚焦模式
	}

	return TEXT("未知视角");  // 未知模式
}
