#if WITH_DEV_AUTOMATION_TESTS

#include "CesiumDISEntityActor.h"
#include "CesiumDISAirEntity.h"
#include "CesiumDISLandEntity.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityRoutingTest,
    "cesium_dis.DIS.EntityRouting.Domain", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityRoutingTest::RunTest(const FString& Parameters)
{
    // Domain 2 (Air) -> ACesiumDISAirEntity is child of base
    TestTrue(TEXT("AirIsChildOfBase"),
        ACesiumDISAirEntity::StaticClass()->IsChildOf(ACesiumDISEntityActor::StaticClass()));

    // Domain 1 (Land) -> ACesiumDISLandEntity is child of base
    TestTrue(TEXT("LandIsChildOfBase"),
        ACesiumDISLandEntity::StaticClass()->IsChildOf(ACesiumDISEntityActor::StaticClass()));

    // Air and Land are different classes
    TestNotEqual(TEXT("AirNotLand"),
        ACesiumDISAirEntity::StaticClass(),
        ACesiumDISLandEntity::StaticClass());

    return true;
}

#endif
