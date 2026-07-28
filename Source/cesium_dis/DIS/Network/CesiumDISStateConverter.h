// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含 DIS PDU 主包含文件，提供 FEntityStatePDU 等定义
#include "PDUMasterInclude.h"

/**
 * DIS 状态转换器结构体
 * 提供一组静态工具函数，用于验证和转换 DIS 实体状态 PDU 数据
 * 包括坐标有效性验证、大跳跃检测、姿态角转换等
 */
struct FCesiumDISStateConverter
{
	/**
	 * 检查向量是否所有分量都是有限值（非 NaN、非无穷大）
	 * @param Vector - 要检查的向量
	 * @return 所有分量有限则返回 true
	 */
	static bool IsFiniteVector(const FVector& Vector);

	/**
	 * 检查 ECEF（地心地固坐标系）坐标是否有效
	 * @param Ecef - ECEF 坐标向量（单位：米）
	 * @return 坐标有限且非零则返回 true
	 */
	static bool IsValidEcef(const FVector& Ecef);

	/**
	 * 检查实体状态 PDU 是否有效
	 * @param Pdu - DIS 实体状态 PDU
	 * @return PDU 中的 ECEF 坐标有效则返回 true
	 */
	static bool IsValidEntityState(const FEntityStatePDU& Pdu);

	/**
	 * 检测两个 ECEF 位置之间的距离是否为大跳跃
	 * 用于过滤异常的位置更新（如坐标跳变）
	 * @param CurrentEcef - 当前 ECEF 位置
	 * @param NextEcef - 下一个 ECEF 位置
	 * @param MaxDeltaMeters - 最大允许距离变化（米）
	 * @return 超过最大距离则返回 true（判定为大跳跃）
	 */
	static bool IsLargeJump(const FVector& CurrentEcef, const FVector& NextEcef, float MaxDeltaMeters);

	/**
	 * 根据 DIS PDU 中的姿态角生成 ESU（东-南-上）坐标系下的旋转四元数
	 * DIS 使用北为0°、顺时针为正的航向角（罗盘航向）
	 * ESU 的 Yaw 以东为0°，顺时针旋转（从上往下看：东→南→西→北）
	 * 映射关系：UE_Yaw = psi - 90（从北基准偏移到东基准）
	 * @param Pdu - DIS 实体状态 PDU（包含姿态角信息）
	 * @return 返回转换后的四元数
	 */
	static FQuat MakeEastSouthUpRotation(const FEntityStatePDU& Pdu);
};
