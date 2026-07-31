#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/Core/CesiumDISGameMode.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISStartupCoordinatorLevelTest,
	"cesium_dis.Core.GameMode.StartupCoordinatorLevels",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISStartupCoordinatorLevelTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("MapSelection creates a coordinator"),
		ACesiumDISGameMode::RequiresStartupCoordinator(TEXT("MapSelection")));
	TestTrue(TEXT("CameraMode creates a coordinator"),
		ACesiumDISGameMode::RequiresStartupCoordinator(TEXT("CameraMode")));
	TestTrue(TEXT("Main creates a coordinator"),
		ACesiumDISGameMode::RequiresStartupCoordinator(TEXT("Main")));
	TestFalse(TEXT("Unrelated map does not create a coordinator"),
		ACesiumDISGameMode::RequiresStartupCoordinator(TEXT("Sandbox")));
	return true;
}

#endif
