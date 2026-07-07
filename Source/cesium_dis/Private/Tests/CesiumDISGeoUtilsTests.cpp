#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISGeoUtils.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISGeoUtilsDistanceTest, "cesium_dis.DIS.GeoUtils.Distance", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISGeoUtilsDistanceTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Distance between nearby ECEF points is computed in meters"), FMath::IsNearlyEqual(FCesiumDISGeoUtils::DistanceMeters(FVector(6378137.0, 0.0, 0.0), FVector(6378138.0, 0.0, 0.0)), 1.0f));
	TestEqual(TEXT("Invalid ECEF formats as unavailable"), FCesiumDISGeoUtils::FormatEcefSummary(FVector::ZeroVector), FString(TEXT("N/A")));
	return true;
}

#endif
