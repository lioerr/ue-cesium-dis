#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISReceiveComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISReceiveComponentRawPduTest, "cesium_dis.DIS.ReceiveComponent.RawPDUState", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISReceiveComponentRawPduTest::RunTest(const FString& Parameters)
{
	UCesiumDISReceiveComponent* ReceiveComponent = NewObject<UCesiumDISReceiveComponent>();
	ReceiveComponent->SetMovementMode(ECesiumDISMovementMode::RawPDU);

	FEntityStatePDU Pdu;
	Pdu.EntityID.Site = 1;
	Pdu.EntityID.Application = 2;
	Pdu.EntityID.Entity = 3;
	Pdu.EcefLocation = FVector(6378137.0, 0.0, 0.0);
	ReceiveComponent->SetEntityState(Pdu);

	FEntityStatePDU OutPdu;
	TestFalse(TEXT("RawPDU mode does not compute dead reckoning ticks"), ReceiveComponent->ComputeStateForTick(1.0f, OutPdu));
	TestTrue(TEXT("Receive component tracks last entity state"), ReceiveComponent->HasEntityState());
	TestEqual(TEXT("Last state keeps EntityID"), ReceiveComponent->GetLastEntityState().EntityID.Entity, static_cast<uint16>(3));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISReceiveComponentJumpTest, "cesium_dis.DIS.ReceiveComponent.JumpRejection", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISReceiveComponentJumpTest::RunTest(const FString& Parameters)
{
	UCesiumDISReceiveComponent* ReceiveComponent = NewObject<UCesiumDISReceiveComponent>();
	ReceiveComponent->SetMaxSingleUpdateMeters(10.0f);
	ReceiveComponent->MarkAppliedEcef(FVector(6378137.0, 0.0, 0.0));

	TestFalse(TEXT("Nearby ECEF is accepted"), ReceiveComponent->ShouldRejectJump(FVector(6378138.0, 0.0, 0.0)));
	TestTrue(TEXT("Far ECEF is rejected"), ReceiveComponent->ShouldRejectJump(FVector(6378137.0 + 1000000.0, 0.0, 0.0)));
	return true;
}

#endif
