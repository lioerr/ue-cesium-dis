#pragma once

#include "CoreMinimal.h"

struct FCesiumDISGeoUtils
{
	static float DistanceMeters(const FVector& EcefA, const FVector& EcefB);
	static FString FormatEcefSummary(const FVector& Ecef);
};
