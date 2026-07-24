#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h"
#include "DIS/AircraftCamera/CesiumDISAircraftCameraService.h"
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"
#include "DIS/AircraftCamera/CesiumDISAircraftVideoStreamer.h"
#include "DIS/UI/CesiumDISMainMenuTypes.h"
#include "CesiumCameraManager.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"

#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraDomainTest,
	"cesium_dis.DIS.AircraftCamera.Domain",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraDomainTest::RunTest(const FString& Parameters)
{
	FEntityStatePDU GroundPdu;
	GroundPdu.EntityType.Domain = 1;
	TestFalse(
		TEXT("Land-domain entity is not treated as an aircraft"),
		UCesiumDISAircraftCameraService::IsAircraftPdu(GroundPdu));

	FEntityStatePDU AircraftPdu;
	AircraftPdu.EntityType.Domain = 2;
	TestTrue(
		TEXT("Air-domain entity is treated as an aircraft"),
		UCesiumDISAircraftCameraService::IsAircraftPdu(AircraftPdu));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraServiceRoutingTest,
	"cesium_dis.DIS.AircraftCamera.DomainRouting",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraServiceRoutingTest::RunTest(const FString&)
{
	FEntityStatePDU AirPdu;
	AirPdu.EntityType.Domain = 2;
	FEntityStatePDU LandPdu;
	LandPdu.EntityType.Domain = 1;
	TestTrue(TEXT("Air domain is eligible"),
		UCesiumDISAircraftCameraService::IsAircraftPdu(AirPdu));
	TestFalse(TEXT("Land domain is ineligible"),
		UCesiumDISAircraftCameraService::IsAircraftPdu(LandPdu));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraStreamerIdTest,
	"cesium_dis.DIS.AircraftCamera.StreamerId",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraStreamerIdTest::RunTest(const FString&)
{
	UCesiumDISAircraftCameraComponent* Camera =
		NewObject<UCesiumDISAircraftCameraComponent>();
	Camera->SetStreamerId(TEXT("aircraft-1-2-3"));
	TestEqual(TEXT("StreamerId uses aircraft-site-application-entity"), Camera->GetStreamerId(), FString(TEXT("aircraft-1-2-3")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftVideoAvailabilityTest,
	"cesium_dis.DIS.AircraftCamera.VideoAvailability",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftVideoAvailabilityTest::RunTest(const FString&)
{
	TestFalse(
		TEXT("Null render target cannot stream"),
		FCesiumDISAircraftVideoStreamer::CanStart(nullptr));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraOverrideMergeTest,
	"cesium_dis.DIS.AircraftCamera.OverrideMerge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraOverrideMergeTest::RunTest(const FString& Parameters)
{
	FCesiumDISAircraftCameraSettings Defaults;
	Defaults.RelativeLocationMeters = FVector(1.0, 2.0, -3.0);
	Defaults.Width = 1280;
	Defaults.Height = 720;

	FCesiumDISAircraftCameraOverrides Overrides;
	Overrides.bOverrideWidth = true;
	Overrides.Width = 1920;

	const FCesiumDISAircraftCameraConfig Config = FCesiumDISAircraftCameraConfig::Merge(Defaults, Overrides);
	TestEqual(TEXT("Width is overridden"), Config.Width, 1920);
	TestEqual(TEXT("Height inherits default"), Config.Height, 720);
	TestTrue(TEXT("Location inherits default"), Config.RelativeLocationMeters.Equals(FVector(1.0, 2.0, -3.0)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraSanitizeTest,
	"cesium_dis.DIS.AircraftCamera.Sanitize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraSanitizeTest::RunTest(const FString& Parameters)
{
	FCesiumDISMainMenuSettings MainMenuSettings;
	FCesiumDISAircraftCameraSettings& Settings = MainMenuSettings.AircraftCamera;
	Settings.Width = 127;
	Settings.Height = 5001;
	Settings.FrameRate = 200;
	Settings.HorizontalFovDegrees = 171.0f;
	Settings.BitrateKbps = 249;
	Settings.MaxActiveCameras = 17;
	Settings.MaxStreamSubscribers = 0;
	Settings.SignallingAddress = TEXT("  ");
	Settings.SignallingPort = 70000;
	MainMenuSettings.Sanitize();

	TestEqual(TEXT("Width rounds up to even"), Settings.Width, 128);
	TestEqual(TEXT("Height clamps to maximum"), Settings.Height, 4096);
	TestEqual(TEXT("Frame rate clamps"), Settings.FrameRate, 60);
	TestEqual(TEXT("FOV clamps"), Settings.HorizontalFovDegrees, 170.0f);
	TestEqual(TEXT("Bitrate clamps"), Settings.BitrateKbps, 250);
	TestEqual(TEXT("Max active cameras clamps"), Settings.MaxActiveCameras, 16);
	TestEqual(TEXT("Max subscribers clamps"), Settings.MaxStreamSubscribers, 1);
	TestEqual(TEXT("Empty signalling address falls back"), Settings.SignallingAddress, FString(TEXT("127.0.0.1")));
	TestEqual(TEXT("Signalling port clamps"), Settings.SignallingPort, 65535);
	TestEqual(
		TEXT("Signalling URL uses sanitized address and port"),
		Settings.MakeSignallingServerURL(),
		FString(TEXT("ws://127.0.0.1:65535")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraMountedTransformTest,
	"cesium_dis.DIS.AircraftCamera.MountedTransform",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraMountedTransformTest::RunTest(const FString& Parameters)
{
	FCesiumDISAircraftCameraSettings Defaults;
	Defaults.RelativeLocationMeters = FVector(1.25, -3.5, 0.75);
	Defaults.RelativeRotation = FRotator(15.0, 30.0, -20.0);
	Defaults.CameraLocalAxisCorrection = FRotator(-10.0, 25.0, 35.0);

	const FCesiumDISAircraftCameraConfig Config = FCesiumDISAircraftCameraConfig::Merge(Defaults, FCesiumDISAircraftCameraOverrides());
	const FTransform AircraftTransform(
		FRotator(12.0, -47.0, 28.0),
		FVector(1200.0, -650.0, 340.0),
		FVector(1.0, 1.0, 1.0));
	const FQuat ExpectedRelativeRotation = (
		Config.CameraLocalAxisCorrection.Quaternion() * Config.RelativeRotation.Quaternion()).GetNormalized();
	const FTransform ExpectedTransform = AircraftTransform * FTransform(
		ExpectedRelativeRotation,
		Config.RelativeLocationMeters * 100.0,
		FVector::OneVector);
	const FTransform MountedTransform = FCesiumDISAircraftCameraConfig::MakeMountedTransform(AircraftTransform, Config);

	TestTrue(TEXT("Mounted location matches composed transform"), MountedTransform.GetLocation().Equals(ExpectedTransform.GetLocation(), 0.01));
	TestTrue(
		TEXT("Mounted rotation matches composed transform"),
		FMath::IsNearlyEqual(
			FMath::Abs(MountedTransform.GetRotation() | ExpectedTransform.GetRotation()),
			1.0,
			KINDA_SMALL_NUMBER));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraDemandTest,
	"cesium_dis.DIS.AircraftCamera.Demand",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraDemandTest::RunTest(const FString& Parameters)
{
	FCesiumDISAircraftCameraDemand Demand;
	TestFalse(TEXT("Initial demand is inactive"), Demand.IsActive());
	TestFalse(TEXT("Initial preview request is false"), Demand.bPreviewRequested);

	Demand.SetPreviewRequested(true);
	TestTrue(TEXT("Preview activates demand"), Demand.IsActive());
	TestTrue(TEXT("Preview request is stored"), Demand.bPreviewRequested);

	Demand.SetStreamSubscriberCount(2);
	TestTrue(TEXT("Preview and subscribers keep demand active"), Demand.IsActive());

	Demand.SetPreviewRequested(false);
	TestTrue(TEXT("Subscribers keep demand active after preview clears"), Demand.IsActive());

	Demand.SetStreamSubscriberCount(0);
	TestFalse(TEXT("Cleared preview and subscribers deactivate demand"), Demand.IsActive());

	Demand.SetStreamSubscriberCount(-1);
	TestEqual(TEXT("Subscriber count cannot be negative"), Demand.StreamSubscriberCount, 0);
	TestFalse(TEXT("Cleared demand is inactive"), Demand.IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraLocationOverflowTest,
	"cesium_dis.DIS.AircraftCamera.LocationOverflow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraLocationOverflowTest::RunTest(const FString& Parameters)
{
	FCesiumDISAircraftCameraSettings Settings;
	Settings.RelativeLocationMeters = FVector(std::numeric_limits<double>::max(), 1.0, -1.0);
	Settings.Sanitize();

	const FVector RelativeLocationCentimeters = Settings.RelativeLocationMeters * 100.0;
	TestFalse(TEXT("Sanitized location converts to finite centimeters"), RelativeLocationCentimeters.ContainsNaN());
	TestTrue(TEXT("Overflowing location falls back to default"), Settings.RelativeLocationMeters.Equals(FVector(0.0, 0.0, -2.0)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraFiniteValuesTest,
	"cesium_dis.DIS.AircraftCamera.FiniteValues",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraFiniteValuesTest::RunTest(const FString& Parameters)
{
	FCesiumDISAircraftCameraSettings Settings;
	Settings.RelativeLocationMeters = FVector(std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0);
	Settings.RelativeRotation = FRotator(std::numeric_limits<double>::infinity(), 0.0, 0.0);
	Settings.CameraLocalAxisCorrection = FRotator(0.0, std::numeric_limits<double>::quiet_NaN(), 0.0);
	Settings.Sanitize();

	TestTrue(TEXT("Location falls back to finite default"), Settings.RelativeLocationMeters.Equals(FVector(0.0, 0.0, -2.0)));
	TestTrue(TEXT("Rotation falls back to finite default"), Settings.RelativeRotation.Equals(FRotator(90.0, 0.0, 0.0)));
	TestTrue(TEXT("Axis correction falls back to zero"), Settings.CameraLocalAxisCorrection.IsZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraComponentLifecycleTest,
	"cesium_dis.DIS.AircraftCamera.ComponentLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraComponentLifecycleTest::RunTest(const FString& Parameters)
{
	const FName WorldName = MakeUniqueObjectName(
		GetTransientPackage(),
		UWorld::StaticClass(),
		TEXT("AircraftCameraComponentTestWorld"));
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, WorldName);
	FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
	WorldContext.SetCurrentWorld(World);

	ACesiumCameraManager* CameraManager = World->SpawnActor<ACesiumCameraManager>();
	CameraManager->UseSceneCapturesInLevel = false;
	ACesiumCameraManager* AutomaticCameraManager = World->SpawnActor<ACesiumCameraManager>();
	AutomaticCameraManager->UseSceneCapturesInLevel = true;

	AActor* Owner = World->SpawnActor<AActor>();
	USceneComponent* Root = NewObject<USceneComponent>(Owner, TEXT("TestRoot"));
	Owner->SetRootComponent(Root);
	Owner->AddInstanceComponent(Root);
	Root->RegisterComponent();

	UCesiumDISAircraftCameraComponent* Camera =
		NewObject<UCesiumDISAircraftCameraComponent>(Owner, TEXT("AircraftCamera"));
	Owner->AddInstanceComponent(Camera);
	Camera->RegisterComponent();

	FCesiumDISAircraftCameraConfig Configuration;
	Configuration.Width = 320;
	Configuration.Height = 180;
	Configuration.HorizontalFovDegrees = 82.0f;
	Camera->ApplyConfiguration(Configuration);
	TestEqual(TEXT("Camera exposes configured preview width"), Camera->GetConfiguration().Width, 320);
	TestEqual(TEXT("Camera exposes configured preview height"), Camera->GetConfiguration().Height, 180);
	TestEqual(TEXT("Camera exposes configured preview FOV"), Camera->GetConfiguration().HorizontalFovDegrees, 82.0f);
	Camera->SetCameraEnabled(true);
	Camera->SetPreviewRequested(true);

	UTextureRenderTarget2D* InitialRenderTarget = Camera->GetRenderTarget();
	TestTrue(TEXT("Active camera creates a render target"), IsValid(InitialRenderTarget));
	TestTrue(TEXT("Active camera reports capture active"), Camera->IsCaptureActive());
	USceneCaptureComponent2D* InitialCapture = Camera->GetSceneCaptureComponent();
	TestTrue(TEXT("Active camera creates a scene capture"), IsValid(InitialCapture));
	TestTrue(TEXT("Scene capture targets the active render target"), InitialCapture->TextureTarget == InitialRenderTarget);
	ASceneCapture2D* InitialProxy = Camera->GetCaptureProxyActor();
	TestTrue(TEXT("Capture proxy is explicitly registered with Cesium"), CameraManager->SceneCaptures.Contains(InitialProxy));
	TestTrue(
		TEXT("Capture proxy registers even when automatic scene capture discovery is enabled"),
		AutomaticCameraManager->SceneCaptures.Contains(InitialProxy));

	Camera->SetPreviewRequested(false);
	TestNull(TEXT("No demand clears render target"), Camera->GetRenderTarget());
	TestFalse(TEXT("No demand deactivates capture"), Camera->IsCaptureActive());
	TestNull(TEXT("Released render target frees its GPU resource"), InitialRenderTarget->GetResource());
	TestFalse(TEXT("Released capture unregisters from Cesium"), CameraManager->SceneCaptures.Contains(InitialProxy));
	TestFalse(
		TEXT("Released capture unregisters from automatic Cesium manager"),
		AutomaticCameraManager->SceneCaptures.Contains(InitialProxy));

	Camera->SetPreviewRequested(true);
	UTextureRenderTarget2D* RecreatedRenderTarget = Camera->GetRenderTarget();
	TestTrue(TEXT("Demand recreates a render target"), IsValid(RecreatedRenderTarget));
	TestNotEqual(TEXT("Recreated demand uses a new render target"), RecreatedRenderTarget, InitialRenderTarget);

	Configuration.Width = 640;
	Camera->ApplyConfiguration(Configuration);
	UTextureRenderTarget2D* ResizedRenderTarget = Camera->GetRenderTarget();
	USceneCaptureComponent2D* ResizedCapture = Camera->GetSceneCaptureComponent();
	TestNotEqual(TEXT("Resolution changes replace the render target"), ResizedRenderTarget, RecreatedRenderTarget);
	TestTrue(TEXT("Resized capture binds the replacement render target"), ResizedCapture->TextureTarget == ResizedRenderTarget);

	Camera->SetCameraEnabled(false);
	TestNull(TEXT("Disabled camera clears render target"), Camera->GetRenderTarget());
	TestFalse(TEXT("Disabled camera deactivates capture"), Camera->IsCaptureActive());

	Camera->SetCameraEnabled(true);
	TestTrue(TEXT("Demand is retained while disabled and recreates capture"), Camera->IsCaptureActive());
	TestTrue(TEXT("Re-enabled camera recreates render target"), IsValid(Camera->GetRenderTarget()));

	ASceneCapture2D* DestroyedProxy = Camera->GetCaptureProxyActor();
	Camera->DestroyComponent();
	TestNull(TEXT("DestroyComponent clears render target before owner destruction"), Camera->GetRenderTarget());
	TestNull(TEXT("DestroyComponent clears capture proxy before owner destruction"), Camera->GetCaptureProxyActor());
	TestFalse(TEXT("DestroyComponent removes explicit Cesium registration"), CameraManager->SceneCaptures.Contains(DestroyedProxy));
	TestFalse(
		TEXT("DestroyComponent removes automatic Cesium registration"),
		AutomaticCameraManager->SceneCaptures.Contains(DestroyedProxy));

	Owner->Destroy();
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	return true;
}

#endif
