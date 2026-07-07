#include "CesiumDISGeoUtils.h"

#include "CesiumDISStateConverter.h"

float FCesiumDISGeoUtils::DistanceMeters(const FVector& EcefA, const FVector& EcefB)
{
	return static_cast<float>(FVector::Distance(EcefA, EcefB));
}

FString FCesiumDISGeoUtils::FormatEcefSummary(const FVector& Ecef)
{
	FEntityStatePDU Pdu;
	Pdu.EcefLocation = Ecef;
	if (!FCesiumDISStateConverter::IsValidEntityState(Pdu))
	{
		return TEXT("N/A");
	}

	return FString::Printf(TEXT("%.1f / %.1f / %.1f m"), Ecef.X, Ecef.Y, Ecef.Z);
}
