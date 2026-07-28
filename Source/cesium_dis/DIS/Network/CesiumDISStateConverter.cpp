// 包含对应的头文件
#include "CesiumDISStateConverter.h"

// 检查向量是否所有分量都是有限值
bool FCesiumDISStateConverter::IsFiniteVector(const FVector& Vector)
{
	// 分别检查 X、Y、Z 三个分量是否有限（非 NaN、非无穷大）
	return FMath::IsFinite(Vector.X) && FMath::IsFinite(Vector.Y) && FMath::IsFinite(Vector.Z);
}

// 检查 ECEF 坐标是否有效
bool FCesiumDISStateConverter::IsValidEcef(const FVector& Ecef)
{
	// 坐标必须有限且不能接近零（地球表面的 ECEF 坐标至少在数百万米级别）
	return IsFiniteVector(Ecef) && !Ecef.IsNearlyZero(1.0);
}

// 检查实体状态 PDU 是否有效
bool FCesiumDISStateConverter::IsValidEntityState(const FEntityStatePDU& Pdu)
{
	// 仅检查 ECEF 位置坐标是否有效
	return IsValidEcef(Pdu.EcefLocation);
}

// 检测两个 ECEF 位置之间是否为大跳跃
bool FCesiumDISStateConverter::IsLargeJump(const FVector& CurrentEcef, const FVector& NextEcef, float MaxDeltaMeters)
{
	// 如果任一坐标不是有限值，判定为大跳跃（异常数据）
	if (!IsFiniteVector(CurrentEcef) || !IsFiniteVector(NextEcef))
	{
		return true;
	}

	// 计算两点之间的欧几里得距离，超过阈值则判定为大跳跃
	return FVector::Distance(CurrentEcef, NextEcef) > MaxDeltaMeters;
}

// 根据 DIS PDU 姿态角生成 ESU 坐标系下的旋转四元数
FQuat FCesiumDISStateConverter::MakeEastSouthUpRotation(const FEntityStatePDU& Pdu)
{
	// DIS 的 psi（偏航角）：0=北，顺时针为正（罗盘航向）
	// ESU 的 Yaw：0=东，正方向旋转为 东→南→西→北（从上方看为顺时针）
	// 映射：UE_Yaw = psi - 90（将北基准偏移为东基准）
	const float YawDeg = FMath::RadiansToDegrees(Pdu.EntityOrientation.Yaw) - 90.0f;   // 偏航角：弧度转度并减90度偏移
	const float PitchDeg = FMath::RadiansToDegrees(Pdu.EntityOrientation.Pitch);        // 俯仰角：弧度转度
	const float RollDeg = FMath::RadiansToDegrees(Pdu.EntityOrientation.Roll);          // 横滚角：弧度转度
	// 从欧拉角创建旋转器并转换为四元数
	return FRotator(PitchDeg, YawDeg, RollDeg).Quaternion();
}
