#include "CesiumDISTrailComponent.h"

void UCesiumDISTrailComponent::SetMaxTrailPoints(int32 InMaxTrailPoints)
{
	MaxTrailPoints = FMath::Max(InMaxTrailPoints, 2);
	while (EcefPoints.Num() > MaxTrailPoints)
	{
		EcefPoints.RemoveAt(0);
	}
}

void UCesiumDISTrailComponent::AppendEcefPoint(const FVector& EcefPoint)
{
	EcefPoints.Add(EcefPoint);
	while (EcefPoints.Num() > MaxTrailPoints)
	{
		EcefPoints.RemoveAt(0);
	}
}

void UCesiumDISTrailComponent::ClearTrail()
{
	EcefPoints.Reset();
}
