// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含视觉配置头文件，其中定义了运动模式枚举
#include "CesiumDISVisualProfile.h"
// 包含生成的反射代码头文件
#include "CesiumDISStatusTypes.generated.h"

/**
 * DIS 状态快照结构体
 * 用于在状态面板和蓝图中传递当前的 DIS 仿真状态信息
 */
USTRUCT(BlueprintType)
struct FCesiumDISStatusSnapshot
{
	// 生成反射代码宏
	GENERATED_BODY()

	// 是否正在监听 DIS 网络
	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	bool bListening = false;

	// 当前监听地址
	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	FString ListenAddress = TEXT("0.0.0.0");

	// 当前监听端口
	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	int32 ListenPort = 3001;

	// 当前跟踪的实体数量
	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	int32 TrackedEntityCount = 0;

	// 距上次收到 PDU 的秒数（-1 表示从未收到）
	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	float SecondsSinceLastPdu = -1.0f;

	// 当前实体运动模式
	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	// 最近的警告信息（空字符串表示无警告）
	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	FString LastWarning;
};
