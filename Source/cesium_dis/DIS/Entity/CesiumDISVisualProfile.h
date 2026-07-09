#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "PDUMasterInclude.h"
#include "NiagaraSystem.h"
#include "CesiumDISVisualProfile.generated.h"

UENUM(BlueprintType)
enum class ECesiumDISMovementMode : uint8
{
	RawPDU UMETA(DisplayName = "Raw PDU"),
	DeadReckoning UMETA(DisplayName = "Dead Reckoning"),
	DeadReckoningSmoothed UMETA(DisplayName = "Dead Reckoning Smoothed")
};

USTRUCT(BlueprintType)
struct FCesiumDISVisualProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FString Marking = TEXT("*");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FEntityType EntityTypeFilter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TObjectPtr<UStaticMesh> StaticMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ClampMin = "0.001"))
	float Scale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FVector LabelOffset = FVector(0.0, 0.0, 220.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ToolTip = "Yaw offset in degrees to compensate for model forward axis"))
	float MeshYawOffsetDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	bool bOverrideForceColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (EditCondition = "bOverrideForceColor"))
	FColor ForceColorOverride = FColor::White;

	// === Niagara Effects (data-driven from VisualSettings) ===
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects")
	TSoftObjectPtr<UNiagaraSystem> ExhaustFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects")
	TSoftObjectPtr<UNiagaraSystem> VaporFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects")
	TSoftObjectPtr<UNiagaraSystem> DustFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "0.1"))
	float ExhaustSpeedScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "1.0"))
	float VaporGThreshold = 7.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "0.0"))
	float DustSpeedThreshold = 5.0f;

	static bool IsDefaultEntityType(const FEntityType& EntityType)
	{
		return EntityType.EntityKind == 0
			&& EntityType.Domain == 0
			&& EntityType.Country == 0
			&& EntityType.Category == 0
			&& EntityType.Subcategory == 0
			&& EntityType.Specific == 0
			&& EntityType.Extra == 0;
	}

	bool Matches(const FEntityStatePDU& Pdu) const
	{
		const FString TrimmedMarking = Pdu.Marking.TrimStartAndEnd();
		const bool bMarkingMatches = Marking == TEXT("*") || Marking.Equals(TrimmedMarking, ESearchCase::IgnoreCase);
		const bool bEntityTypeMatches = IsDefaultEntityType(EntityTypeFilter) || EntityTypeFilter == Pdu.EntityType;
		return bMarkingMatches && bEntityTypeMatches;
	}
};
