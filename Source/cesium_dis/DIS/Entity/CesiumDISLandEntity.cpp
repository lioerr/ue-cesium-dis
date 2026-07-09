#include "CesiumDISLandEntity.h"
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
		DustComp->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));
	}
}

void ACesiumDISLandEntity::InitializeFromEntityState(const FEntityStatePDU& Pdu)
{
	Super::InitializeFromEntityState(Pdu);
	InitEffects();
}

void ACesiumDISLandEntity::TickEffects(float DeltaTime)
{
	if (!DustComp)
	{
		return;
	}

	const FEntityStatePDU& Pdu = GetMostRecentEntityStatePdu();
	const float SpeedMps = Pdu.EntityLinearVelocity.Length() / 100.0f;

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
