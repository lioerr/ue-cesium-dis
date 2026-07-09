#if WITH_DEV_AUTOMATION_TESTS

#include "CesiumDISLandEntity.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISLandEntityDustThresholdTest,
    "cesium_dis.DIS.LandEntity.DustThreshold", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISLandEntityDustThresholdTest::RunTest(const FString& Parameters)
{
    // Speed below threshold -> no dust
    TestFalse(TEXT("BelowThreshold"), ACesiumDISLandEntity::ShouldActivateDust(3.0f, 5.0f));
    // Speed at threshold -> dust
    TestTrue(TEXT("AtThreshold"), ACesiumDISLandEntity::ShouldActivateDust(5.0f, 5.0f));
    // Speed above threshold -> dust
    TestTrue(TEXT("AboveThreshold"), ACesiumDISLandEntity::ShouldActivateDust(15.0f, 5.0f));
    // Zero speed -> no dust
    TestFalse(TEXT("ZeroSpeed"), ACesiumDISLandEntity::ShouldActivateDust(0.0f, 5.0f));
    return true;
}

#endif
