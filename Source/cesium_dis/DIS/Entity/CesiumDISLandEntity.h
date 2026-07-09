#pragma once

#include "CoreMinimal.h"
#include "DIS/Entity/CesiumDISEntityActor.h"
#include "CesiumDISLandEntity.generated.h"

class UNiagaraComponent;

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISLandEntity : public ACesiumDISEntityActor
{
	GENERATED_BODY()

public:
	ACesiumDISLandEntity();

	static bool ShouldActivateDust(float SpeedMps, float Threshold);

protected:
	virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode) override;
	virtual void TickEffects(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> DustComp;

private:
	bool bDustActive = false;

	void InitEffects();
};
