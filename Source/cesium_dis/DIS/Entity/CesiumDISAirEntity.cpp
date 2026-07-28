// 包含对应的头文件
#include "CesiumDISAirEntity.h"
// 包含 Niagara 组件头文件
#include "NiagaraComponent.h"
// 包含 Niagara 系统头文件
#include "NiagaraSystem.h"

// 构造函数
ACesiumDISAirEntity::ACesiumDISAirEntity()
{
	// 创建排气尾焰 Niagara 组件
	ExhaustComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ExhaustComp"));
	ExhaustComp->SetupAttachment(Root);            // 附加到根组件
	ExhaustComp->SetAutoActivate(true);             // 自动激活
	ExhaustComp->SetVisibility(false);              // 初始不可见（等待特效资源加载）

	// 创建凝结尾迹 Niagara 组件
	VaporComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("VaporComp"));
	VaporComp->SetupAttachment(Root);              // 附加到根组件
	VaporComp->SetAutoActivate(false);              // 不自动激活（需要满足 G 力条件）
	VaporComp->SetVisibility(false);                // 初始不可见
}

// 计算排气尾焰强度
float ACesiumDISAirEntity::CalculateExhaustIntensity(float SpeedMps, float SpeedScale)
{
	// 参考最大速度（米/秒），速度越快尾焰越强
	constexpr float MaxRefSpeed = 300.0f;
	// 强度 = 速度 * 缩放 / 参考速度，限制在 0.1~1.0 范围内
	return FMath::Clamp(SpeedMps * SpeedScale / MaxRefSpeed, 0.1f, 1.0f);
}

// 计算垂直方向 G 力
float ACesiumDISAirEntity::CalculateVerticalG(const FVector& VelocityDelta, float DeltaTime)
{
	// 时间间隔为零时返回0（避免除零）
	if (DeltaTime <= 0.0f)
	{
		return 0.0f;
	}
	// 计算加速度 = 速度变化 / 时间
	const FVector Accel = VelocityDelta / DeltaTime;
	// 取垂直方向加速度的绝对值
	const float VerticalAccel = FMath::Abs(Accel.Z);
	// 转换为 G 力（1G = 981 cm/s²）
	return VerticalAccel / 981.0f;
}

// 初始化特效
void ACesiumDISAirEntity::InitEffects()
{
	// 加载排气尾焰特效资源
	UNiagaraSystem* ExhaustSys = VisualProfile.ExhaustFX.LoadSynchronous();
	if (ExhaustSys && ExhaustComp)
	{
		ExhaustComp->SetAsset(ExhaustSys);                          // 设置特效资源
		ExhaustComp->SetVisibility(true);                            // 设置可见
		ExhaustComp->SetRelativeLocation(FVector(-200.0f, 0.0f, 0.0f));  // 尾部位置（-200cm）
	}

	// 加载凝结尾迹特效资源
	UNiagaraSystem* VaporSys = VisualProfile.VaporFX.LoadSynchronous();
	if (VaporSys && VaporComp)
	{
		VaporComp->SetAsset(VaporSys);                              // 设置特效资源
		VaporComp->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));  // 中心位置
	}
}

// 从实体状态 PDU 初始化
void ACesiumDISAirEntity::InitializeFromEntityState(const FEntityStatePDU& Pdu)
{
	// 调用基类初始化
	Super::InitializeFromEntityState(Pdu);
	// 初始化特效
	InitEffects();
}

// 每帧特效更新
void ACesiumDISAirEntity::TickEffects(float DeltaTime)
{
	// 检查排气组件是否存在
	if (!ExhaustComp)
	{
		return;
	}

	// 获取最近的实体状态 PDU
	const FEntityStatePDU& Pdu = GetMostRecentEntityStatePdu();
	// 获取当前速度
	const FVector CurrentVelocity = Pdu.EntityLinearVelocity;
	// 计算速度（米/秒，DIS 速度单位为 cm/s）
	const float SpeedMps = CurrentVelocity.Length() / 100.0f;

	// 计算并设置尾焰强度
	const float Intensity = CalculateExhaustIntensity(SpeedMps, VisualProfile.ExhaustSpeedScale);
	ExhaustComp->SetVariableFloat(FName("ExhaustIntensity"), Intensity);

	// 如果有上一帧速度数据，计算 G 力并控制凝结特效
	if (bHasPrevVelocity)
	{
		// 速度变化量
		const FVector VelocityDelta = CurrentVelocity - PrevVelocity;
		// 计算垂直 G 力
		const float VerticalG = CalculateVerticalG(VelocityDelta, DeltaTime);

		// 判断是否应该激活凝结特效
		const bool bShouldActivate = VerticalG >= VisualProfile.VaporGThreshold;
		if (bShouldActivate && !bVaporActive)
		{
			// 激活凝结特效
			VaporComp->Activate(true);
			bVaporActive = true;
		}
		else if (!bShouldActivate && bVaporActive)
		{
			// 停用凝结特效
			VaporComp->Deactivate();
			bVaporActive = false;
		}
	}

	// 保存当前速度供下一帧使用
	PrevVelocity = CurrentVelocity;
	bHasPrevVelocity = true;
}
