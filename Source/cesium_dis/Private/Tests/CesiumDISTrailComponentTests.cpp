#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISTrailComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISTrailComponentHistoryTest, "cesium_dis.DIS.TrailComponent.HistoryCap", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISTrailComponentHistoryTest::RunTest(const FString& Parameters)
{
	UCesiumDISTrailComponent* Trail = NewObject<UCesiumDISTrailComponent>();
	Trail->SetMaxTrailPoints(3);
	Trail->AppendEcefPoint(FVector(1.0, 0.0, 0.0));
	Trail->AppendEcefPoint(FVector(2.0, 0.0, 0.0));
	Trail->AppendEcefPoint(FVector(3.0, 0.0, 0.0));
	Trail->AppendEcefPoint(FVector(4.0, 0.0, 0.0));

	TestEqual(TEXT("Trail is capped"), Trail->GetEcefPoints().Num(), 3);
	TestEqual(TEXT("Oldest point is dropped"), Trail->GetEcefPoints()[0], FVector(2.0, 0.0, 0.0));
	Trail->ClearTrail();
	TestEqual(TEXT("Clear removes all points"), Trail->GetEcefPoints().Num(), 0);
	return true;
}

#endif
