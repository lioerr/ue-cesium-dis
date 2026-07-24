#pragma once

#include "CoreMinimal.h"
#include "CesiumDISVisualProfile.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "NiagaraSystem.h"
#include "CesiumDISEntityVisualSettings.generated.h"

USTRUCT(BlueprintType)
struct FCesiumDISEntityTypeVisualMapping
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FEntityType EntityType;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<UStaticMesh> StaticMesh;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<USkeletalMesh> SkeletalMesh;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ClampMin = "0.001"))
	float Scale = 1.0f;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FVector LabelOffset = FVector(0.0, 0.0, 220.0);

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<UTexture2D> EntityIcon;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ToolTip = "Yaw offset in degrees to compensate for model forward axis. 0=+X forward, 90=+Y forward, 180=-X forward, -90=-Y forward"))
	float MeshYawOffsetDegrees = 0.0f;

	// === Niagara Effects ===
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects")
	TSoftObjectPtr<UNiagaraSystem> ExhaustFX;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects")
	TSoftObjectPtr<UNiagaraSystem> VaporFX;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects")
	TSoftObjectPtr<UNiagaraSystem> DustFX;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "0.1"))
	float ExhaustSpeedScale = 1.0f;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "1.0"))
	float VaporGThreshold = 7.0f;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "0.0"))
	float DustSpeedThreshold = 5.0f;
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
