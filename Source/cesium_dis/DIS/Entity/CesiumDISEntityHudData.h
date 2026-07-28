// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含地理工具头文件（用于坐标格式化）
#include "CesiumDISGeoUtils.h"
// 包含 DIS 样式头文件（用于势力颜色/文本）
#include "CesiumDISStyle.h"
// 包含视觉配置文件头文件（ECesiumDISMovementMode）
#include "CesiumDISVisualProfile.h"
// 包含 DIS PDU 主包含文件
#include "PDUMasterInclude.h"

/**
 * 实体 HUD 数据结构体
 * 用于在 HUD 面板中显示实体的详细信息
 * 包含实体 ID、标记、势力、类型、位置、速度、姿态等数据
 */
struct FCesiumDISEntityHudData
{
	FEntityID EntityID;                 // 实体 ID
	FString DisIdText;                  // DIS ID 文本（站点:应用:实体）
	FString Marking;                    // 实体标记文本
	FString ForceText;                  // 势力文本（友方/敌方/中立/未知）
	FString EntityTypeText;             // 实体类型文本（七元组）
	FString MappedClassName;            // 映射的类名
	FString MovementModeText;           // 运动模式文本
	FString EcefSummaryText;            // ECEF 坐标摘要文本
	FString LlaSummaryText;             // 经纬高摘要文本
	FVector EcefLocation = FVector::ZeroVector;      // ECEF 位置
	FVector Velocity = FVector::ZeroVector;          // 速度向量
	float SpeedMetersPerSecond = 0.0f;               // 速度大小（米/秒）
	float HeadingDegrees = 0.0f;                     // 航向角（度）
	float PitchDegrees = 0.0f;                       // 俯仰角（度）
	float RollDegrees = 0.0f;                        // 横滚角（度）
	float SecondsSinceUpdate = -1.0f;                // 距上次更新的秒数

	/** 原始势力 ID（0-255），用于 UI 颜色和文本显示 */
	uint8 ForceIDRaw = 0;

	/**
	 * 从实体状态 PDU 创建 HUD 数据
	 * @param Pdu - DIS 实体状态 PDU
	 * @param InSecondsSinceUpdate - 距上次更新的秒数
	 * @param InMovementMode - 当前运动模式
	 * @return 返回填充好的 HUD 数据结构体
	 */
	static FCesiumDISEntityHudData FromEntityState(const FEntityStatePDU& Pdu, float InSecondsSinceUpdate, ECesiumDISMovementMode InMovementMode)
	{
		FCesiumDISEntityHudData Data;
		// 实体 ID
		Data.EntityID = Pdu.EntityID;
		// DIS ID 文本（站点:应用:实体）
		Data.DisIdText = FString::Printf(TEXT("%d:%d:%d"), Pdu.EntityID.Site, Pdu.EntityID.Application, Pdu.EntityID.Entity);
		// 标记文本（去除首尾空白）
		Data.Marking = Pdu.Marking.TrimStartAndEnd();
		// 势力文本
		Data.ForceText = CesiumDISStyle::GetForceText(static_cast<uint8>(Pdu.ForceID));
		// 实体类型七元组文本
		Data.EntityTypeText = FString::Printf(TEXT("%d.%d.%d.%d.%d.%d.%d"), Pdu.EntityType.EntityKind, Pdu.EntityType.Domain, Pdu.EntityType.Country, Pdu.EntityType.Category, Pdu.EntityType.Subcategory, Pdu.EntityType.Specific, Pdu.EntityType.Extra);
		// 运动模式文本
		Data.MovementModeText = MovementModeToChineseText(InMovementMode);
		// ECEF 位置
		Data.EcefLocation = Pdu.EcefLocation;
		// ECEF 坐标摘要
		Data.EcefSummaryText = FCesiumDISGeoUtils::FormatEcefSummary(Pdu.EcefLocation);
		// 经纬高摘要
		Data.LlaSummaryText = FCesiumDISGeoUtils::FormatLlaSummary(Pdu.EcefLocation);
		// 速度向量
		Data.Velocity = Pdu.EntityLinearVelocity;
		// 速度大小
		Data.SpeedMetersPerSecond = static_cast<float>(Pdu.EntityLinearVelocity.Length());
		// 航向角（弧度转度）
		Data.HeadingDegrees = FMath::RadiansToDegrees(Pdu.EntityOrientation.Yaw);
		// 俯仰角
		Data.PitchDegrees = FMath::RadiansToDegrees(Pdu.EntityOrientation.Pitch);
		// 横滚角
		Data.RollDegrees = FMath::RadiansToDegrees(Pdu.EntityOrientation.Roll);
		// 距上次更新的秒数
		Data.SecondsSinceUpdate = InSecondsSinceUpdate;
		// 原始势力 ID
		Data.ForceIDRaw = static_cast<uint8>(Pdu.ForceID);
		return Data;
	}

	/**
	 * 将运动模式枚举转换为中文文本
	 * @param InMovementMode - 运动模式枚举
	 * @return 返回中文文本
	 */
	static FString MovementModeToChineseText(ECesiumDISMovementMode InMovementMode)
	{
		switch (InMovementMode)
		{
		case ECesiumDISMovementMode::RawPDU:
			return TEXT("原始PDU");           // 原始 PDU 模式
		case ECesiumDISMovementMode::DeadReckoning:
			return TEXT("航位推算");          // 航位推算模式
		case ECesiumDISMovementMode::DeadReckoningSmoothed:
			return TEXT("航位推算平滑");      // 航位推算平滑模式
		}
		return TEXT("未知");  // 未知模式
	}
};
