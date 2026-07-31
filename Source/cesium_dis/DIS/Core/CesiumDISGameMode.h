// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含 GameModeBase 基类头文件，用于定义游戏模式
#include "GameFramework/GameModeBase.h"
// 包含生成的反射代码头文件（由 UE 的 UHT 工具自动生成）
#include "CesiumDISGameMode.generated.h"

/**
 * Cesium DIS 游戏模式类
 * 继承自 AGameModeBase，用于定义本项目的默认游戏规则
 * 主要作用是将默认 Pawn 类设置为 Cesium 的 DynamicPawn
 */
UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISGameMode : public AGameModeBase
{
	// 生成反射代码宏，用于支持 UE 的反射系统
	GENERATED_BODY()

public:
	// 构造函数，在内部设置默认 Pawn 类
	ACesiumDISGameMode();

	virtual void BeginPlay() override;

	/** Returns whether a level needs the map-startup coordinator. */
	static bool RequiresStartupCoordinator(const FString& LevelName);
};
