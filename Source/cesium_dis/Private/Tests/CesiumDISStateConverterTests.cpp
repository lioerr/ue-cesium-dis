#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "DIS/CesiumDISStateConverter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISStateConverterValidityTest, "cesium_dis.DIS.StateConverter.Validity", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISStateConverterValidityTest::RunTest(const FString& Parameters)
{
	FEntityStatePDU Pdu;
	Pdu.EcefLocation = FVector(6378137.0, 0.0, 0.0);
	TestTrue(TEXT("ECEF on earth surface is valid"), FCesiumDISStateConverter::IsValidEntityState(Pdu));

	Pdu.EcefLocation = FVector::ZeroVector;
	TestFalse(TEXT("Zero ECEF is invalid for display"), FCesiumDISStateConverter::IsValidEntityState(Pdu));

	Pdu.EcefLocation = FVector(NAN, 0.0, 0.0);
	TestFalse(TEXT("NaN ECEF is invalid"), FCesiumDISStateConverter::IsValidEntityState(Pdu));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISStateConverterJumpTest, "cesium_dis.DIS.StateConverter.JumpDetection", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISStateConverterJumpTest::RunTest(const FString& Parameters)
{
	const FVector Current(6378137.0, 0.0, 0.0);
	const FVector Nearby(6378138.0, 0.0, 0.0);
	const FVector FarAway(6378137.0 + 1000000.0, 0.0, 0.0);

	TestFalse(TEXT("Nearby update is not a jump"), FCesiumDISStateConverter::IsLargeJump(Current, Nearby, 10.0f));
	TestTrue(TEXT("Large update is a jump"), FCesiumDISStateConverter::IsLargeJump(Current, FarAway, 10.0f));

	return true;
}

#endif
