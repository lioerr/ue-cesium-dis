#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISCameraTypes.h"
#include "DIS/CesiumDISCameraRigComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISCameraModeTextTest, "cesium_dis.DIS.Camera.ModeText", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCameraModeTextTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Free flying text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::FreeFlying), FString(TEXT("自由飞行")));
	TestEqual(TEXT("Direct view text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::DirectView), FString(TEXT("直接视角")));
	TestEqual(TEXT("Local orbit text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::LocalOrbit), FString(TEXT("本地环绕")));
	TestEqual(TEXT("World orbit text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::WorldOrbit), FString(TEXT("世界环绕")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISCameraModeStateTest, "cesium_dis.DIS.Camera.StateTransitions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCameraModeStateTest::RunTest(const FString& Parameters)
{
	UCesiumDISCameraRigComponent* Rig = NewObject<UCesiumDISCameraRigComponent>();
	TestEqual(TEXT("Default mode is FreeFlying"), Rig->GetViewMode(), ECesiumDISEntityViewMode::FreeFlying);

	Rig->SetViewModeForTest(ECesiumDISEntityViewMode::DirectView);
	TestEqual(TEXT("DirectView can be selected"), Rig->GetViewMode(), ECesiumDISEntityViewMode::DirectView);

	Rig->SetViewModeForTest(ECesiumDISEntityViewMode::WorldOrbit);
	TestEqual(TEXT("WorldOrbit can be selected"), Rig->GetViewMode(), ECesiumDISEntityViewMode::WorldOrbit);

	Rig->ClearTrackedEntityForTest();
	TestEqual(TEXT("Missing tracked entity restores FreeFlying"), Rig->GetViewMode(), ECesiumDISEntityViewMode::FreeFlying);
	return true;
}

#endif
