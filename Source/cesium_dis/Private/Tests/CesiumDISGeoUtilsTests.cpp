#if WITH_DEV_AUTOMATION_TESTS

#include "CesiumDISGeoUtils.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISGeoUtilsFormatTest, "cesium_dis.DIS.GeoUtils.Format", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISGeoUtilsFormatTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Invalid ECEF formats as unavailable"), FCesiumDISGeoUtils::FormatEcefSummary(FVector::ZeroVector), FString(TEXT("N/A")));
	return true;
}

#endif
