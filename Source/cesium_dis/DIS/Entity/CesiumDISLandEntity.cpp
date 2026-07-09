#include "CesiumDISLandEntity.h"
#include "CesiumDISReceiveComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

ACesiumDISLandEntity::ACesiumDISLandEntity()
{
	DustComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("DustComp"));
	DustComp->SetupAttachment(Root);
	DustComp->SetAutoActivate(false);
	DustComp->SetVisibility(false);
}

bool ACesiumDISLandEntity::ShouldActivateDust(float SpeedMps, float Threshold)
{
	return SpeedMps >= Threshold;
}

void ACesiumDISLandEntity::InitEffects()
{
	UNiagaraSystem* DustSys = VisualProfile.DustFX.LoadSynchronous();
	if (DustSys && DustComp)
	{
		DustComp->SetAsset(DustSys);
		DustComp->SetVisibility(true);
		// Position at ground contact point (below vehicle)
		DustComp->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));
	}
}

void ACesiumDISLandEntity::InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode)
{
	Super::InitializeFromEntityState(Pdu, InProfile, InMovementMode);
	InitEffects();
}

void ACesiumDISLandEntity::TickEffects(float DeltaTime)
{
	if (!DustComp)
	{
		return;
	}

	const FEntityStatePDU& Pdu = ReceiveComponent ? ReceiveComponent->GetLastEntityState() : FEntityStatePDU();
	const float SpeedMps = Pdu.EntityLinearVelocity.Length() / 100.0f; // cm/s -> m/s

	const bool bShouldActivate = ShouldActivateDust(SpeedMps, VisualProfile.DustSpeedThreshold);
	if (bShouldActivate && !bDustActive)
	{
		DustComp->Activate(true);
		bDustActive = true;
	}
	else if (!bShouldActivate && bDustActive)
	{
		DustComp->Deactivate();
		bDustActive = false;
	}
}
