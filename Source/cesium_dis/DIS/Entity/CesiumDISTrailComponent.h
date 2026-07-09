#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CesiumDISTrailComponent.generated.h"

UCLASS(ClassGroup = (CesiumDIS), meta = (BlueprintSpawnableComponent))
class CESIUM_DIS_API UCesiumDISTrailComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void SetMaxTrailPoints(int32 InMaxTrailPoints);
	void AppendEcefPoint(const FVector& EcefPoint);
	void ClearTrail();
	const TArray<FVector>& GetEcefPoints() const { return EcefPoints; }

private:
	int32 MaxTrailPoints = 120;
	TArray<FVector> EcefPoints;
};
