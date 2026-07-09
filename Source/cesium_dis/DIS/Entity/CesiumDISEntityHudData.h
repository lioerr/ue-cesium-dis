#pragma once

#include "CoreMinimal.h"
#include "CesiumDISGeoUtils.h"
#include "CesiumDISStyle.h"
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

	/** Raw force ID (0-255) for UI color/text. */
	uint8 ForceIDRaw = 0;

	static FCesiumDISEntityHudData FromEntityState(const FEntityStatePDU& Pdu, float InSecondsSinceUpdate, ECesiumDISMovementMode InMovementMode)
	{
		FCesiumDISEntityHudData Data;
		Data.EntityID = Pdu.EntityID;
		Data.DisIdText = FString::Printf(TEXT("%d:%d:%d"), Pdu.EntityID.Site, Pdu.EntityID.Application, Pdu.EntityID.Entity);
		Data.Marking = Pdu.Marking.TrimStartAndEnd();
		Data.ForceText = CesiumDISStyle::GetForceText(static_cast<uint8>(Pdu.ForceID));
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
		Data.ForceIDRaw = static_cast<uint8>(Pdu.ForceID);
		return Data;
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
