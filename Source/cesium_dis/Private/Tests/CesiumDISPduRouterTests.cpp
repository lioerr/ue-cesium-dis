#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISPduRouter.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISPduRouterFilterTest, "cesium_dis.DIS.PduRouter.Filtering", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISPduRouterFilterTest::RunTest(const FString& Parameters)
{
	FCesiumDISPduFilter Filter;
	Filter.ExerciseID = 1;
	Filter.bFilterSiteID = false;
	Filter.bFilterApplicationID = false;

	FEntityStatePDU Pdu;
	Pdu.ExerciseID = 1;
	Pdu.EntityID.Site = 10;
	Pdu.EntityID.Application = 20;
	Pdu.EntityID.Entity = 30;
	TestTrue(TEXT("Matching exercise passes"), Filter.Accepts(Pdu));

	Pdu.ExerciseID = 2;
	TestFalse(TEXT("Different exercise is rejected"), Filter.Accepts(Pdu));

	Pdu.ExerciseID = 1;
	Filter.bFilterSiteID = true;
	Filter.SiteID = 11;
	TestFalse(TEXT("Site filter rejects mismatched site"), Filter.Accepts(Pdu));

	Filter.SiteID = 10;
	Filter.bFilterApplicationID = true;
	Filter.ApplicationID = 21;
	TestFalse(TEXT("Application filter rejects mismatched application"), Filter.Accepts(Pdu));

	Filter.ApplicationID = 20;
	TestTrue(TEXT("All enabled filters match"), Filter.Accepts(Pdu));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISPduRouterRemoveKeyTest, "cesium_dis.DIS.PduRouter.RemoveEntityKey", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISPduRouterRemoveKeyTest::RunTest(const FString& Parameters)
{
	FRemoveEntityPDU RemovePdu;
	RemovePdu.ReceivingEntityID.Site = 1;
	RemovePdu.ReceivingEntityID.Application = 2;
	RemovePdu.ReceivingEntityID.Entity = 3;

	const FEntityID Key = FCesiumDISPduFilter::GetRemoveEntityKey(RemovePdu);
	TestEqual(TEXT("Remove Entity uses ReceivingEntityID as current manager key"), Key.Entity, static_cast<uint16>(3));
	return true;
}

#endif
