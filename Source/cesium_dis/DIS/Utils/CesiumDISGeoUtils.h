#pragma once

#include "CoreMinimal.h"

struct FCesiumDISGeoUtils
{
	static FString FormatEcefSummary(const FVector& Ecef);
	static FString FormatLlaSummary(const FVector& Ecef);
	static void EcefToLla(const FVector& Ecef, double& OutLatDeg, double& OutLonDeg, double& OutAltMeters);
};
