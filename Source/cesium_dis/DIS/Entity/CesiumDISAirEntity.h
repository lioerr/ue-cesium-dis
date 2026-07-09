#pragma once

#include "CoreMinimal.h"
#include "DIS/Entity/CesiumDISEntityActor.h"
#include "CesiumDISAirEntity.generated.h"

class UNiagaraComponent;

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISAirEntity : public ACesiumDISEntityActor
{
	GENERATED_BODY()

public:
	ACesiumDISAirEntity();

	// Static helpers for unit testing
	static float CalculateExhaustIntensity(float SpeedMps, float SpeedScale);
	static float CalculateVerticalG(const FVector& VelocityDelta, float DeltaTime);

protected:
	virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode) override;
	virtual void TickEffects(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> ExhaustComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> VaporComp;

private:
	FVector PrevVelocity = FVector::ZeroVector;
	bool bHasPrevVelocity = false;
	bool bVaporActive = false;

	void InitEffects();
};
