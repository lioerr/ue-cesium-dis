#pragma once

#include "CoreMinimal.h"
#include "CesiumDISVisualProfile.h"
#include "Engine/DeveloperSettings.h"
#include "CesiumDISEntityVisualSettings.generated.h"

class ACesiumDISEntityActor;

USTRUCT(BlueprintType)
struct FCesiumDISEntityTypeVisualMapping
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FEntityType EntityType;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftClassPtr<ACesiumDISEntityActor> ActorClass;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<UStaticMesh> StaticMesh;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FString RuntimeGlbPath;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ClampMin = "0.001"))
	float Scale = 1.0f;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FVector LabelOffset = FVector(0.0, 0.0, 220.0);
};

UCLASS(Config = Game, DefaultConfig, BlueprintType, meta = (DisplayName = "Cesium DIS Entity Visuals"))
class CESIUM_DIS_API UCesiumDISEntityVisualSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Visual")
	bool bUseDefaultEntityCatalog = true;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Visual")
	TArray<FCesiumDISEntityTypeVisualMapping> EntityTypeMappings;

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Visual")
	static bool ResolveFromMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile);

	static void ValidateMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, TArray<FString>& OutWarnings);

	bool ResolveVisualProfile(const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile) const;
};
