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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISAircraftCameraSettingsDefaultsTest, "cesium_dis.DIS.Settings.AircraftCameraDefaults", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraSettingsDefaultsTest::RunTest(const FString& Parameters)
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	TestNotNull(TEXT("Settings object exists"), Settings);
	TestEqual(TEXT("Aircraft camera relative location X defaults to 0m"), Settings->AircraftCamera.RelativeLocationMeters.X, 0.0);
	TestEqual(TEXT("Aircraft camera relative location Y defaults to 0m"), Settings->AircraftCamera.RelativeLocationMeters.Y, 0.0);
	TestEqual(TEXT("Aircraft camera relative location Z defaults to -2m"), Settings->AircraftCamera.RelativeLocationMeters.Z, -2.0);
	TestEqual(TEXT("Aircraft camera relative rotation pitch defaults to 90 degrees"), Settings->AircraftCamera.RelativeRotation.Pitch, 90.0);
	TestEqual(TEXT("Aircraft camera relative rotation yaw defaults to 0 degrees"), Settings->AircraftCamera.RelativeRotation.Yaw, 0.0);
	TestEqual(TEXT("Aircraft camera relative rotation roll defaults to 0 degrees"), Settings->AircraftCamera.RelativeRotation.Roll, 0.0);
	TestEqual(TEXT("Aircraft camera axis correction pitch defaults to 0 degrees"), Settings->AircraftCamera.CameraLocalAxisCorrection.Pitch, 0.0);
	TestEqual(TEXT("Aircraft camera axis correction yaw defaults to 0 degrees"), Settings->AircraftCamera.CameraLocalAxisCorrection.Yaw, 0.0);
	TestEqual(TEXT("Aircraft camera axis correction roll defaults to 0 degrees"), Settings->AircraftCamera.CameraLocalAxisCorrection.Roll, 0.0);
	TestEqual(TEXT("Aircraft camera width defaults to 1280"), Settings->AircraftCamera.Width, 1280);
	TestEqual(TEXT("Aircraft camera height defaults to 720"), Settings->AircraftCamera.Height, 720);
	TestEqual(TEXT("Aircraft camera frame rate defaults to 30"), Settings->AircraftCamera.FrameRate, 30);
	TestEqual(TEXT("Aircraft camera horizontal FOV defaults to 70 degrees"), Settings->AircraftCamera.HorizontalFovDegrees, 70.0f);
	TestEqual(TEXT("Aircraft camera bitrate defaults to 4000 Kbps"), Settings->AircraftCamera.BitrateKbps, 4000);
	TestEqual(TEXT("Aircraft camera active camera cap defaults to 4"), Settings->AircraftCamera.MaxActiveCameras, 4);
	TestEqual(TEXT("Aircraft camera stream subscriber cap defaults to 8"), Settings->AircraftCamera.MaxStreamSubscribers, 8);
	TestEqual(TEXT("Aircraft camera signalling address defaults to localhost"), Settings->AircraftCamera.SignallingAddress, FString(TEXT("127.0.0.1")));
	TestEqual(TEXT("Aircraft camera signalling port defaults to 8888"), Settings->AircraftCamera.SignallingPort, 8888);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISVisualizationSettingsDefaultsTest, "cesium_dis.DIS.Settings.VisualizationDefaults", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISVisualizationSettingsDefaultsTest::RunTest(const FString& Parameters)
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	TestTrue(TEXT("Labels are enabled by default"), Settings->Visualization.bShowLabels);
	TestTrue(TEXT("Icons are enabled by default"), Settings->Visualization.bShowIcons);
	TestEqual(TEXT("Icon distance threshold defaults to 1000m"), Settings->Visualization.IconDistanceThresholdMeters, 1000.0f);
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
	TestTrue(TEXT("Tile settle seconds positive"), Settings->CaptureHttp.TileSettleSeconds > 0.0f);
	return true;
}

#endif
