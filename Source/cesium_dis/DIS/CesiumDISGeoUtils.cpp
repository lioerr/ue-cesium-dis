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

void FCesiumDISGeoUtils::EcefToLla(const FVector& Ecef, double& OutLatDeg, double& OutLonDeg, double& OutAltMeters)
{
	const double a = 6378137.0;
	const double e2 = 6.69437999014e-3;
	const double b = a * FMath::Sqrt(1.0 - e2);
	const double ep2 = (a * a - b * b) / (b * b);

	const double x = static_cast<double>(Ecef.X);
	const double y = static_cast<double>(Ecef.Y);
	const double z = static_cast<double>(Ecef.Z);

	const double p = FMath::Sqrt(x * x + y * y);
	const double theta = FMath::Atan2(z * a, p * b);

	const double sinTheta = FMath::Sin(theta);
	const double cosTheta = FMath::Cos(theta);

	const double latRad = FMath::Atan2(
		z + ep2 * b * sinTheta * sinTheta * sinTheta,
		p - e2 * a * cosTheta * cosTheta * cosTheta
	);
	const double lonRad = FMath::Atan2(y, x);

	const double sinLat = FMath::Sin(latRad);
	const double N = a / FMath::Sqrt(1.0 - e2 * sinLat * sinLat);
	const double alt = p / FMath::Cos(latRad) - N;

	OutLatDeg = FMath::RadiansToDegrees(latRad);
	OutLonDeg = FMath::RadiansToDegrees(lonRad);
	OutAltMeters = alt;
}

FString FCesiumDISGeoUtils::FormatLlaSummary(const FVector& Ecef)
{
	FEntityStatePDU Pdu;
	Pdu.EcefLocation = Ecef;
	if (!FCesiumDISStateConverter::IsValidEntityState(Pdu))
	{
		return TEXT("N/A");
	}

	double latDeg, lonDeg, altM;
	EcefToLla(Ecef, latDeg, lonDeg, altM);
	return FString::Printf(TEXT("lat=%.6f° lon=%.6f° alt=%.0fm"), latDeg, lonDeg, altM);
}
