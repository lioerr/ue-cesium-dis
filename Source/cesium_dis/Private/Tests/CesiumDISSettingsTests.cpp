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
	TestEqual(TEXT("Default max active cameras"), Settings->AircraftCamera.MaxActiveCameras, 4);
	TestEqual(TEXT("Default max stream subscribers"), Settings->AircraftCamera.MaxStreamSubscribers, 8);
	TestEqual(TEXT("Default signalling address"), Settings->AircraftCamera.SignallingAddress, FString(TEXT("127.0.0.1")));
	TestEqual(TEXT("Default signalling port"), Settings->AircraftCamera.SignallingPort, 8888);

	TestTrue(TEXT("At least one global slot exists"), Settings->AircraftCamera.CameraSlots.Num() > 0);
	if (Settings->AircraftCamera.CameraSlots.Num() > 0)
	{
		const FCesiumDISAircraftCameraSlotDefinition& Slot = Settings->AircraftCamera.CameraSlots[0];
		TestTrue(TEXT("Default slot has stable ID"), Slot.SlotId.IsValid());
		TestEqual(TEXT("Default slot width"), Slot.Width, 1280);
		TestEqual(TEXT("Default slot height"), Slot.Height, 720);
	}

	FCesiumDISAircraftCameraSlotDefinition DefaultSlot;
	TestEqual(TEXT("Default slot frame rate is 30"), DefaultSlot.FrameRate, 30);
	TestEqual(TEXT("Default slot horizontal FOV is 70"), DefaultSlot.HorizontalFovDegrees, 70.0f);
	TestEqual(TEXT("Default slot bitrate is 4000"), DefaultSlot.BitrateKbps, 4000);
	TestTrue(TEXT("Default slot location Z is -2"), FMath::IsNearlyEqual(DefaultSlot.RelativeLocationMeters.Z, -2.0));
	TestTrue(TEXT("Default slot rotation pitch is 90"), FMath::IsNearlyEqual(DefaultSlot.RelativeRotation.Pitch, 90.0));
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
