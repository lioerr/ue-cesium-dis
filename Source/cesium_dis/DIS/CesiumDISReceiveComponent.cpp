#include "CesiumDISReceiveComponent.h"

#include "CesiumDISStateConverter.h"
#include "DeadReckoning_BPFL.h"

UCesiumDISReceiveComponent::UCesiumDISReceiveComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCesiumDISReceiveComponent::SetEntityState(const FEntityStatePDU& Pdu)
{
	LastEntityStatePdu = Pdu;
	SecondsSinceLastPdu = 0.0f;
	bHasEntityState = true;
}

void UCesiumDISReceiveComponent::SetEntityStateUpdate(const FEntityStateUpdatePDU& Pdu)
{
	FEntityStatePDU Converted;
	Converted = Pdu;
	SetEntityState(Converted);
}

bool UCesiumDISReceiveComponent::ComputeStateForTick(float DeltaTime, FEntityStatePDU& OutPdu)
{
	if (!bHasEntityState || MovementMode == ECesiumDISMovementMode::RawPDU)
	{
		return false;
	}

	SecondsSinceLastPdu += DeltaTime;
	return UDeadReckoning_BPFL::DeadReckoning(LastEntityStatePdu, SecondsSinceLastPdu, OutPdu);
}

bool UCesiumDISReceiveComponent::ShouldRejectJump(const FVector& NewEcefLocation) const
{
	return bHasAppliedState && FCesiumDISStateConverter::IsLargeJump(LastAppliedEcef, NewEcefLocation, MaxSingleUpdateMeters);
}
