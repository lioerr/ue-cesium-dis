#if WITH_DEV_AUTOMATION_TESTS

#include "CesiumDISAirEntity.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISAirEntityExhaustIntensityTest,
    "cesium_dis.DIS.AirEntity.ExhaustIntensity", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAirEntityExhaustIntensityTest::RunTest(const FString& Parameters)
{
    // Speed 0 -> minimum intensity 0.1
    TestEqual(TEXT("ZeroSpeed"), ACesiumDISAirEntity::CalculateExhaustIntensity(0.0f, 1.0f), 0.1f);
    // Speed 300 m/s with scale 1.0 -> 1.0 (capped)
    TestEqual(TEXT("HighSpeed"), ACesiumDISAirEntity::CalculateExhaustIntensity(300.0f, 1.0f), 1.0f);
    // Speed 150 m/s with scale 1.0 -> 0.5
    TestEqual(TEXT("HalfSpeed"), ACesiumDISAirEntity::CalculateExhaustIntensity(150.0f, 1.0f), 0.5f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISAirEntityVerticalGTest,
    "cesium_dis.DIS.AirEntity.VerticalG", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAirEntityVerticalGTest::RunTest(const FString& Parameters)
{
    // No velocity change -> 0 G
    TestEqual(TEXT("NoAccel"), ACesiumDISAirEntity::CalculateVerticalG(
        FVector(0, 0, 0), 0.016f), 0.0f);

    // 9.81 m/s^2 upward over 1 second -> ~1 G
    // In UE units (cm), 981 cm/s^2 = 1 G. Velocity delta of 981 cm/s over 1s.
    const float G = ACesiumDISAirEntity::CalculateVerticalG(
        FVector(0, 0, 981.0f), 1.0f);
    TestTrue(TEXT("OneG"), FMath::IsNearlyEqual(G, 1.0f, 0.05f));

    // 7G threshold: velocity delta 7*981 = 6867 cm/s over 1s
    const float SevenG = ACesiumDISAirEntity::CalculateVerticalG(
        FVector(0, 0, 6867.0f), 1.0f);
    TestTrue(TEXT("SevenG"), FMath::IsNearlyEqual(SevenG, 7.0f, 0.05f));

    return true;
}

#endif
