#if WITH_DEV_AUTOMATION_TESTS

#include "CesiumDISSettings.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISSettingsDefaultsTest, "cesium_dis.DIS.Settings.Defaults", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISSettingsDefaultsTest::RunTest(const FString& Parameters)
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	TestNotNull(TEXT("Settings object exists"), Settings);
	TestEqual(TEXT("Receive address defaults to all interfaces"), Settings->Receive.ReceiveAddress, FString(TEXT("0.0.0.0")));
	TestEqual(TEXT("Receive port defaults to reference sender port"), Settings->Receive.ReceivePort, 3001);
	TestEqual(TEXT("Exercise ID defaults to active demo exercise"), static_cast<int32>(Settings->Receive.ExerciseID), 1);
	TestFalse(TEXT("Auto connect receive is disabled; demo UI/subsystem controls socket"), Settings->Receive.bAutoConnectReceive);
	TestTrue(TEXT("Loopback receive is enabled for local DIS testing"), Settings->Receive.bAllowLoopback);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISVisualizationSettingsDefaultsTest, "cesium_dis.DIS.Settings.VisualizationDefaults", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISVisualizationSettingsDefaultsTest::RunTest(const FString& Parameters)
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	TestTrue(TEXT("Labels are enabled by default"), Settings->Visualization.bShowLabels);
	TestFalse(TEXT("Trails are disabled by default"), Settings->Visualization.bShowTrails);
	TestEqual(TEXT("Trail point cap has safe default"), Settings->Visualization.MaxTrailPointsPerEntity, 120);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISCaptureHttpSettingsDefaultsTest,
	"cesium_dis.DIS.Settings.CaptureHttpDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCaptureHttpSettingsDefaultsTest::RunTest(const FString& Parameters)
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	TestTrue(TEXT("Capture HTTP enabled"), Settings->CaptureHttp.bEnableCaptureHttp);
	TestEqual(TEXT("Default port"), Settings->CaptureHttp.Port, 8787);
	TestTrue(TEXT("Localhost only"), Settings->CaptureHttp.bBindLocalhostOnly);
	return true;
}

#endif
