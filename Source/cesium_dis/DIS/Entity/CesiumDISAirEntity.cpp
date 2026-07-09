#include "CesiumDISAirEntity.h"
#include "CesiumDISReceiveComponent.h"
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
	// Map speed to 0.1-1.0 intensity range. 300 m/s = full intensity.
	constexpr float MaxRefSpeed = 300.0f;
	return FMath::Clamp(SpeedMps * SpeedScale / MaxRefSpeed, 0.1f, 1.0f);
}

float ACesiumDISAirEntity::CalculateVerticalG(const FVector& VelocityDelta, float DeltaTime)
{
	if (DeltaTime <= 0.0f)
	{
		return 0.0f;
	}
	// VelocityDelta is in cm/s (UE units). 1 G = 981 cm/s^2.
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
		// Position at tail of aircraft (behind and below)
		ExhaustComp->SetRelativeLocation(FVector(-200.0f, 0.0f, 0.0f));
	}

	UNiagaraSystem* VaporSys = VisualProfile.VaporFX.LoadSynchronous();
	if (VaporSys && VaporComp)
	{
		VaporComp->SetAsset(VaporSys);
		VaporComp->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	}
}

void ACesiumDISAirEntity::InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode)
{
	Super::InitializeFromEntityState(Pdu, InProfile, InMovementMode);
	InitEffects();
}

void ACesiumDISAirEntity::TickEffects(float DeltaTime)
{
	if (!ExhaustComp)
	{
		return;
	}

	// Get current velocity from receive component
	const FEntityStatePDU& Pdu = ReceiveComponent ? ReceiveComponent->GetLastEntityState() : FEntityStatePDU();
	const FVector CurrentVelocity = Pdu.EntityLinearVelocity;
	const float SpeedMps = CurrentVelocity.Length() / 100.0f; // cm/s -> m/s

	// Update exhaust intensity
	const float Intensity = CalculateExhaustIntensity(SpeedMps, VisualProfile.ExhaustSpeedScale);
	ExhaustComp->SetVariableFloat(FName("ExhaustIntensity"), Intensity);

	// Calculate vertical G-force
	if (bHasPrevVelocity)
	{
		const FVector VelocityDelta = CurrentVelocity - PrevVelocity;
		const float VerticalG = CalculateVerticalG(VelocityDelta, DeltaTime);

		// Toggle vapor effect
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
