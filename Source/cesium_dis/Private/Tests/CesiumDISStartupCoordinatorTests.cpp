#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/Core/CesiumDISStartupCoordinator.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISStartupCoordinatorRouteTest,
	"cesium_dis.Core.StartupCoordinator.Routing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISStartupCoordinatorRouteTest::RunTest(const FString& Parameters)
{
	TestEqual(
		TEXT("Map selection shows the selector"),
		ACesiumDISStartupCoordinator::ResolveStartupAction(TEXT("MapSelection"), false, ECesiumDISLaunchMode::Game),
		ECesiumDISStartupAction::ShowSelection);
	TestEqual(
		TEXT("Game request enters game startup"),
		ACesiumDISStartupCoordinator::ResolveStartupAction(TEXT("Main"), true, ECesiumDISLaunchMode::Game),
		ECesiumDISStartupAction::StartGame);
	TestEqual(
		TEXT("Camera request enters camera startup"),
		ACesiumDISStartupCoordinator::ResolveStartupAction(TEXT("CameraMode"), true, ECesiumDISLaunchMode::Camera),
		ECesiumDISStartupAction::StartCamera);
	TestEqual(
		TEXT("Camera level without a request returns to selection"),
		ACesiumDISStartupCoordinator::ResolveStartupAction(TEXT("CameraMode"), false, ECesiumDISLaunchMode::Camera),
		ECesiumDISStartupAction::ReturnToSelection);
	TestEqual(
		TEXT("Mismatched request returns to selection"),
		ACesiumDISStartupCoordinator::ResolveStartupAction(TEXT("Main"), true, ECesiumDISLaunchMode::Camera),
		ECesiumDISStartupAction::ReturnToSelection);
	return true;
}

#endif
