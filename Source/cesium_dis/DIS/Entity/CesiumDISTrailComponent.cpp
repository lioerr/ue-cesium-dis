// 包含对应的头文件
#include "CesiumDISTrailComponent.h"

// 设置最大轨迹点数
void UCesiumDISTrailComponent::SetMaxTrailPoints(int32 InMaxTrailPoints)
{
	// 确保至少2个点（至少需要起点和终点）
	MaxTrailPoints = FMath::Max(InMaxTrailPoints, 2);
	// 移除超出限制的旧轨迹点
	while (EcefPoints.Num() > MaxTrailPoints)
	{
		EcefPoints.RemoveAt(0);  // 移除最旧的点（数组头部）
	}
}

// 追加一个 ECEF 坐标轨迹点
void UCesiumDISTrailComponent::AppendEcefPoint(const FVector& EcefPoint)
{
	// 添加新轨迹点
	EcefPoints.Add(EcefPoint);
	// 如果超出最大数量，移除最旧的点
	while (EcefPoints.Num() > MaxTrailPoints)
	{
		EcefPoints.RemoveAt(0);  // 移除最旧的点
	}
}

// 清除所有轨迹点
void UCesiumDISTrailComponent::ClearTrail()
{
	EcefPoints.Reset();  // 清空数组（释放内存）
}
