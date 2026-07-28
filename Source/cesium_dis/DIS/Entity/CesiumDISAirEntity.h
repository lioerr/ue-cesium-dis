// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含 DIS 实体 Actor 基类头文件
#include "DIS/Entity/CesiumDISEntityActor.h"
// 包含生成的反射代码头文件
#include "CesiumDISAirEntity.generated.h"

// 前置声明：Niagara 组件
class UNiagaraComponent;

/**
 * 空中实体 Actor（飞机类）
 * 继承自 ACesiumDISEntityActor，添加飞机特有的视觉效果
 * 包括排气尾焰和凝结尾迹（拉烟）效果
 */
UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISAirEntity : public ACesiumDISEntityActor
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	// 构造函数
	ACesiumDISAirEntity();

	// === 静态辅助函数（用于单元测试） ===

	/**
	 * 计算排气尾焰强度
	 * @param SpeedMps - 速度（米/秒）
	 * @param SpeedScale - 速度缩放系数
	 * @return 返回尾焰强度（0~1）
	 */
	static float CalculateExhaustIntensity(float SpeedMps, float SpeedScale);

	/**
	 * 计算垂直方向 G 力
	 * @param VelocityDelta - 速度变化量
	 * @param DeltaTime - 时间间隔
	 * @return 返回垂直 G 力值
	 */
	static float CalculateVerticalG(const FVector& VelocityDelta, float DeltaTime);

protected:
	// 从实体状态 PDU 初始化
	virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu) override;
	// 每帧特效更新
	virtual void TickEffects(float DeltaTime) override;

	// 排气尾焰 Niagara 组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> ExhaustComp;

	// 凝结尾迹 Niagara 组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> VaporComp;

private:
	// 上一帧速度（用于计算加速度/G力）
	FVector PrevVelocity = FVector::ZeroVector;
	// 是否有上一帧速度数据
	bool bHasPrevVelocity = false;
	// 凝结尾迹是否处于激活状态
	bool bVaporActive = false;

	// 初始化特效组件
	void InitEffects();
};
