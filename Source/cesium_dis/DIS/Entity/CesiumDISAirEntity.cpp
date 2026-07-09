#include "CesiumDISAirEntity.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

ACesiumDISAirEntity::ACesiumDISAirEntity()
{
	ExhaustComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ExhaustComp"));
	ExhaustComp->SetupAttachment(Root);
	ExhaustComp->SetAutoActivate(true);
	ExhaustComp->SetVisibility(false);

	VaporComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("VaporComp"));
	VaporComp->SetupAttachment(Root);
	VaporComp->SetAutoActivate(false);
	VaporComp->SetVisibility(false);
}

float ACesiumDISAirEntity::CalculateExhaustIntensity(float SpeedMps, float SpeedScale)
{
	constexpr float MaxRefSpeed = 300.0f;
	return FMath::Clamp(SpeedMps * SpeedScale / MaxRefSpeed, 0.1f, 1.0f);
}

float ACesiumDISAirEntity::CalculateVerticalG(const FVector& VelocityDelta, float DeltaTime)
{
	if (DeltaTime <= 0.0f)
	{
		return 0.0f;
	}
	const FVector Accel = VelocityDelta / DeltaTime;
	const float VerticalAccel = FMath::Abs(Accel.Z);
	return VerticalAccel / 981.0f;
}

void ACesiumDISAirEntity::InitEffects()
{
	UNiagaraSystem* ExhaustSys = VisualProfile.ExhaustFX.LoadSynchronous();
	if (ExhaustSys && ExhaustComp)
	{
		ExhaustComp->SetAsset(ExhaustSys);
		ExhaustComp->SetVisibility(true);
		ExhaustComp->SetRelativeLocation(FVector(-200.0f, 0.0f, 0.0f));
	}

	UNiagaraSystem* VaporSys = VisualProfile.VaporFX.LoadSynchronous();
	if (VaporSys && VaporComp)
	{
		VaporComp->SetAsset(VaporSys);
		VaporComp->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	}
}

void ACesiumDISAirEntity::InitializeFromEntityState(const FEntityStatePDU& Pdu)
{
	Super::InitializeFromEntityState(Pdu);
	InitEffects();
}

void ACesiumDISAirEntity::TickEffects(float DeltaTime)
{
	if (!ExhaustComp)
	{
		return;
	}

	const FEntityStatePDU& Pdu = GetMostRecentEntityStatePdu();
	const FVector CurrentVelocity = Pdu.EntityLinearVelocity;
	const float SpeedMps = CurrentVelocity.Length() / 100.0f;

	const float Intensity = CalculateExhaustIntensity(SpeedMps, VisualProfile.ExhaustSpeedScale);
	ExhaustComp->SetVariableFloat(FName("ExhaustIntensity"), Intensity);

	if (bHasPrevVelocity)
	{
		const FVector VelocityDelta = CurrentVelocity - PrevVelocity;
		const float VerticalG = CalculateVerticalG(VelocityDelta, DeltaTime);

		const bool bShouldActivate = VerticalG >= VisualProfile.VaporGThreshold;
		if (bShouldActivate && !bVaporActive)
		{
			VaporComp->Activate(true);
			bVaporActive = true;
		}
		else if (!bShouldActivate && bVaporActive)
		{
			VaporComp->Deactivate();
			bVaporActive = false;
		}
	}

	PrevVelocity = CurrentVelocity;
	bHasPrevVelocity = true;
}
