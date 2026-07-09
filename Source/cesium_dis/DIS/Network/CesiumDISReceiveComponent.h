#pragma once

#include "CoreMinimal.h"
#include "CesiumDISVisualProfile.h"
#include "Components/ActorComponent.h"
#include "PDUMasterInclude.h"
#include "CesiumDISReceiveComponent.generated.h"

UCLASS(ClassGroup = (CesiumDIS), meta = (BlueprintSpawnableComponent))
class CESIUM_DIS_API UCesiumDISReceiveComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCesiumDISReceiveComponent();

	void SetMovementMode(ECesiumDISMovementMode InMovementMode) { MovementMode = InMovementMode; }
	ECesiumDISMovementMode GetMovementMode() const { return MovementMode; }
	void SetMaxSingleUpdateMeters(float InMaxSingleUpdateMeters) { MaxSingleUpdateMeters = InMaxSingleUpdateMeters; }

	void SetEntityState(const FEntityStatePDU& Pdu);
	void SetEntityStateUpdate(const FEntityStateUpdatePDU& Pdu);
	bool ComputeStateForTick(float DeltaTime, FEntityStatePDU& OutPdu);
	void MarkAppliedEcef(const FVector& EcefLocation) { LastAppliedEcef = EcefLocation; bHasAppliedState = true; }
	bool ShouldRejectJump(const FVector& NewEcefLocation) const;

	const FEntityStatePDU& GetLastEntityState() const { return LastEntityStatePdu; }
	bool HasEntityState() const { return bHasEntityState; }

private:
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;
	FEntityStatePDU LastEntityStatePdu;
	FVector LastAppliedEcef = FVector::ZeroVector;
	float SecondsSinceLastPdu = 0.0f;
	float MaxSingleUpdateMeters = 50000.0f;
	bool bHasAppliedState = false;
	bool bHasEntityState = false;
};
