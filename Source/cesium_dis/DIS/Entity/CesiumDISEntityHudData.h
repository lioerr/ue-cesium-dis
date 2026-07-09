#pragma once

#include "CoreMinimal.h"
#include "CesiumDISGeoUtils.h"
#include "CesiumDISVisualProfile.h"
#include "PDUMasterInclude.h"

struct FCesiumDISEntityHudData
{
	FEntityID EntityID;
	FString DisIdText;
	FString Marking;
	FString ForceText;
	FString EntityTypeText;
	FString MappedClassName;
	FString MovementModeText;
	FString EcefSummaryText;
	FString LlaSummaryText;
	FVector EcefLocation = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
	float SpeedMetersPerSecond = 0.0f;
	float HeadingDegrees = 0.0f;
	float PitchDegrees = 0.0f;
	float RollDegrees = 0.0f;
	float SecondsSinceUpdate = -1.0f;

	static FCesiumDISEntityHudData FromEntityState(const FEntityStatePDU& Pdu, float InSecondsSinceUpdate, ECesiumDISMovementMode InMovementMode)
	{
		FCesiumDISEntityHudData Data;
		Data.EntityID = Pdu.EntityID;
		Data.DisIdText = FString::Printf(TEXT("%d:%d:%d"), Pdu.EntityID.Site, Pdu.EntityID.Application, Pdu.EntityID.Entity);
		Data.Marking = Pdu.Marking.TrimStartAndEnd();
		Data.ForceText = ForceIdToChineseText(Pdu.ForceID);
		Data.EntityTypeText = FString::Printf(TEXT("%d.%d.%d.%d.%d.%d.%d"), Pdu.EntityType.EntityKind, Pdu.EntityType.Domain, Pdu.EntityType.Country, Pdu.EntityType.Category, Pdu.EntityType.Subcategory, Pdu.EntityType.Specific, Pdu.EntityType.Extra);
		Data.MovementModeText = MovementModeToChineseText(InMovementMode);
		Data.EcefLocation = Pdu.EcefLocation;
		Data.EcefSummaryText = FCesiumDISGeoUtils::FormatEcefSummary(Pdu.EcefLocation);
		Data.LlaSummaryText = FCesiumDISGeoUtils::FormatLlaSummary(Pdu.EcefLocation);
		Data.Velocity = Pdu.EntityLinearVelocity;
		Data.SpeedMetersPerSecond = static_cast<float>(Pdu.EntityLinearVelocity.Length());
		Data.HeadingDegrees = FMath::RadiansToDegrees(Pdu.EntityOrientation.Yaw);
		Data.PitchDegrees = FMath::RadiansToDegrees(Pdu.EntityOrientation.Pitch);
		Data.RollDegrees = FMath::RadiansToDegrees(Pdu.EntityOrientation.Roll);
		Data.SecondsSinceUpdate = InSecondsSinceUpdate;
		return Data;
	}

	static FString ForceIdToChineseText(EForceID ForceID)
	{
		switch (static_cast<uint8>(ForceID))
		{
		case 1: case 4:
			return TEXT("友方");
		case 2: case 5:
			return TEXT("敌方");
		case 3: case 6:
			return TEXT("中立");
		default:
			return TEXT("未知");
		}
	}

	static FString MovementModeToChineseText(ECesiumDISMovementMode InMovementMode)
	{
		switch (InMovementMode)
		{
		case ECesiumDISMovementMode::RawPDU:
			return TEXT("原始PDU");
		case ECesiumDISMovementMode::DeadReckoning:
			return TEXT("航位推算");
		case ECesiumDISMovementMode::DeadReckoningSmoothed:
			return TEXT("航位推算平滑");
		}
		return TEXT("未知");
	}
};
