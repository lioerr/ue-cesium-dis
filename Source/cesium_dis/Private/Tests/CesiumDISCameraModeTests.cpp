#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISCameraTypes.h"
#include "DIS/CesiumDISCameraRigComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISCameraModeTextTest, "cesium_dis.DIS.Camera.ModeText", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCameraModeTextTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Free flying text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::FreeFlying), FString(TEXT("自由飞行")));
	TestEqual(TEXT("Focus text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::Focus), FString(TEXT("聚焦")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISCameraModeStateTest, "cesium_dis.DIS.Camera.StateTransitions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCameraModeStateTest::RunTest(const FString& Parameters)
{
	UCesiumDISCameraRigComponent* Rig = NewObject<UCesiumDISCameraRigComponent>();
	TestEqual(TEXT("Default mode is FreeFlying"), Rig->GetViewMode(), ECesiumDISEntityViewMode::FreeFlying);

	Rig->SetViewModeForTest(ECesiumDISEntityViewMode::Focus);
	TestEqual(TEXT("Focus can be selected"), Rig->GetViewMode(), ECesiumDISEntityViewMode::Focus);

	Rig->ClearTrackedEntityForTest();
	TestEqual(TEXT("Missing tracked entity restores FreeFlying"), Rig->GetViewMode(), ECesiumDISEntityViewMode::FreeFlying);
	return true;
}

#endif
