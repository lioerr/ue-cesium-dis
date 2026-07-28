// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含 Actor 组件基类头文件
#include "Components/ActorComponent.h"
// 包含生成的反射代码头文件
#include "CesiumDISTrailComponent.generated.h"

/**
 * 实体轨迹组件
 * 继承自 UActorComponent，记录 DIS 实体的移动轨迹
 * 以 ECEF 坐标存储轨迹点，用于在地球上绘制实体的飞行/行驶路径
 */
UCLASS(ClassGroup = (CesiumDIS), meta = (BlueprintSpawnableComponent))
class CESIUM_DIS_API UCesiumDISTrailComponent : public UActorComponent
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	/**
	 * 设置最大轨迹点数
	 * @param InMaxTrailPoints - 最大轨迹点数
	 */
	void SetMaxTrailPoints(int32 InMaxTrailPoints);

	/**
	 * 追加一个 ECEF 坐标轨迹点
	 * @param EcefPoint - ECEF 坐标点
	 */
	void AppendEcefPoint(const FVector& EcefPoint);

	// 清除所有轨迹点
	void ClearTrail();

	// 获取所有 ECEF 轨迹点
	const TArray<FVector>& GetEcefPoints() const { return EcefPoints; }

private:
	// 最大轨迹点数（超过后自动移除最旧的点）
	int32 MaxTrailPoints = 120;
	// ECEF 坐标轨迹点数组
	TArray<FVector> EcefPoints;
};
