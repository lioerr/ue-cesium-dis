#pragma once

#include "CoreMinimal.h"
#include "PDUMasterInclude.h"

struct FCesiumDISStateConverter
{
	static bool IsFiniteVector(const FVector& Vector);
	static bool IsValidEcef(const FVector& Ecef);
	static bool IsValidEntityState(const FEntityStatePDU& Pdu);
	static bool IsLargeJump(const FVector& CurrentEcef, const FVector& NextEcef, float MaxDeltaMeters);
	static FQuat MakeEastSouthUpRotation(const FEntityStatePDU& Pdu);
};
