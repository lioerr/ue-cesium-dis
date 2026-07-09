#include "CesiumDISStateConverter.h"

bool FCesiumDISStateConverter::IsFiniteVector(const FVector& Vector)
{
	return FMath::IsFinite(Vector.X) && FMath::IsFinite(Vector.Y) && FMath::IsFinite(Vector.Z);
}

bool FCesiumDISStateConverter::IsValidEntityState(const FEntityStatePDU& Pdu)
{
	if (!IsFiniteVector(Pdu.EcefLocation))
	{
		return false;
	}

	// ECEF zero is Earth's center and is not a valid visual location for DIS entities in this demo.
	return !Pdu.EcefLocation.IsNearlyZero(1.0);
}

bool FCesiumDISStateConverter::IsLargeJump(const FVector& CurrentEcef, const FVector& NextEcef, float MaxDeltaMeters)
{
	if (!IsFiniteVector(CurrentEcef) || !IsFiniteVector(NextEcef))
	{
		return true;
	}

	return FVector::Distance(CurrentEcef, NextEcef) > MaxDeltaMeters;
}

FQuat FCesiumDISStateConverter::MakeEastSouthUpRotation(const FEntityStatePDU& Pdu)
{
	// DIS psi: 0=North, clockwise positive (compass heading)
	// ESU Yaw: 0=East, positive rotates East→South→West→North (clockwise from above)
	// Mapping: UE_Yaw = psi - 90 (offset from North-based to East-based)
	const float YawDeg = FMath::RadiansToDegrees(Pdu.EntityOrientation.Yaw) - 90.0f;
	const float PitchDeg = FMath::RadiansToDegrees(Pdu.EntityOrientation.Pitch);
	const float RollDeg = FMath::RadiansToDegrees(Pdu.EntityOrientation.Roll);
	return FRotator(PitchDeg, YawDeg, RollDeg).Quaternion();
}
