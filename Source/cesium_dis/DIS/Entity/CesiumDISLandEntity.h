// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含 DIS 实体 Actor 基类头文件
#include "DIS/Entity/CesiumDISEntityActor.h"
// 包含生成的反射代码头文件
#include "CesiumDISLandEntity.generated.h"

// 前置声明：Niagara 组件
class UNiagaraComponent;

/**
 * 地面实体 Actor（地面车辆类）
 * 继承自 ACesiumDISEntityActor，添加地面车辆特有的视觉效果
 * 包括移动时的扬尘效果
 */
UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISLandEntity : public ACesiumDISEntityActor
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	// 构造函数
	ACesiumDISLandEntity();

	/**
	 * 判断是否应该激活扬尘效果
	 * @param SpeedMps - 速度（米/秒）
	 * @param Threshold - 速度阈值
	 * @return 速度超过阈值时返回 true
	 */
	static bool ShouldActivateDust(float SpeedMps, float Threshold);

protected:
	// 从实体状态 PDU 初始化
	virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu) override;
	// 每帧特效更新
	virtual void TickEffects(float DeltaTime) override;

	// 扬尘 Niagara 组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> DustComp;

private:
	// 扬尘是否处于激活状态
	bool bDustActive = false;

	// 初始化特效组件
	void InitEffects();
};
