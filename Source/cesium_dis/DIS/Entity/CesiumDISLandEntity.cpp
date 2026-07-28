// 包含对应的头文件
#include "CesiumDISLandEntity.h"
// 包含 Niagara 组件头文件
#include "NiagaraComponent.h"
// 包含 Niagara 系统头文件
#include "NiagaraSystem.h"

// 构造函数
ACesiumDISLandEntity::ACesiumDISLandEntity()
{
	// 创建扬尘 Niagara 组件
	DustComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("DustComp"));
	DustComp->SetupAttachment(Root);        // 附加到根组件
	DustComp->SetAutoActivate(false);        // 不自动激活（需要满足速度条件）
	DustComp->SetVisibility(false);          // 初始不可见
}

// 判断是否应该激活扬尘效果
bool ACesiumDISLandEntity::ShouldActivateDust(float SpeedMps, float Threshold)
{
	// 速度超过阈值时激活
	return SpeedMps >= Threshold;
}

// 初始化特效
void ACesiumDISLandEntity::InitEffects()
{
	// 加载扬尘特效资源
	UNiagaraSystem* DustSys = VisualProfile.DustFX.LoadSynchronous();
	if (DustSys && DustComp)
	{
		DustComp->SetAsset(DustSys);                              // 设置特效资源
		DustComp->SetVisibility(true);                             // 设置可见
		DustComp->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));  // 底部位置（-10cm）
	}
}

// 从实体状态 PDU 初始化
void ACesiumDISLandEntity::InitializeFromEntityState(const FEntityStatePDU& Pdu)
{
	// 调用基类初始化
	Super::InitializeFromEntityState(Pdu);
	// 初始化特效
	InitEffects();
}

// 每帧特效更新
void ACesiumDISLandEntity::TickEffects(float DeltaTime)
{
	// 检查扬尘组件是否存在
	if (!DustComp)
	{
		return;
	}

	// 获取最近的实体状态 PDU
	const FEntityStatePDU& Pdu = GetMostRecentEntityStatePdu();
	// 计算速度（米/秒，DIS 速度单位为 cm/s）
	const float SpeedMps = Pdu.EntityLinearVelocity.Length() / 100.0f;

	// 判断是否应该激活扬尘效果
	const bool bShouldActivate = ShouldActivateDust(SpeedMps, VisualProfile.DustSpeedThreshold);
	if (bShouldActivate && !bDustActive)
	{
		// 激活扬尘特效
		DustComp->Activate(true);
		bDustActive = true;
	}
	else if (!bShouldActivate && bDustActive)
	{
		// 停用扬尘特效
		DustComp->Deactivate();
		bDustActive = false;
	}
}
