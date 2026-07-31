#if WITH_DEV_AUTOMATION_TESTS

#include "CesiumDISMainMenuTypes.h"
#include "DIS/Maps/CesiumDISMapConfigRepository.h"
#include "DIS/Maps/CesiumDISUserConfigSaveGame.h"
#include "DIS/UI/SCesiumDISMainMenu.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISMainMenuSettingsSanitizeTest,
	"cesium_dis.DIS.MainMenu.SettingsSanitize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISMainMenuSettingsSanitizeTest::RunTest(const FString& Parameters)
{
	FCesiumDISMainMenuSettings Settings;
	TestEqual(TEXT("Listen address defaults to all interfaces"), Settings.ListenAddress, FString(TEXT("0.0.0.0")));
	TestEqual(TEXT("UDP port defaults to 3001"), Settings.UDPPort, 3001);
	TestEqual(TEXT("Exercise ID defaults to 1"), Settings.ExerciseID, 1);
	TestEqual(TEXT("Entity timeout defaults to 30s"), Settings.EntityTimeoutSeconds, 30.f);
	TestEqual(TEXT("Orbit sensitivity defaults to 1"), Settings.OrbitSensitivity, 1.f);
	TestEqual(TEXT("Zoom sensitivity defaults to 500"), Settings.ZoomSensitivity, 500.f);
	TestTrue(TEXT("Icons are enabled by default"), Settings.bShowIcons);
	TestEqual(TEXT("Icon distance threshold defaults to 1000m"), Settings.IconDistanceThresholdMeters, 1000.f);
	TestEqual(
		TEXT("Movement mode defaults to smoothed dead reckoning"),
		Settings.MovementMode,
		ECesiumDISMovementMode::DeadReckoningSmoothed);

	Settings.ListenAddress = TEXT("   ");
	Settings.UDPPort = 80;
	Settings.ExerciseID = 999;
	Settings.EntityTimeoutSeconds = 0.f;
	Settings.OrbitSensitivity = 100.f;
	Settings.ZoomSensitivity = 0.f;
	Settings.IconDistanceThresholdMeters = 1.f;
	Settings.Sanitize();

	TestEqual(TEXT("Empty listen address sanitizes to 0.0.0.0"), Settings.ListenAddress, FString(TEXT("0.0.0.0")));
	TestEqual(TEXT("UDP port clamps to minimum 1024"), Settings.UDPPort, 1024);
	TestEqual(TEXT("Exercise ID clamps to maximum 255"), Settings.ExerciseID, 255);
	TestEqual(TEXT("Entity timeout clamps to minimum 1s"), Settings.EntityTimeoutSeconds, 1.f);
	TestEqual(TEXT("Orbit sensitivity clamps to maximum 10"), Settings.OrbitSensitivity, 10.f);
	TestEqual(TEXT("Zoom sensitivity clamps to minimum 1"), Settings.ZoomSensitivity, 1.f);
	TestEqual(TEXT("Icon distance clamps to minimum 10m"), Settings.IconDistanceThresholdMeters, 10.f);

	TestTrue(TEXT("AircraftCamera.Sanitize called via global Sanitize"),
		Settings.AircraftCamera.MaxActiveCameras >= 1);

	TestEqual(
		TEXT("Cycle from raw PDU goes to dead reckoning"),
		FCesiumDISMainMenuSettings::CycleMovementMode(ECesiumDISMovementMode::RawPDU),
		ECesiumDISMovementMode::DeadReckoning);
	TestEqual(
		TEXT("Cycle from dead reckoning goes to smoothed"),
		FCesiumDISMainMenuSettings::CycleMovementMode(ECesiumDISMovementMode::DeadReckoning),
		ECesiumDISMovementMode::DeadReckoningSmoothed);
	TestEqual(
		TEXT("Cycle from smoothed goes to raw PDU"),
		FCesiumDISMainMenuSettings::CycleMovementMode(ECesiumDISMovementMode::DeadReckoningSmoothed),
		ECesiumDISMovementMode::RawPDU);

	TestEqual(
		TEXT("Display text for raw PDU"),
		FCesiumDISMainMenuSettings::MovementModeDisplayText(ECesiumDISMovementMode::RawPDU),
		FString(TEXT("原始PDU")));
	TestEqual(
		TEXT("Display text for dead reckoning"),
		FCesiumDISMainMenuSettings::MovementModeDisplayText(ECesiumDISMovementMode::DeadReckoning),
		FString(TEXT("航位推算")));
	TestEqual(
		TEXT("Display text for smoothed"),
		FCesiumDISMainMenuSettings::MovementModeDisplayText(ECesiumDISMovementMode::DeadReckoningSmoothed),
		FString(TEXT("航位推算平滑")));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISMainMenuSimulationActionVisibilityTest,
	"cesium_dis.UI.MainMenu.SimulationActionVisibility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISMainMenuSimulationActionVisibilityTest::RunTest(const FString& Parameters)
{
	TestFalse(
		TEXT("Settings opened from map selection do not show a simulation action"),
		SCesiumDISMainMenu::ShouldShowSimulationAction(false));
	TestTrue(
		TEXT("Simulation menu keeps its bound simulation action"),
		SCesiumDISMainMenu::ShouldShowSimulationAction(true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISMainMenuSettingsSlotOpsTest,
	"cesium_dis.DIS.MainMenu.SlotOperations",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISMainMenuSettingsSlotOpsTest::RunTest(const FString& Parameters)
{
	FCesiumDISMainMenuSettings Settings;
	Settings.AircraftCamera.CameraSlots = {
		FCesiumDISAircraftCameraSlotDefinition(),
		FCesiumDISAircraftCameraSlotDefinition()
	};
	Settings.AircraftCamera.Sanitize();
	const FGuid FirstId = Settings.AircraftCamera.CameraSlots[0].SlotId;
	Settings.MoveAircraftCameraSlot(0, 1);
	TestEqual(TEXT("Moved slot retains ID"), Settings.AircraftCamera.CameraSlots[1].SlotId, FirstId);
	Settings.RemoveAircraftCameraSlot(1);
	TestEqual(TEXT("Remove reduces count"), Settings.AircraftCamera.CameraSlots.Num(), 1);
	Settings.AddAircraftCameraSlot();
	TestEqual(TEXT("Add increases count"), Settings.AircraftCamera.CameraSlots.Num(), 2);
	TestTrue(TEXT("New slot has valid ID"), Settings.AircraftCamera.CameraSlots[1].SlotId.IsValid());

	return true;
}

#endif

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISMainMenuMapEditorTest,
	"cesium_dis.UI.MainMenu.MapEditor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISMainMenuMapEditorTest::RunTest(const FString& Parameters)
{
	TSharedRef<FCesiumDISMapConfigRepository> Repository = MakeShared<FCesiumDISMapConfigRepository>();
	Repository->SetSaveGame(NewObject<UCesiumDISUserConfigSaveGame>(GetTransientPackage()));

	TSharedPtr<SCesiumDISMainMenu> Menu = SNew(SCesiumDISMainMenu)
		.Repository(Repository)
		.InitialSettings(FCesiumDISMainMenuSettings())
		.bHasEnteredSimulation(false);

	FCesiumDISMapProfile First;
	First.DisplayName = TEXT("地图一");
	First.TerrainLayerJson = TEXT("file:///D:/terrain/first/layer.json");
	First.ImagerySource = ECesiumDISMapImagerySource::Tms;
	First.TmsMetadataPath = TEXT("D:/tms/first/tilemapresource.xml");

	FString Error;
	TestTrue(TEXT("新增地图应成功"), Menu->AddMapProfile(First, Error));
	TestEqual(TEXT("新增后应有一个地图"), Repository->GetMaps().Num(), 1);
	const FGuid FirstId = Repository->GetMaps()[0].Id;
	TestTrue(TEXT("第一个地图应成为默认地图"), Repository->GetDefaultMapId() == FirstId);

	FCesiumDISMapProfile Second = First;
	Second.Id.Invalidate();
	Second.DisplayName = TEXT("地图二");
	Second.TerrainLayerJson = TEXT("file:///D:/terrain/second/layer.json");
	Second.TmsMetadataPath = TEXT("D:/tms/second/tilemapresource.xml");
	TestTrue(TEXT("新增第二个地图应成功"), Menu->AddMapProfile(Second, Error));
	const FGuid SecondId = Repository->GetMaps()[1].Id;

	TestTrue(TEXT("禁用地图应成功"), Menu->SetMapEnabled(FirstId, false, Error));
	TestFalse(TEXT("禁用地图不应保持默认"), Repository->GetDefaultMapId() == FirstId);
	TestTrue(TEXT("启用地图应成功"), Menu->SetMapEnabled(FirstId, true, Error));
	TestTrue(TEXT("设置默认地图应成功"), Menu->SetDefaultMapProfile(FirstId, Error));
	TestTrue(TEXT("默认地图应更新"), Repository->GetDefaultMapId() == FirstId);

	TestTrue(TEXT("排序应成功"), Menu->MoveMapProfile(0, 1, Error));
	TestTrue(TEXT("排序应交换两个地图"), Repository->GetMaps()[1].Id == FirstId);

	FCesiumDISMapProfile Updated = Repository->GetMaps()[1];
	Updated.DisplayName = TEXT("地图一已编辑");
	TestTrue(TEXT("编辑地图应成功"), Menu->UpdateMapProfile(Updated, Error));
	TestEqual(TEXT("编辑后的名称应保留"), Repository->GetMaps()[1].DisplayName, TEXT("地图一已编辑"));

	TestTrue(TEXT("删除地图应成功"), Menu->RemoveMapProfile(SecondId, Error));
	TestEqual(TEXT("删除后应保留一个地图"), Repository->GetMaps().Num(), 1);
	return true;
}

#endif
