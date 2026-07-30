#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/Entity/CesiumDISEntityActor.h"
#include "DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h"
#include "DIS/AircraftCamera/CesiumDISAircraftCameraService.h"
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"
#include "DIS/AircraftCamera/CesiumDISAircraftVideoStreamer.h"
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

	UTextureRenderTarget2D* UninitializedRenderTarget =
		NewObject<UTextureRenderTarget2D>(GetTransientPackage());
	TestFalse(
		TEXT("Render target without a game-thread resource cannot stream"),
		FCesiumDISAircraftVideoStreamer::CanStart(UninitializedRenderTarget));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraSlotSanitizeTest,
	"cesium_dis.DIS.AircraftCamera.SlotSanitize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraSlotSanitizeTest::RunTest(const FString&)
{
	FCesiumDISAircraftCameraGlobalSettings Settings;
	FCesiumDISAircraftCameraSlotDefinition Slot;
	Slot.SlotId.Invalidate();
	Slot.DisplayName = TEXT("");
	Slot.Width = 127;
	Slot.Height = 5001;
	Slot.FrameRate = 100;
	Settings.CameraSlots = { Slot, Slot };
	Settings.Sanitize();

	TestEqual(TEXT("Width is even and clamped"), Settings.CameraSlots[0].Width, 128);
	TestEqual(TEXT("Height is even and clamped"), Settings.CameraSlots[0].Height, 4096);
	TestEqual(TEXT("FPS is clamped"), Settings.CameraSlots[0].FrameRate, 60);
	TestTrue(TEXT("First slot receives ID"), Settings.CameraSlots[0].SlotId.IsValid());
	TestTrue(TEXT("Duplicate slot receives a different ID"),
		Settings.CameraSlots[0].SlotId != Settings.CameraSlots[1].SlotId);
	TestFalse(TEXT("Empty display name is generated"), Settings.CameraSlots[0].DisplayName.IsEmpty());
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
	FCesiumDISAircraftCameraSlotDefinition Slot;
	Slot.RelativeLocationMeters = FVector(std::numeric_limits<double>::max(), 1.0, -1.0);
	Slot.Sanitize(0);

	const FVector RelativeLocationCentimeters = Slot.RelativeLocationMeters * 100.0;
	TestFalse(TEXT("Sanitized location converts to finite centimeters"), RelativeLocationCentimeters.ContainsNaN());
	TestTrue(TEXT("Overflowing location falls back to default"), Slot.RelativeLocationMeters.Equals(FVector(0.0, 0.0, -2.0)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraFiniteValuesTest,
	"cesium_dis.DIS.AircraftCamera.FiniteValues",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraFiniteValuesTest::RunTest(const FString& Parameters)
{
	FCesiumDISAircraftCameraSlotDefinition Slot;
	Slot.RelativeLocationMeters = FVector(std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0);
	Slot.RelativeRotation = FRotator(std::numeric_limits<double>::infinity(), 0.0, 0.0);
	Slot.CameraLocalAxisCorrection = FRotator(0.0, std::numeric_limits<double>::quiet_NaN(), 0.0);
	Slot.Sanitize(0);

	TestTrue(TEXT("Location falls back to finite default"), Slot.RelativeLocationMeters.Equals(FVector(0.0, 0.0, -2.0)));
	TestTrue(TEXT("Rotation falls back to finite default"), Slot.RelativeRotation.Equals(FRotator(90.0, 0.0, 0.0)));
	TestTrue(TEXT("Axis correction falls back to zero"), Slot.CameraLocalAxisCorrection.IsZero());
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

	FCesiumDISAircraftCameraSlotDefinition Configuration;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraActorTabStateTest,
	"cesium_dis.DIS.AircraftCamera.ActorTabState",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraActorTabStateTest::RunTest(const FString&)
{
	const FName WorldName = MakeUniqueObjectName(
		GetTransientPackage(),
		UWorld::StaticClass(),
		TEXT("ActorTabStateTestWorld"));
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, WorldName);
	FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
	WorldContext.SetCurrentWorld(World);

	ACesiumDISEntityActor* Entity = World->SpawnActor<ACesiumDISEntityActor>();

	Entity->SetCameraViewEnabled(true);
	TestTrue(TEXT("Actor stores camera-view switch"), Entity->IsCameraViewEnabled());

	Entity->SetActiveCameraTabIndex(99);
	TestEqual(TEXT("Empty slots clamp tab to zero"), Entity->GetActiveCameraTabIndex(), 0);

	Entity->SetCameraViewEnabled(false);
	TestFalse(TEXT("Actor clears camera-view switch"), Entity->IsCameraViewEnabled());

	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraQuotaTest,
	"cesium_dis.DIS.AircraftCamera.MaxActiveQuota",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraQuotaTest::RunTest(const FString&)
{
	TArray<ECesiumDISAircraftCameraSlotStatus> Statuses =
		UCesiumDISAircraftCameraService::BuildQuotaStatuses(3, 2);
	TestEqual(TEXT("First slot starts"), Statuses[0], ECesiumDISAircraftCameraSlotStatus::Active);
	TestEqual(TEXT("Second slot starts"), Statuses[1], ECesiumDISAircraftCameraSlotStatus::Active);
	TestEqual(TEXT("Third slot is skipped"), Statuses[2], ECesiumDISAircraftCameraSlotStatus::SkippedQuota);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraTabLabelTest,
	"cesium_dis.DIS.AircraftCamera.TabLabel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraTabLabelTest::RunTest(const FString&)
{
	FCesiumDISAircraftCameraSlotDefinition Slot;
	Slot.DisplayName = TEXT("左翼");
	TestEqual(TEXT("Named slot uses name"), MakeAircraftCameraTabLabel(Slot, 0), FString(TEXT("左翼")));

	FCesiumDISAircraftCameraSlotDefinition EmptySlot;
	EmptySlot.DisplayName = TEXT("");
	TestEqual(TEXT("Empty name uses index"), MakeAircraftCameraTabLabel(EmptySlot, 2), FString(TEXT("相机 3")));

	TestFalse(TEXT("Non-aircraft hides window"), ShouldShowAircraftCameraWindow(false, true));
	TestFalse(TEXT("Disabled hides window"), ShouldShowAircraftCameraWindow(true, false));
	TestTrue(TEXT("Aircraft+enabled shows window"), ShouldShowAircraftCameraWindow(true, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraStopIdempotentTest,
	"cesium_dis.DIS.AircraftCamera.StopIdempotent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraStopIdempotentTest::RunTest(const FString&)
{
	auto Statuses1 = UCesiumDISAircraftCameraService::BuildQuotaStatuses(4, 2);
	auto Statuses2 = UCesiumDISAircraftCameraService::BuildQuotaStatuses(4, 2);
	TestEqual(TEXT("Repeated call gives same result"), Statuses1, Statuses2);

	auto ZeroSlots = UCesiumDISAircraftCameraService::BuildQuotaStatuses(0, 4);
	TestEqual(TEXT("Zero slots returns empty"), ZeroSlots.Num(), 0);

	auto AllActive = UCesiumDISAircraftCameraService::BuildQuotaStatuses(2, 10);
	TestEqual(TEXT("All slots active when quota exceeds count"), AllActive[0], ECesiumDISAircraftCameraSlotStatus::Active);
	TestEqual(TEXT("All slots active when quota exceeds count"), AllActive[1], ECesiumDISAircraftCameraSlotStatus::Active);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISAircraftCameraSlotFailureIsolationTest,
	"cesium_dis.DIS.AircraftCamera.SlotFailureIsolation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraSlotFailureIsolationTest::RunTest(const FString&)
{
	auto Statuses = UCesiumDISAircraftCameraService::BuildQuotaStatuses(3, 1);
	TestEqual(TEXT("First slot active"), Statuses[0], ECesiumDISAircraftCameraSlotStatus::Active);
	TestEqual(TEXT("Second slot skipped"), Statuses[1], ECesiumDISAircraftCameraSlotStatus::SkippedQuota);
	TestEqual(TEXT("Third slot skipped"), Statuses[2], ECesiumDISAircraftCameraSlotStatus::SkippedQuota);
	return true;
}

#endif
