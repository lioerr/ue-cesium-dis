#pragma once

#include "CoreMinimal.h"
#include "CesiumDISVisualProfile.h"
#include "CesiumDISStatusTypes.generated.h"

USTRUCT(BlueprintType)
struct FCesiumDISStatusSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	bool bListening = false;

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	bool bReceiveSocketOpen = false;

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	FString ListenAddress = TEXT("0.0.0.0");

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	int32 ListenPort = 3001;

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	int32 TrackedEntityCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	float SecondsSinceLastPdu = -1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	FString LastWarning;
};
