#if WITH_DEV_AUTOMATION_TESTS

#include "CesiumDISEntityActor.h"
#include "CesiumDISAirEntity.h"
#include "CesiumDISLandEntity.h"
#include "CesiumDISStateConverter.h"
#include "DISReceiveComponent.h"
#include "DISInterface.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISGrillComponentTest,
    "cesium_dis.DIS.GRILL.ComponentConfig", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISGrillComponentTest::RunTest(const FString& Parameters)
{
    // Verify that ACesiumDISEntityActor implements IDISInterface
    TestTrue(TEXT("ActorImplementsIDISInterface"),
        ACesiumDISEntityActor::StaticClass()->ImplementsInterface(UDISInterface::StaticClass()));

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISGrillJumpRejectionTest,
    "cesium_dis.DIS.GRILL.JumpRejection", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISGrillJumpRejectionTest::RunTest(const FString& Parameters)
{
    // Verify jump detection logic (moved from deleted UCesiumDISReceiveComponent)
    // We test the static helper directly
    FVector Near(6378137.0, 0.0, 0.0);
    FVector Far(6378137.0 + 1000000.0, 0.0, 0.0);

    TestFalse(TEXT("NearbyEcefNotLargeJump"),
        FCesiumDISStateConverter::IsLargeJump(Near, FVector(6378138.0, 0.0, 0.0), 1000.0f));
    TestTrue(TEXT("FarEcefIsLargeJump"),
        FCesiumDISStateConverter::IsLargeJump(Near, Far, 1000.0f));

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISGrillSubclassTest,
    "cesium_dis.DIS.GRILL.SubclassInheritance", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISGrillSubclassTest::RunTest(const FString& Parameters)
{
    // Verify Air and Land are still children of base
    TestTrue(TEXT("AirIsChildOfBase"),
        ACesiumDISAirEntity::StaticClass()->IsChildOf(ACesiumDISEntityActor::StaticClass()));

    TestTrue(TEXT("LandIsChildOfBase"),
        ACesiumDISLandEntity::StaticClass()->IsChildOf(ACesiumDISEntityActor::StaticClass()));

    TestNotEqual(TEXT("AirNotLand"),
        ACesiumDISAirEntity::StaticClass(),
        ACesiumDISLandEntity::StaticClass());

    return true;
}

#endif
