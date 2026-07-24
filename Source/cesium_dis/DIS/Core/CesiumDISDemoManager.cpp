#include "CesiumDISDemoManager.h"

#include "DIS/AircraftCamera/CesiumDISAircraftCameraService.h"
#include "CesiumDISCameraRigComponent.h"
#include "CesiumDISCameraTypes.h"
#include "CesiumDISNetworkSubsystem.h"
#include "CesiumDISSettings.h"
#include "Cesium3DTileset.h"
#include "CesiumGlobeAnchorComponent.h"
#include "CesiumSampleHeightResult.h"
#include "DISGameManager.h"
#include "GeoReferencingSystem.h"
#include "Kismet/GameplayStatics.h"
#include "CesiumDISEntityVisualSettings.h"
#include "CesiumDISEntityActor.h"
#include "CesiumDISAirEntity.h"
#include "CesiumDISLandEntity.h"
#include "CesiumDISStyle.h"
#include "SCesiumDISMainMenu.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/InputComponent.h"
#include "DISClassEnumMappings.h"
#include "InputCoreTypes.h"
#include "PDUProcessor.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SListView.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Widgets/Views/STableRow.h"
#include "Widgets/Views/STableViewBase.h"

namespace
{
class SCesiumDISInputBlocker : public SBorder
{
public:
	SCesiumDISInputBlocker()
		: BackgroundBrush(FLinearColor::Black)
	{
	}

	SLATE_BEGIN_ARGS(SCesiumDISInputBlocker) {}
	SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_ARGUMENT(FLinearColor, BackgroundColor)
	SLATE_ARGUMENT(FMargin, Padding)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		BackgroundBrush = FSlateColorBrush(InArgs._BackgroundColor);
		SBorder::Construct(SBorder::FArguments()
			.BorderImage(&BackgroundBrush)
			.Padding(InArgs._Padding)
			[
				InArgs._Content.Widget
			]);
	}

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }

private:
	FSlateColorBrush BackgroundBrush;
};

/** Helper: build a structured key-value detail row for the selected entity panel. */
static TSharedRef<SWidget> MakeDetailRow(
	const FString& Label,
	const FText& Value,
	const FLinearColor& ValueColor = CesiumDISStyle::TacticalGreen)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		  .Padding(FMargin(0.0f, 2.0f, 12.0f, 2.0f))
		  [
			  SNew(SBox).WidthOverride(110.0f)
			  [
				  SNew(STextBlock)
				  .Text(FText::FromString(Label))
				  .ColorAndOpacity(CesiumDISStyle::DimText)
				  .Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
			  ]
		  ]
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
		  [
			  SNew(STextBlock)
			  .Text(Value)
			  .ColorAndOpacity(ValueColor)
			  .Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
		  ];
}

/** Helper: build a structured key-value detail row with a lambda value producer. */
template<typename LambdaType>
static TSharedRef<SWidget> MakeDetailRow_Lambda(
	TWeakObjectPtr<ACesiumDISDemoManager> WeakThis,
	const FString& Label,
	LambdaType ValueProducer,
	const FLinearColor& ValueColor = CesiumDISStyle::TacticalGreen)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		  .Padding(FMargin(0.0f, 2.0f, 12.0f, 2.0f))
		  [
			  SNew(SBox).WidthOverride(110.0f)
			  [
				  SNew(STextBlock)
				  .Text(FText::FromString(Label))
				  .ColorAndOpacity(CesiumDISStyle::DimText)
				  .Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
			  ]
		  ]
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
		  [
			  SNew(STextBlock)
			  .Text_Lambda([WeakThis, ValueProducer]()
			  {
				  if (!WeakThis.IsValid()) return FText::GetEmpty();
				  return ValueProducer(WeakThis.Get());
			  })
			  .ColorAndOpacity(ValueColor)
			  .Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
		  ];
}

/** Helper: build a tactical-style button with colored text. */
static TSharedRef<SButton> MakeTacticalButton(
	const FString& InText,
	const FLinearColor& InTextColor,
	FOnClicked InOnClicked)
{
	return SNew(SButton)
		.ButtonColorAndOpacity(FLinearColor(0.08f, 0.1f, 0.07f, 0.9f))
		.ForegroundColor(InTextColor)
		.ContentPadding(FMargin(10.0f, 4.0f))
		.OnClicked(InOnClicked)
		[
			SNew(STextBlock)
			.Text(FText::FromString(InText))
			.ColorAndOpacity(InTextColor)
			.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
		];
}
}

ACesiumDISDemoManager::ACesiumDISDemoManager()
{
	PrimaryActorTick.bCanEverTick = true;
	// Run after DynamicPawn/FloatingPawnMovement so we can own free-flight motion.
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	CameraRig = CreateDefaultSubobject<UCesiumDISCameraRigComponent>(TEXT("CesiumDISCameraRig"));
}

ACesiumDISDemoManager* ACesiumDISDemoManager::Get(UObject* WorldContextObject)
{
	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		TArray<AActor*> Actors;
		UGameplayStatics::GetAllActorsOfClass(World, ACesiumDISDemoManager::StaticClass(), Actors);
		if (Actors.Num() == 1)
		{
			return Cast<ACesiumDISDemoManager>(Actors[0]);
		}
	}
	return nullptr;
}

void ACesiumDISDemoManager::BeginPlay()
{
	Super::BeginPlay();

	// Local terrain physics LODs are extremely coarse and form an invisible
	// "ceiling/floor" tens of km above the visual ground. Turn physics meshes
	// off so the free camera can reach the surface. Dynamic speed is also
	// disabled in Tick so this does not zero MaxSpeed.
	DisableTilesetPhysicsMeshes();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		NetworkSubsystem = GameInstance->GetSubsystem<UCesiumDISNetworkSubsystem>();
		PduProcessor = GameInstance->GetSubsystem<UPDUProcessor>();
	}

	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	if (Settings)
	{
		ListenAddress = Settings->Receive.ReceiveAddress;
		UDPPort = Settings->Receive.ReceivePort;
		ExerciseID = Settings->Receive.ExerciseID;
		EntityTimeoutSeconds = Settings->EntityTimeoutSeconds;
		MovementMode = Settings->MovementMode;
		bStartListeningOnBeginPlay = Settings->Receive.bAutoConnectReceive;
		CurrentOrbitSensitivity = Settings->Camera.OrbitRotationSensitivity;
		CurrentZoomSensitivity = Settings->Camera.ZoomSensitivity;
		bShowIcons = Settings->Visualization.bShowIcons;
		IconDistanceThresholdMeters = Settings->Visualization.IconDistanceThresholdMeters;
	}

	AircraftCameraService = NewObject<UCesiumDISAircraftCameraService>(this);

	// Spawn AGeoReferencingSystem if none exists in the level.
	// GRILL's ADISGameManager::BeginPlay and UDISReceiveComponent::BeginPlay both
	// call AGeoReferencingSystem::GetGeoReferencingSystem() to find this actor.
	if (!AGeoReferencingSystem::GetGeoReferencingSystem(GetWorld()))
	{
		FActorSpawnParameters GeoSpawnParams;
		GeoSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AGeoReferencingSystem* GeoRef = GetWorld()->SpawnActor<AGeoReferencingSystem>(
			AGeoReferencingSystem::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, GeoSpawnParams);
		if (GeoRef)
		{
			GeoRef->SetActorLabel(TEXT("DIS_GeoReferencingSystem"));
		}
	}

	// Spawn and configure GRILL ADISGameManager using Deferred Spawn.
	// CRITICAL: ADISGameManager::BeginPlay() processes DISClassEnum to build
	// WildcardMappings and DISClassMappings. Using regular SpawnActor would run
	// BeginPlay before we can set DISClassEnum, resulting in empty mappings.
	FTransform GameManagerTransform(FRotator::ZeroRotator, FVector::ZeroVector);
	DISGameManager = Cast<ADISGameManager>(
		GetWorld()->SpawnActorDeferred<ADISGameManager>(
			ADISGameManager::StaticClass(), GameManagerTransform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn));

	if (DISGameManager)
	{
		DISGameManager->ExerciseID = ExerciseID;
		DISGameManager->SiteID = 0;
		DISGameManager->ApplicationID = 0;
		// AutoConnectReceiveAddresses is protected and defaults to false,
		// which is what we want (socket managed by NetworkSubsystem).

		// Create wildcard DISClassEnumMappings in C++ (all entity types -> ACesiumDISEntityActor)
		// Must be set BEFORE FinishSpawningActor so BeginPlay can process it.
		UDISClassEnumMappings* EnumMappings = NewObject<UDISClassEnumMappings>(DISGameManager);
		FDISClassEnumStruct WildcardMapping;
		WildcardMapping.DISEntity = ACesiumDISEntityActor::StaticClass();
		FEntityType WildcardType;
		WildcardType.bUseSpecific_EntityKind = false;
		WildcardType.bUseSpecific_Domain = false;
		WildcardType.bUseSpecific_Country = false;
		WildcardType.bUseSpecific_Category = false;
		WildcardType.bUseSpecific_Subcategory = false;
		WildcardType.bUseSpecific_Specific = false;
		WildcardType.bUseSpecific_Extra = false;
		WildcardMapping.AssociatedDISEnumerations.Add(WildcardType);
		EnumMappings->DISClassEnumArray.Add(WildcardMapping);
		DISGameManager->DISClassEnum = EnumMappings;

		// Finish spawning - this triggers BeginPlay which now has DISClassEnum set
		UGameplayStatics::FinishSpawningActor(DISGameManager, GameManagerTransform);
	}

	if (const UCesiumDISEntityVisualSettings* VisualSettings = GetDefault<UCesiumDISEntityVisualSettings>())
	{
		TArray<FString> MappingWarnings;
		UCesiumDISEntityVisualSettings::ValidateMappings(VisualSettings->EntityTypeMappings, MappingWarnings);
		UE_LOG(LogTemp, Log, TEXT("Cesium DIS visual mappings: %d"), VisualSettings->EntityTypeMappings.Num());
		for (const FString& MappingWarning : MappingWarnings)
		{
			UE_LOG(LogTemp, Warning, TEXT("Cesium DIS visual mapping: %s"), *MappingWarning);
		}
	}

	if (bStartListeningOnBeginPlay)
	{
		StartListening();
	}

	if (bShowMainMenuOnBeginPlay)
	{
		ShowMainMenu();
	}

	BindKeyboardShortcuts();
}

void ACesiumDISDemoManager::BindKeyboardShortcuts()
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->InputComponent)
	{
		return;
	}

	PC->InputComponent->BindAction(TEXT("FreeView"), IE_Pressed, this, &ACesiumDISDemoManager::HandleFreeViewShortcut);
	PC->InputComponent->BindAction(TEXT("NextDirectView"), IE_Pressed, this, &ACesiumDISDemoManager::HandleNextDirectViewShortcut);
	PC->InputComponent->BindAction(TEXT("ToggleOptions"), IE_Pressed, this, &ACesiumDISDemoManager::HandleToggleMainMenu);
	PC->InputComponent->BindAction(TEXT("Focus"), IE_Pressed, this, &ACesiumDISDemoManager::HandleFocusShortcut);
	PC->InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ACesiumDISDemoManager::HandleToggleMainMenu);
}

void ACesiumDISDemoManager::HandleFreeViewShortcut()
{
	HandleFreeViewClicked();
}

void ACesiumDISDemoManager::HandleNextDirectViewShortcut()
{
	HandleSelectNextEntityClicked();
}

void ACesiumDISDemoManager::HandleFocusShortcut()
{
	HandleFocusSelectedEntityClicked();
}

void ACesiumDISDemoManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DestroyEntitiesPanel();
	HideMainMenu();
	DestroyStatusPanel();
	StopListening();
	ClearEntities();
	ClearAircraftCameraPreview();
	if (AircraftCameraService)
	{
		AircraftCameraService->ReleaseAll();
		AircraftCameraService = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void ACesiumDISDemoManager::DisableTilesetPhysicsMeshes()
{
	if (!GetWorld())
	{
		return;
	}

	TArray<AActor*> TilesetActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACesium3DTileset::StaticClass(), TilesetActors);
	for (AActor* Actor : TilesetActors)
	{
		ACesium3DTileset* Tileset = Cast<ACesium3DTileset>(Actor);
		if (!Tileset)
		{
			continue;
		}

		// Stop generating coarse LOD physics (invisible floor at tens of km).
		if (Tileset->GetCreatePhysicsMeshes())
		{
			Tileset->SetCreatePhysicsMeshes(false);
		}

		// Cesium re-enables QueryAndPhysics on newly shown tiles; actor flag
		// gates all component collision without walking every primitive.
		Tileset->SetActorEnableCollision(false);
	}

	if (TilesetActors.Num() > 0)
	{
		bTilesetPhysicsDisabled = true;
	}
}

void ACesiumDISDemoManager::ConfigureFreeFlightPawn(APawn* Pawn)
{
	if (!Pawn)
	{
		return;
	}

	Pawn->SetActorEnableCollision(false);

	// Critical: FloatingPawnMovement always sweeps against world geometry.
	// Coarse Cesium physics still blocks descent unless we fully disable it and
	// drive translation ourselves with AddActorWorldOffset(bSweep=false).
	if (UFloatingPawnMovement* Movement = Pawn->FindComponentByClass<UFloatingPawnMovement>())
	{
		Movement->StopMovementImmediately();
		Movement->Deactivate();
		Movement->SetComponentTickEnabled(false);
		Movement->PrimaryComponentTick.bCanEverTick = false;
	}

	if (!bPawnCollisionAdjusted)
	{
		TArray<UPrimitiveComponent*> PrimitiveComponents;
		Pawn->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
		for (UPrimitiveComponent* PrimComp : PrimitiveComponents)
		{
			PrimComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			PrimComp->SetCollisionResponseToAllChannels(ECR_Ignore);
		}

		// DynamicPawn BP: manual mode is required when terrain LOD physics/traces are unreliable.
		if (FBoolProperty* EnableDynamicSpeedProp =
				FindFProperty<FBoolProperty>(Pawn->GetClass(), TEXT("bEnableDynamicSpeed")))
		{
			EnableDynamicSpeedProp->SetPropertyValue_InContainer(Pawn, false);
		}

		UE_LOG(LogTemp, Warning,
			TEXT("CesiumDIS: free-flight manual move enabled on %s (no collision sweep)"),
			*Pawn->GetName());
	}
}

void ACesiumDISDemoManager::ApplyManualFreeFlightMovement(float DeltaTime)
{
	if (DeltaTime <= 0.0f)
	{
		return;
	}

	// Focus mode uses the entity camera; do not drive the free pawn.
	if (CameraRig && CameraRig->GetViewMode() != ECesiumDISEntityViewMode::FreeFlying)
	{
		return;
	}

	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}

	APawn* Pawn = PC->GetPawn();
	if (!Pawn)
	{
		return;
	}

	ConfigureFreeFlightPawn(Pawn);
	bPawnCollisionAdjusted = true;

	// Mouse wheel retunes free-flight speed (DynamicPawn normally does this).
	const float WheelDelta = PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
	if (!FMath::IsNearlyZero(WheelDelta))
	{
		const float Factor = WheelDelta > 0.0f ? 1.25f : 0.8f;
		FreeFlightSpeed = FMath::Clamp(FreeFlightSpeed * Factor, 1000.0f, 50000000.0f);
	}

	FVector InputVector = Pawn->ConsumeMovementInputVector();
	if (InputVector.IsNearlyZero())
	{
		// Fallback if FloatingPawnMovement or UI consumed the axis vector first.
		const FRotationMatrix ViewMatrix(Pawn->GetViewRotation());
		if (PC->IsInputKeyDown(EKeys::W))
		{
			InputVector += ViewMatrix.GetScaledAxis(EAxis::X);
		}
		if (PC->IsInputKeyDown(EKeys::S))
		{
			InputVector -= ViewMatrix.GetScaledAxis(EAxis::X);
		}
		if (PC->IsInputKeyDown(EKeys::D))
		{
			InputVector += ViewMatrix.GetScaledAxis(EAxis::Y);
		}
		if (PC->IsInputKeyDown(EKeys::A))
		{
			InputVector -= ViewMatrix.GetScaledAxis(EAxis::Y);
		}
		if (PC->IsInputKeyDown(EKeys::E) || PC->IsInputKeyDown(EKeys::SpaceBar))
		{
			InputVector += ViewMatrix.GetScaledAxis(EAxis::Z);
		}
		if (PC->IsInputKeyDown(EKeys::Q) || PC->IsInputKeyDown(EKeys::LeftControl))
		{
			InputVector -= ViewMatrix.GetScaledAxis(EAxis::Z);
		}
	}

	if (!InputVector.IsNearlyZero())
	{
		const FVector Delta = InputVector.GetClampedToMaxSize(1.0f) * FreeFlightSpeed * DeltaTime;
		// bSweep=false: ignore coarse Cesium physics LODs that block at tens of km.
		Pawn->AddActorWorldOffset(Delta, false, nullptr, ETeleportType::None);
	}

	// Accurate ground clamp via Cesium height sampling (not physics meshes).
	TerrainSampleRetrySeconds += DeltaTime;
	if (!bTerrainSamplePending && TerrainSampleRetrySeconds >= 0.15f)
	{
		TerrainSampleRetrySeconds = 0.0f;
		RequestTerrainHeightSample(Pawn);
	}
	ClampPawnAboveTerrain(Pawn);
}

void ACesiumDISDemoManager::RequestTerrainHeightSample(APawn* Pawn)
{
	if (!Pawn || !GetWorld() || bTerrainSamplePending)
	{
		return;
	}

	UCesiumGlobeAnchorComponent* GlobeAnchor =
		Pawn->FindComponentByClass<UCesiumGlobeAnchorComponent>();
	if (!GlobeAnchor)
	{
		return;
	}

	TArray<AActor*> TilesetActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACesium3DTileset::StaticClass(), TilesetActors);
	ACesium3DTileset* Tileset = nullptr;
	for (AActor* Actor : TilesetActors)
	{
		Tileset = Cast<ACesium3DTileset>(Actor);
		if (Tileset)
		{
			break;
		}
	}
	if (!Tileset)
	{
		return;
	}

	const FVector LongitudeLatitudeHeight = GlobeAnchor->GetLongitudeLatitudeHeight();
	TArray<FVector> SamplePositions;
	SamplePositions.Add(LongitudeLatitudeHeight);

	bTerrainSamplePending = true;
	TWeakObjectPtr<ACesiumDISDemoManager> WeakThis(this);
	Tileset->SampleHeightMostDetailed(
		SamplePositions,
		FCesiumSampleHeightMostDetailedCallback::CreateLambda(
			[WeakThis](
				ACesium3DTileset*,
				const TArray<FCesiumSampleHeightResult>& Results,
				const TArray<FString>&)
			{
				if (!WeakThis.IsValid())
				{
					return;
				}

				WeakThis->bTerrainSamplePending = false;
				if (Results.Num() > 0 && Results[0].SampleSuccess)
				{
					WeakThis->CachedTerrainHeightMeters = Results[0].LongitudeLatitudeHeight.Z;
					WeakThis->bHasCachedTerrainHeight = true;
				}
			}));
}

void ACesiumDISDemoManager::ClampPawnAboveTerrain(APawn* Pawn)
{
	if (!Pawn || !bHasCachedTerrainHeight)
	{
		return;
	}

	UCesiumGlobeAnchorComponent* GlobeAnchor =
		Pawn->FindComponentByClass<UCesiumGlobeAnchorComponent>();
	if (!GlobeAnchor)
	{
		return;
	}

	FVector LongitudeLatitudeHeight = GlobeAnchor->GetLongitudeLatitudeHeight();
	const double MinAllowedHeight =
		static_cast<double>(CachedTerrainHeightMeters + MinTerrainClearanceMeters);
	if (LongitudeLatitudeHeight.Z >= MinAllowedHeight)
	{
		return;
	}

	LongitudeLatitudeHeight.Z = MinAllowedHeight;
	GlobeAnchor->MoveToLongitudeLatitudeHeight(LongitudeLatitudeHeight);
}

void ACesiumDISDemoManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	RefreshEntityListItems();

	// Re-assert tileset collision off: streamed tiles call SetCollisionEnabled(QueryAndPhysics).
	TilesetPhysicsRetrySeconds += DeltaTime;
	if (!bTilesetPhysicsDisabled || TilesetPhysicsRetrySeconds >= 0.5f)
	{
		TilesetPhysicsRetrySeconds = 0.0f;
		DisableTilesetPhysicsMeshes();
	}

	ApplyManualFreeFlightMovement(DeltaTime);

	// Handle mouse input for Focus mode.
	// In FreeFlying mode, Cesium DynamicPawn handles look; we handle translation above.
	if (CameraRig)
	{
		const ECesiumDISEntityViewMode Mode = CameraRig->GetViewMode();
		if (Mode == ECesiumDISEntityViewMode::Focus)
		{
			APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
			ACesiumDISEntityActor* EntityActor = bHasSelectedEntity ? EntityActors.FindRef(SelectedEntityID) : nullptr;
			if (PlayerController && EntityActor)
			{
				float MouseX = 0.0f;
				float MouseY = 0.0f;
				PlayerController->GetInputMouseDelta(MouseX, MouseY);
				if (PlayerController->IsInputKeyDown(EKeys::LeftMouseButton))
				{
					EntityActor->AddCameraOrbitInput(MouseX, MouseY);
				}

				const float WheelDelta = PlayerController->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
				if (!FMath::IsNearlyZero(WheelDelta))
				{
					EntityActor->AddCameraZoomInput(-WheelDelta);
				}
			}
		}
	}
}

bool ACesiumDISDemoManager::StartListening()
{
	if (!NetworkSubsystem)
	{
		SetWarning(TEXT("Cesium DIS 网络子系统不可用"));
		return false;
	}

	FCesiumDISReceiveSettings Settings;
	Settings.ReceiveAddress = ListenAddress;
	Settings.ReceivePort = UDPPort;
	Settings.ExerciseID = static_cast<uint8>(FMath::Clamp(ExerciseID, 0, 255));
	Settings.bAllowLoopback = true;

	const bool bStarted = NetworkSubsystem->StartReceive(Settings);
	SetWarning(NetworkSubsystem->GetReceiveStatus().LastError);
	return bStarted;
}

void ACesiumDISDemoManager::StopListening()
{
	if (NetworkSubsystem)
	{
		NetworkSubsystem->StopReceive();
	}
}

void ACesiumDISDemoManager::ClearEntities()
{
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->Destroy();
		}
	}

	EntityActors.Empty();
}

FCesiumDISStatusSnapshot ACesiumDISDemoManager::GetStatusSnapshot() const
{
	FCesiumDISStatusSnapshot Snapshot;
	Snapshot.ListenAddress = ListenAddress;
	Snapshot.ListenPort = UDPPort;
	Snapshot.TrackedEntityCount = EntityActors.Num();
	Snapshot.MovementMode = MovementMode;
	Snapshot.LastWarning = LastWarning;
	if (NetworkSubsystem)
	{
		const FCesiumDISReceiveSocketStatus& ReceiveStatus = NetworkSubsystem->GetReceiveStatus();
	Snapshot.bListening = ReceiveStatus.IsListening();
	Snapshot.ListenAddress = ReceiveStatus.Address;
		Snapshot.ListenPort = ReceiveStatus.Port;
		if (!ReceiveStatus.LastError.IsEmpty())
		{
			Snapshot.LastWarning = ReceiveStatus.LastError;
		}
	}

	if (LastPduWorldTime >= 0.0f && GetWorld())
	{
		Snapshot.SecondsSinceLastPdu = GetWorld()->GetTimeSeconds() - LastPduWorldTime;
	}

	return Snapshot;
}

void ACesiumDISDemoManager::RegisterEntity(FEntityID ID, ACesiumDISEntityActor* Actor)
{
	EntityActors.Add(ID, Actor);

	// Apply current movement mode and camera sensitivity to the new entity
	if (Actor)
	{
		Actor->OrbitRotationSensitivity = CurrentOrbitSensitivity;
		Actor->ZoomSensitivity = CurrentZoomSensitivity;
		Actor->SetVisualizationOptions(
			GetDefault<UCesiumDISSettings>() ? GetDefault<UCesiumDISSettings>()->Visualization.bShowLabels : true,
			GetDefault<UCesiumDISSettings>() ? GetDefault<UCesiumDISSettings>()->Visualization.bShowTrails : false,
			GetDefault<UCesiumDISSettings>() ? GetDefault<UCesiumDISSettings>()->Visualization.MaxTrailPointsPerEntity : 120,
			bShowIcons,
			IconDistanceThresholdMeters);
		if (AircraftCameraService)
		{
			AircraftCameraService->RegisterEntity(ID, Actor);
		}
	}
	ApplyMovementModeToEntities();
}

void ACesiumDISDemoManager::UnregisterEntity(FEntityID ID)
{
	if (AircraftCameraService)
	{
		AircraftCameraService->UnregisterEntity(ID);
	}
	EntityActors.Remove(ID);
	if (bHasSelectedEntity && ID == SelectedEntityID)
	{
		bHasSelectedEntity = false;
		if (CameraRig)
		{
			CameraRig->RestoreFreeView(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
		}
		HideSelectedEntityPanel();
		if (EntityListViewWidget.IsValid())
		{
			EntityListViewWidget->ClearSelection();
		}
	}
}

void ACesiumDISDemoManager::NotifyPduReceived()
{
	LastPduWorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : LastPduWorldTime;
}

void ACesiumDISDemoManager::ApplyMovementModeToEntities()
{
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (!Pair.Value)
		{
			continue;
		}

		// Keep Actor MovementMode in sync so HandleReceivedEntityState knows whether
		// to apply raw PDU snaps or defer to OnDeadReckoningUpdate.
		Pair.Value->MovementMode = MovementMode;

		if (UDISReceiveComponent* Comp = Pair.Value->GetGrDISReceiveComponent())
		{
			Comp->PerformDeadReckoning = (MovementMode != ECesiumDISMovementMode::RawPDU);
			Comp->PerformDeadReckoningSmoothing = (MovementMode == ECesiumDISMovementMode::DeadReckoningSmoothed);
		}
	}
}

void ACesiumDISDemoManager::SetWarning(const FString& Warning)
{
	LastWarning = Warning;
	if (!Warning.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("CesiumDISDemoManager: %s"), *Warning);
	}
}

void ACesiumDISDemoManager::ShowMainMenu()
{
	if (MainMenuWidget.IsValid() || !GetWorld())
	{
		return;
	}

	UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport();
	if (!ViewportClient)
	{
		return;
	}

	TWeakObjectPtr<ACesiumDISDemoManager> WeakThis(this);
	MainMenuWidget = SNew(SCesiumDISMainMenu)
		.InitialSettings(MakeMainMenuSettings())
		.bHasEnteredSimulation(bHasEnteredSimulation)
		.OnConfirm_Lambda([WeakThis](const FCesiumDISMainMenuSettings& Settings)
		{
			if (WeakThis.IsValid())
			{
				WeakThis->HandleMainMenuConfirm(Settings);
			}
		});

	ViewportClient->AddViewportWidgetContent(MainMenuWidget.ToSharedRef(), 250);
	EnableUiInputMode();
}

void ACesiumDISDemoManager::HideMainMenu()
{
	if (!MainMenuWidget.IsValid() || !GetWorld())
	{
		MainMenuWidget.Reset();
		return;
	}

	if (UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport())
	{
		ViewportClient->RemoveViewportWidgetContent(MainMenuWidget.ToSharedRef());
	}
	MainMenuWidget.Reset();
}

FCesiumDISMainMenuSettings ACesiumDISDemoManager::MakeMainMenuSettings() const
{
	FCesiumDISMainMenuSettings Settings;
	Settings.ListenAddress = ListenAddress;
	Settings.UDPPort = UDPPort;
	Settings.ExerciseID = ExerciseID;
	Settings.EntityTimeoutSeconds = EntityTimeoutSeconds;
	Settings.OrbitSensitivity = CurrentOrbitSensitivity;
	Settings.ZoomSensitivity = CurrentZoomSensitivity;
	Settings.bShowIcons = bShowIcons;
	Settings.IconDistanceThresholdMeters = IconDistanceThresholdMeters;
	Settings.MovementMode = MovementMode;
	if (const UCesiumDISSettings* Defaults = GetDefault<UCesiumDISSettings>())
	{
		Settings.AircraftCamera = Defaults->AircraftCamera;
	}
	return Settings;
}

void ACesiumDISDemoManager::HandleMainMenuConfirm(const FCesiumDISMainMenuSettings& InSettings)
{
	FCesiumDISMainMenuSettings Settings = InSettings;
	Settings.Sanitize();

	ListenAddress = Settings.ListenAddress;
	UDPPort = Settings.UDPPort;
	ExerciseID = Settings.ExerciseID;
	EntityTimeoutSeconds = Settings.EntityTimeoutSeconds;
	CurrentOrbitSensitivity = Settings.OrbitSensitivity;
	CurrentZoomSensitivity = Settings.ZoomSensitivity;
	bShowIcons = Settings.bShowIcons;
	IconDistanceThresholdMeters = Settings.IconDistanceThresholdMeters;
	MovementMode = Settings.MovementMode;

	if (UCesiumDISSettings* Defaults = GetMutableDefault<UCesiumDISSettings>())
	{
		Defaults->AircraftCamera = Settings.AircraftCamera;
		Defaults->SaveConfig();
	}
	if (AircraftCameraService)
	{
		AircraftCameraService->ApplyGlobalDefaultsToAll();
	}

	ApplySensitivityValues();
	ApplyVisualizationSettingsToEntities();
	ApplyMovementModeToEntities();
	if (DISGameManager)
	{
		DISGameManager->ExerciseID = ExerciseID;
	}

	if (!GetStatusSnapshot().bListening)
	{
		if (!StartListening())
		{
			if (MainMenuWidget.IsValid())
			{
				FString DisplayWarning = TEXT("监听失败，请检查地址与端口");
				if (!LastWarning.IsEmpty())
				{
					if (LastWarning.Contains(TEXT("Failed to listen")))
					{
						DisplayWarning = FString::Printf(TEXT("监听失败：无法在 %s:%d 上启动"), *ListenAddress, UDPPort);
					}
					else if (LastWarning.Contains(TEXT("unavailable")) || LastWarning.Contains(TEXT("不可用")))
					{
						DisplayWarning = TEXT("监听失败：网络子系统不可用");
					}
					else
					{
						DisplayWarning = FString::Printf(TEXT("监听失败：%s"), *LastWarning);
					}
				}
				MainMenuWidget->SetWarningText(DisplayWarning);
			}
			return;
		}
	}

	bHasEnteredSimulation = true;
	HideMainMenu();
	EnsureCombatHudCreated();
	ApplyGameAndUIInputMode();
}

void ACesiumDISDemoManager::EnsureCombatHudCreated()
{
	CreateStatusPanel();
	CreateEntitiesPanel();
}

void ACesiumDISDemoManager::HandleToggleMainMenu()
{
	if (MainMenuWidget.IsValid())
	{
		if (!bHasEnteredSimulation)
		{
			return;
		}
		HideMainMenu();
		return;
	}

	if (!bHasEnteredSimulation)
	{
		return;
	}

	ShowMainMenu();
}

FReply ACesiumDISDemoManager::HandleSelectNextEntityClicked()
{
	TArray<FEntityID> Keys;
	EntityActors.GenerateKeyArray(Keys);
	if (Keys.Num() == 0)
	{
		bHasSelectedEntity = false;
		return FReply::Handled();
	}

	Keys.Sort([](const FEntityID& Left, const FEntityID& Right)
	{
		if (Left.Site != Right.Site)
		{
			return Left.Site < Right.Site;
		}
		if (Left.Application != Right.Application)
		{
			return Left.Application < Right.Application;
		}
		return Left.Entity < Right.Entity;
	});

	int32 CurrentIndex = INDEX_NONE;
	if (bHasSelectedEntity)
	{
		Keys.Find(SelectedEntityID, CurrentIndex);
	}
	// Deselect previous entity
	if (bHasSelectedEntity)
	{
		if (ACesiumDISEntityActor* PrevActor = EntityActors.FindRef(SelectedEntityID))
		{
			PrevActor->SetSelected(false);
		}
	}

	SelectedEntityID = Keys[(CurrentIndex + 1) % Keys.Num()];
	bHasSelectedEntity = true;

	// Select new entity
	if (ACesiumDISEntityActor* NewActor = EntityActors.FindRef(SelectedEntityID))
	{
		NewActor->SetSelected(true);
	}

	// Only show detail panel, do NOT focus camera (focus is via focus button only)
	ShowSelectedEntityPanel();

	return FReply::Handled();
}

FReply ACesiumDISDemoManager::HandleFreeViewClicked()
{
	if (APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (CameraRig)
		{
			CameraRig->RestoreFreeView(PlayerController);
		}
	}
	RestoreGameInputMode();
	return FReply::Handled();
}

FReply ACesiumDISDemoManager::HandleFocusSelectedEntityClicked()
{
	// Do NOT auto-select if nothing is selected; user must double-click first
	if (!bHasSelectedEntity)
	{
		return FReply::Handled();
	}

	if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(SelectedEntityID))
	{
		bHasSelectedEntity = true;
		ShowSelectedEntityPanel();

		if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
		{
			if (CameraRig)
			{
				CameraRig->SetViewMode(PC, EntityActor, ECesiumDISEntityViewMode::Focus);
			}
		}
		EnableUiInputMode();
	}
	return FReply::Handled();
}

FReply ACesiumDISDemoManager::HandleDeselectEntityClicked()
{
	// Deselect current entity
	if (bHasSelectedEntity)
	{
		if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(SelectedEntityID))
		{
			EntityActor->SetSelected(false);
		}
	}
	bHasSelectedEntity = false;
	if (CameraRig)
	{
		CameraRig->RestoreFreeView(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
	}
	RestoreGameInputMode();
	HideSelectedEntityPanel();

	// Clear SListView internal selection so re-selecting the same item works
	if (EntityListViewWidget.IsValid())
	{
		EntityListViewWidget->ClearSelection();
	}

	return FReply::Handled();
}

FReply ACesiumDISDemoManager::HandleStopListeningClicked()
{
	StopListening();
	return FReply::Handled();
}

FReply ACesiumDISDemoManager::HandleClearEntitiesClicked()
{
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (Pair.Value)
		{
			Pair.Value->SetSelected(false);
		}
	}
	ClearEntities();
	bHasSelectedEntity = false;
	if (CameraRig)
	{
		CameraRig->RestoreFreeView(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
	}
	HideSelectedEntityPanel();
	if (EntityListViewWidget.IsValid())
	{
		EntityListViewWidget->ClearSelection();
	}
	return FReply::Handled();
}

void ACesiumDISDemoManager::ApplySensitivityValues()
{
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (Pair.Value)
		{
			Pair.Value->OrbitRotationSensitivity = CurrentOrbitSensitivity;
			Pair.Value->ZoomSensitivity = CurrentZoomSensitivity;
		}
	}

	if (UCesiumDISSettings* Settings = GetMutableDefault<UCesiumDISSettings>())
	{
		Settings->Camera.OrbitRotationSensitivity = CurrentOrbitSensitivity;
		Settings->Camera.ZoomSensitivity = CurrentZoomSensitivity;
		Settings->SaveConfig();
	}
}

void ACesiumDISDemoManager::ApplyVisualizationSettingsToEntities()
{
	const UCesiumDISSettings* Defaults = GetDefault<UCesiumDISSettings>();
	const bool bLabels = Defaults ? Defaults->Visualization.bShowLabels : true;
	const bool bTrails = Defaults ? Defaults->Visualization.bShowTrails : false;
	const int32 MaxTrailPoints = Defaults ? Defaults->Visualization.MaxTrailPointsPerEntity : 120;

	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (Pair.Value)
		{
			Pair.Value->SetVisualizationOptions(
				bLabels, bTrails, MaxTrailPoints, bShowIcons, IconDistanceThresholdMeters);
		}
	}

	if (UCesiumDISSettings* Settings = GetMutableDefault<UCesiumDISSettings>())
	{
		Settings->Visualization.bShowIcons = bShowIcons;
		Settings->Visualization.IconDistanceThresholdMeters = IconDistanceThresholdMeters;
		Settings->SaveConfig();
	}
}

void ACesiumDISDemoManager::CreateStatusPanel()
{
	if (!bShowStatusPanel || StatusPanelWidget.IsValid() || !GetWorld())
	{
		return;
	}

	UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport();
	if (!ViewportClient)
	{
		return;
	}

	TWeakObjectPtr<ACesiumDISDemoManager> WeakThis(this);
	TWeakObjectPtr<UCesiumDISCameraRigComponent> WeakCameraRig(CameraRig);
	auto MakeStatusText = [WeakThis, WeakCameraRig]() -> FText
	{
		if (!WeakThis.IsValid())
		{
			return FText::FromString(TEXT("Cesium DIS: manager unavailable"));
		}

		const FCesiumDISStatusSnapshot Status = WeakThis->GetStatusSnapshot();

	// 获取当前视角模式文本
	FString ViewModeText = TEXT("自由");
	if (Status.TrackedEntityCount > 0 && WeakCameraRig.IsValid() && WeakCameraRig->GetTrackedEntity())
	{
		const ECesiumDISEntityViewMode CurrentMode = WeakCameraRig->GetViewMode();
		switch (CurrentMode)
		{
		case ECesiumDISEntityViewMode::Focus:
			ViewModeText = TEXT("聚焦");
			break;
		default:
			ViewModeText = TEXT("自由");
			break;
		}
	}

		return FText::FromString(FString::Printf(
		TEXT("CESIUM DIS | %s | %d 单位 | %s | 快捷键: N=自由视角 M=下一个 F=聚焦 O=设置"),
		Status.bListening ? TEXT("监听中") : TEXT("已停止"),
		Status.TrackedEntityCount,
		*ViewModeText
	));
};

	StatusPanelWidget =
		SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(1.0f, 1.0f, 0.0f, 0.0f))
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(CesiumDISStyle::PanelBorder)
				.Padding(1.0f)
				[
					SNew(SCesiumDISInputBlocker)
					.BackgroundColor(CesiumDISStyle::PanelDark)
					[
						SNew(SBox)
						.Padding(16.0f, 6.0f, 20.0f, 6.0f)
						[
							SNew(STextBlock)
							.Text_Lambda(MakeStatusText)
							.ColorAndOpacity(CesiumDISStyle::StatusText)
							.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
						]
					]
				]
			];

	ViewportClient->AddViewportWidgetContent(StatusPanelWidget.ToSharedRef(), 100);
	EnableUiInputMode();
}

void ACesiumDISDemoManager::DestroyStatusPanel()
{
	if (!StatusPanelWidget.IsValid() || !GetWorld())
	{
		StatusPanelWidget.Reset();
		return;
	}

	if (UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport())
	{
		ViewportClient->RemoveViewportWidgetContent(StatusPanelWidget.ToSharedRef());
	}
	StatusPanelWidget.Reset();
}

void ACesiumDISDemoManager::CreateEntitiesPanel()
{
	if (EntitiesPanelWidget.IsValid() || !GetWorld())
	{
		return;
	}

	UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport();
	if (!ViewportClient)
	{
		return;
	}

	EntitiesPanelWidget =
		SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(18.0f)
		[
			SNew(SBox)
			.WidthOverride(470.0f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(CesiumDISStyle::PanelBorder)
				.Padding(1.0f)
				[
					SNew(SCesiumDISInputBlocker)
					.BackgroundColor(CesiumDISStyle::PanelDark)
					.Padding(12.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("DIS 实体列表")))
							.ColorAndOpacity(CesiumDISStyle::TacticalGreen)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
						]
						+ SVerticalBox::Slot().FillHeight(1.0f).MaxHeight(300.0f)
						[
							SAssignNew(EntityListViewWidget, SListView<TSharedPtr<FEntityListItemData>>)
							.ListItemsSource(&EntityListItems)
							.OnGenerateRow(SListView<TSharedPtr<FEntityListItemData>>::FOnGenerateRow::CreateLambda(
								[this](TSharedPtr<FEntityListItemData> Item, const TSharedRef<STableViewBase>& OwnerTable) -> TSharedRef<ITableRow>
								{
									return HandleGenerateEntityListRow(Item, OwnerTable);
								}))
							.OnSelectionChanged(SListView<TSharedPtr<FEntityListItemData>>::FOnSelectionChanged::CreateLambda(
								[this](TSharedPtr<FEntityListItemData> NewSelection, ESelectInfo::Type SelectInfo)
								{
									HandleEntityListSelectionChanged(NewSelection, SelectInfo);
								}))
							.OnMouseButtonDoubleClick(SListView<TSharedPtr<FEntityListItemData>>::FOnMouseButtonDoubleClick::CreateLambda(
								[this](TSharedPtr<FEntityListItemData> Item)
								{
									HandleEntityListDoubleClicked(Item);
								}))
							.SelectionMode(ESelectionMode::Single)
							.IsEnabled(true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 0.0f)
						[
							SNew(SUniformGridPanel).SlotPadding(4.0f)
							+ SUniformGridPanel::Slot(0, 0)
							[
								MakeTacticalButton(TEXT("选择下一个 (M)"), CesiumDISStyle::TacticalGreen,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleSelectNextEntityClicked))
							]
							+ SUniformGridPanel::Slot(1, 0)
							[
								MakeTacticalButton(TEXT("聚焦单位 (F)"), CesiumDISStyle::Amber,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleFocusSelectedEntityClicked))
							]
							+ SUniformGridPanel::Slot(0, 1)
							[
								MakeTacticalButton(TEXT("自由视角 (N)"), CesiumDISStyle::DimText,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleFreeViewClicked))
							]
							+ SUniformGridPanel::Slot(1, 1)
							[
								MakeTacticalButton(TEXT("取消选中"), CesiumDISStyle::WarningRed,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleDeselectEntityClicked))
							]
							+ SUniformGridPanel::Slot(0, 2)
							[
								MakeTacticalButton(TEXT("停止接收"), CesiumDISStyle::WarningRed,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleStopListeningClicked))
							]
							+ SUniformGridPanel::Slot(1, 2)
							[
								MakeTacticalButton(TEXT("清除实体"), CesiumDISStyle::WarningRed,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleClearEntitiesClicked))
							]
						]
					]
				]
			]
		];

	ViewportClient->AddViewportWidgetContent(EntitiesPanelWidget.ToSharedRef(), 90);
	EnableUiInputMode();
}

void ACesiumDISDemoManager::ApplyGameAndUIInputMode()
{
	APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PlayerController)
	{
		return;
	}

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
	PlayerController->bEnableClickEvents = true;
	PlayerController->bEnableMouseOverEvents = true;
}

void ACesiumDISDemoManager::EnableUiInputMode()
{
	ApplyGameAndUIInputMode();
}

void ACesiumDISDemoManager::RestoreGameInputMode()
{
	const bool bAnyHudPanelVisible =
		MainMenuWidget.IsValid()
		|| StatusPanelWidget.IsValid()
		|| EntitiesPanelWidget.IsValid()
		|| SelectedEntityPanelWidget.IsValid();
	if (bAnyHudPanelVisible)
	{
		ApplyGameAndUIInputMode();
		return;
	}

	APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PlayerController)
	{
		return;
	}

	PlayerController->SetInputMode(FInputModeGameOnly());
	PlayerController->bShowMouseCursor = false;
}

void ACesiumDISDemoManager::DestroyEntitiesPanel()
{
	if (!GetWorld())
	{
		EntitiesPanelWidget.Reset();
		SelectedEntityPanelWidget.Reset();
		return;
	}

	if (UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport())
	{
		if (EntitiesPanelWidget.IsValid())
		{
			ViewportClient->RemoveViewportWidgetContent(EntitiesPanelWidget.ToSharedRef());
		}
		if (SelectedEntityPanelWidget.IsValid())
		{
			ViewportClient->RemoveViewportWidgetContent(SelectedEntityPanelWidget.ToSharedRef());
		}
	}

	EntitiesPanelWidget.Reset();
	SelectedEntityPanelWidget.Reset();
}

FCesiumDISEntityHudData ACesiumDISDemoManager::GetSelectedEntityHudData() const
{
	if (bHasSelectedEntity)
	{
		if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(SelectedEntityID))
		{
			const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
			FCesiumDISEntityHudData Data = EntityActor->GetHudData(Now);
			const FEntityStatePDU& Pdu = EntityActor->GetMostRecentEntityStatePdu();
			Data.MappedClassName = EntityActor->IsUsingFallbackVisual() ? TEXT("未映射") : ResolveMappedClassName(Pdu.EntityType);
			return Data;
		}
	}

	// Return empty data when nothing is selected (do NOT auto-select first entity)
	return FCesiumDISEntityHudData();
}

FString ACesiumDISDemoManager::ResolveMappedClassName(const FEntityType& EntityType) const
{
	UDISClassEnumMappings* MappingAsset = DISClassEnumMappings.LoadSynchronous();
	if (!MappingAsset)
	{
		return TEXT("未映射");
	}

	for (const FDISClassEnumStruct& Mapping : MappingAsset->DISClassEnumArray)
	{
		for (const FEntityType& Candidate : Mapping.AssociatedDISEnumerations)
		{
			if (!Candidate.HasWildcards() && Candidate == EntityType)
			{
				return !Mapping.FriendlyName.IsEmpty() ? Mapping.FriendlyName : Mapping.DISEntity.GetAssetName();
			}
		}
	}

	for (const FDISClassEnumStruct& Mapping : MappingAsset->DISClassEnumArray)
	{
		for (const FEntityType& Candidate : Mapping.AssociatedDISEnumerations)
		{
			FEntityType FilledCandidate = Candidate;
			if (Candidate.HasWildcards() && FilledCandidate.FillWildcards(EntityType) == EntityType)
			{
				return !Mapping.FriendlyName.IsEmpty() ? Mapping.FriendlyName : Mapping.DISEntity.GetAssetName();
			}
		}
	}

	return TEXT("未映射");
}

TSharedRef<ITableRow> ACesiumDISDemoManager::HandleGenerateEntityListRow(
	TSharedPtr<FEntityListItemData> Item,
	const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(STableRow<TSharedPtr<FEntityListItemData>>, OwnerTable)
		.Style(FAppStyle::Get(), "TableView.Row")
		[
			SNew(SBorder)
			.BorderImage_Lambda([Item]()
			{
				return Item->bIsSelected
					? FCoreStyle::Get().GetBrush("WhiteBrush")
					: FCoreStyle::Get().GetBrush("NoBrush");
			})
			.BorderBackgroundColor_Lambda([Item]()
			{
				return Item->bIsSelected
					? FLinearColor(0.85f, 0.65f, 0.20f, 0.15f)
					: FLinearColor::Transparent;
			})
			.Padding(FMargin(0.0f, 1.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(4.0f)
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor(CesiumDISStyle::GetForceColor(Item->ForceIDRaw))
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f)
				.Padding(FMargin(6.0f, 2.0f, 4.0f, 2.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text_Lambda([Item]()
						{
							return FText::FromString(FString::Printf(
								TEXT("%s %-16s %-12s %7.1f m/s  %-8s  %5.1fs"),
								Item->bIsSelected ? TEXT(">") : TEXT(" "),
								*Item->Marking.Left(16),
								*Item->DisIdText,
								Item->SpeedMps,
								*Item->MovementModeText,
								Item->SecondsSinceUpdate));
						})
						.ColorAndOpacity_Lambda([Item]()
						{
							return Item->bIsSelected
								? FSlateColor(CesiumDISStyle::Amber)
								: FSlateColor(CesiumDISStyle::GetForceTextColor(Item->ForceIDRaw));
						})
						.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text_Lambda([Item]()
						{
							return FText::FromString(FString::Printf(
								TEXT("  %s  |  %s"),
								*Item->MappedClassName,
								*Item->EntityTypeText));
						})
						.ColorAndOpacity(CesiumDISStyle::DimText)
						.Font(FCoreStyle::GetDefaultFontStyle("Mono", 10))
					]
				]
			]
		];
}

void ACesiumDISDemoManager::HandleEntityListSelectionChanged(TSharedPtr<FEntityListItemData> NewSelection, ESelectInfo::Type SelectInfo)
{
	// Single-click only updates visual highlight; actual selection happens on double-click
	if (!NewSelection.IsValid())
	{
		return;
	}

	if (SelectInfo == ESelectInfo::Direct)
	{
		return;
	}

	// Update visual highlight only, do NOT set bHasSelectedEntity
	for (auto& Item : EntityListItems)
	{
		Item->bIsSelected = Item.IsValid() && Item->EntityID == NewSelection->EntityID;
	}
}

void ACesiumDISDemoManager::HandleEntityListDoubleClicked(TSharedPtr<FEntityListItemData> Item)
{
	if (!Item.IsValid())
	{
		return;
	}

	// Deselect previous entity
	if (bHasSelectedEntity)
	{
		if (ACesiumDISEntityActor* PrevActor = EntityActors.FindRef(SelectedEntityID))
		{
			PrevActor->SetSelected(false);
		}
	}

	SelectedEntityID = Item->EntityID;
	bHasSelectedEntity = true;

	// Select new entity
	if (ACesiumDISEntityActor* NewActor = EntityActors.FindRef(SelectedEntityID))
	{
		NewActor->SetSelected(true);
	}

	// Update highlight for all items
	for (auto& ListItem : EntityListItems)
	{
		ListItem->bIsSelected = ListItem->EntityID == Item->EntityID;
	}

	// Only show detail panel, do NOT focus camera (focus is via focus button only)
	ShowSelectedEntityPanel();
	EnableUiInputMode();
}

void ACesiumDISDemoManager::RefreshEntityListItems()
{
	TSet<FString> CurrentKeySet;
	for (const auto& Pair : EntityActors)
	{
		CurrentKeySet.Add(FString::Printf(TEXT("%d:%d:%d"),
			Pair.Key.Site, Pair.Key.Application, Pair.Key.Entity));
	}

	bool bListChanged = (CurrentKeySet.Num() != LastEntityKeySet.Num()) || (EntityListItems.Num() != EntityActors.Num());
	if (!bListChanged)
	{
		for (const FString& Key : CurrentKeySet)
		{
			if (!LastEntityKeySet.Contains(Key))
			{
				bListChanged = true;
				break;
			}
		}
	}

	if (!bListChanged)
	{
		const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		for (const auto& Pair : EntityActors)
		{
			for (auto& Item : EntityListItems)
			{
				if (Item->EntityID == Pair.Key)
				{
					FCesiumDISEntityHudData Data = Pair.Value->GetHudData(Now);
					const FEntityStatePDU& Pdu = Pair.Value->GetMostRecentEntityStatePdu();
					Data.MappedClassName = ResolveMappedClassName(Pdu.EntityType);
					Item->Marking = Data.Marking;
					Item->DisIdText = Data.DisIdText;
					Item->SpeedMps = Data.SpeedMetersPerSecond;
					Item->MovementModeText = Data.MovementModeText;
					Item->SecondsSinceUpdate = Data.SecondsSinceUpdate;
					Item->MappedClassName = Pair.Value->IsUsingFallbackVisual() ? TEXT("未映射") : Data.MappedClassName;
					Item->ForceIDRaw = static_cast<uint8>(Pdu.ForceID);
					Item->ForceText = Data.ForceText;
					Item->EntityTypeText = Data.EntityTypeText;
					Item->bIsSelected = bHasSelectedEntity && Pair.Key == SelectedEntityID;
					break;
				}
			}
		}
		return;
	}

	LastEntityKeySet = CurrentKeySet;
	EntityListItems.Empty();

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	for (const auto& Pair : EntityActors)
	{
		if (!IsValid(Pair.Value)) continue;

		FCesiumDISEntityHudData Data = Pair.Value->GetHudData(Now);
		const FEntityStatePDU& Pdu = Pair.Value->GetMostRecentEntityStatePdu();
		Data.MappedClassName = ResolveMappedClassName(Pdu.EntityType);

		auto Item = MakeShared<FEntityListItemData>();
		Item->EntityID = Pair.Key;
		Item->Marking = Data.Marking;
		Item->DisIdText = Data.DisIdText;
		Item->SpeedMps = Data.SpeedMetersPerSecond;
		Item->MovementModeText = Data.MovementModeText;
		Item->SecondsSinceUpdate = Data.SecondsSinceUpdate;
		Item->MappedClassName = Pair.Value->IsUsingFallbackVisual() ? TEXT("未映射") : Data.MappedClassName;
		Item->ForceIDRaw = static_cast<uint8>(Pdu.ForceID);
		Item->ForceText = Data.ForceText;
		Item->EntityTypeText = Data.EntityTypeText;
		Item->bIsSelected = bHasSelectedEntity && Pair.Key == SelectedEntityID;
		EntityListItems.Add(Item);
	}

	if (EntityListViewWidget.IsValid())
	{
		EntityListViewWidget->RequestListRefresh();

		// Sync SListView selection with our internal selected entity
		if (bHasSelectedEntity)
		{
			for (const auto& Item : EntityListItems)
			{
				if (Item->EntityID == SelectedEntityID)
				{
					EntityListViewWidget->SetSelection(Item, ESelectInfo::Direct);
					break;
				}
			}
		}
	}
}

void ACesiumDISDemoManager::ClearAircraftCameraPreview()
{
	if (bHasPreviewAircraftCamera && AircraftCameraService)
	{
		AircraftCameraService->SetPreviewRequested(PreviewAircraftEntityID, false);
	}
	bHasPreviewAircraftCamera = false;
	PreviewAircraftEntityID = FEntityID();
}

void ACesiumDISDemoManager::RequestAircraftCameraPreview(const FEntityID& EntityID)
{
	ClearAircraftCameraPreview();
	if (!AircraftCameraService)
	{
		return;
	}

	AircraftCameraService->SetPreviewRequested(EntityID, true);
	PreviewAircraftEntityID = EntityID;
	bHasPreviewAircraftCamera = true;
}

void ACesiumDISDemoManager::ShowSelectedEntityPanel()
{
	if (!GetWorld())
	{
		return;
	}

	// Rebuild whenever selection changes so EntityId bindings and preview demand stay correct.
	if (SelectedEntityPanelWidget.IsValid())
	{
		HideSelectedEntityPanel();
	}

	TWeakObjectPtr<ACesiumDISDemoManager> WeakThis(this);
	TWeakObjectPtr<UCesiumDISAircraftCameraService> WeakCameraService(AircraftCameraService);

	bool bShowAircraftCamera = false;
	FEntityID PanelEntityId = SelectedEntityID;
	if (bHasSelectedEntity)
	{
		if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(SelectedEntityID))
		{
			bShowAircraftCamera = UCesiumDISAircraftCameraService::IsAircraftPdu(
				EntityActor->GetMostRecentEntityStatePdu());
		}
	}

	if (bShowAircraftCamera)
	{
		RequestAircraftCameraPreview(PanelEntityId);
	}
	else
	{
		ClearAircraftCameraPreview();
	}

	TSharedPtr<FSlateBrush> AircraftPreviewBrush;
	if (bShowAircraftCamera)
	{
		AircraftPreviewBrush = MakeShared<FSlateBrush>();
		AircraftPreviewBrush->DrawAs = ESlateBrushDrawType::Image;
	}

	TSharedRef<SVerticalBox> DetailsBox = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(4.0f)
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor_Lambda([WeakThis]()
					{
						if (!WeakThis.IsValid()) return CesiumDISStyle::ForceUnknown;
						return CesiumDISStyle::GetForceColor(WeakThis->GetSelectedEntityHudData().ForceIDRaw);
					})
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(8.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("选中单位详情")))
				.ColorAndOpacity(CesiumDISStyle::TacticalGreen)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(STextBlock)
				.Text_Lambda([WeakThis]()
				{
					if (!WeakThis.IsValid()) return FText::FromString(TEXT(""));
					return FText::FromString(WeakThis->GetSelectedEntityHudData().ForceText);
				})
				.ColorAndOpacity_Lambda([WeakThis]()
				{
					if (!WeakThis.IsValid()) return CesiumDISStyle::ForceUnknown;
					return CesiumDISStyle::GetForceColor(WeakThis->GetSelectedEntityHudData().ForceIDRaw);
				})
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(12.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text_Lambda([WeakThis]()
				{
					if (!WeakThis.IsValid()) return FText::FromString(TEXT(""));
					return FText::FromString(WeakThis->GetSelectedEntityHudData().Marking);
				})
				.ColorAndOpacity(FLinearColor::White)
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 13))
			]
		];

	if (bShowAircraftCamera)
	{
		DetailsBox->AddSlot()
		.AutoHeight()
		.Padding(0.0f, 0.0f, 0.0f, 8.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(SCheckBox)
				.IsChecked_Lambda([WeakCameraService, PanelEntityId]()
				{
					return WeakCameraService.IsValid() && WeakCameraService->IsCameraEnabled(PanelEntityId)
						? ECheckBoxState::Checked
						: ECheckBoxState::Unchecked;
				})
				.OnCheckStateChanged_Lambda([WeakCameraService, PanelEntityId](ECheckBoxState State)
				{
					if (WeakCameraService.IsValid())
					{
						WeakCameraService->SetCameraEnabled(PanelEntityId, State == ECheckBoxState::Checked);
					}
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("相机视角")))
					.ColorAndOpacity(FLinearColor::White)
					.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(STextBlock)
				.Text_Lambda([WeakCameraService, PanelEntityId]()
				{
					if (!WeakCameraService.IsValid())
					{
						return FText::FromString(TEXT("相机服务不可用"));
					}

					FCesiumDISAircraftCameraConfig Config;
					const FString StreamerId = WeakCameraService->GetStreamerId(PanelEntityId);
					if (!WeakCameraService->TryGetConfiguration(PanelEntityId, Config))
					{
						return FText::FromString(FString::Printf(TEXT("Streamer: %s"), *StreamerId));
					}

					return FText::FromString(FString::Printf(
						TEXT("%dx%d  FOV %.0f°  Streamer: %s"),
						Config.Width,
						Config.Height,
						Config.HorizontalFovDegrees,
						*StreamerId));
				})
				.ColorAndOpacity(CesiumDISStyle::DimText)
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 10))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox)
				.WidthOverride(320.0f)
				.HeightOverride(180.0f)
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FLinearColor(0.05f, 0.08f, 0.06f, 1.0f))
					.Padding(2.0f)
					[
						SNew(SOverlay)
						+ SOverlay::Slot()
						[
							SNew(SImage)
							.Visibility_Lambda([WeakCameraService, PanelEntityId]()
							{
								return WeakCameraService.IsValid()
									&& WeakCameraService->IsCameraEnabled(PanelEntityId)
									&& WeakCameraService->GetRenderTarget(PanelEntityId) != nullptr
									? EVisibility::Visible
									: EVisibility::Collapsed;
							})
							.Image_Lambda([WeakCameraService, PanelEntityId, AircraftPreviewBrush]() -> const FSlateBrush*
							{
								if (!WeakCameraService.IsValid() || !AircraftPreviewBrush.IsValid())
								{
									return nullptr;
								}

								UTextureRenderTarget2D* RenderTarget =
									WeakCameraService->GetRenderTarget(PanelEntityId);
								if (!RenderTarget)
								{
									return nullptr;
								}

								AircraftPreviewBrush->SetResourceObject(RenderTarget);
								AircraftPreviewBrush->ImageSize = FVector2D(
									static_cast<float>(RenderTarget->SizeX),
									static_cast<float>(RenderTarget->SizeY));
								return AircraftPreviewBrush.Get();
							})
						]
						+ SOverlay::Slot()
						.HAlign(HAlign_Center)
						.VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Visibility_Lambda([WeakCameraService, PanelEntityId]()
							{
								const bool bHasFrame = WeakCameraService.IsValid()
									&& WeakCameraService->IsCameraEnabled(PanelEntityId)
									&& WeakCameraService->GetRenderTarget(PanelEntityId) != nullptr;
								return bHasFrame ? EVisibility::Collapsed : EVisibility::Visible;
							})
							.Text_Lambda([WeakCameraService, PanelEntityId]()
							{
								if (!WeakCameraService.IsValid())
								{
									return FText::FromString(TEXT("相机服务不可用"));
								}
								if (!WeakCameraService->IsCameraEnabled(PanelEntityId))
								{
									return FText::FromString(TEXT("开启相机视角以预览"));
								}
								return FText::FromString(TEXT("等待相机画面"));
							})
							.ColorAndOpacity(CesiumDISStyle::DimText)
							.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
						]
					]
				]
			]
		];
	}

	DetailsBox->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.1f, 0.16f, 0.12f, 0.8f))
		.Padding(0.0f)
		[
			SNew(SBox).HeightOverride(1.0f)
		]
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow(TEXT("相机模式"),
			FText::FromString(CameraRig ? CesiumDISEntityViewModeToText(CameraRig->GetViewMode()) : TEXT("自由视角")))
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 2, 12, 2)
		[
			SNew(SBox).WidthOverride(110.0f)
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("DIS ID")))
				.ColorAndOpacity(CesiumDISStyle::DimText)
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(STextBlock)
			.Text_Lambda([WeakThis]()
			{
				if (!WeakThis.IsValid()) return FText::GetEmpty();
				return FText::FromString(WeakThis->GetSelectedEntityHudData().DisIdText);
			})
			.ColorAndOpacity(CesiumDISStyle::TacticalGreen)
			.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
		]
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 2, 12, 2)
		[
			SNew(SBox).WidthOverride(110.0f)
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("阵营")))
				.ColorAndOpacity(CesiumDISStyle::DimText)
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(STextBlock)
			.Text_Lambda([WeakThis]()
			{
				if (!WeakThis.IsValid()) return FText::GetEmpty();
				const uint8 FID = WeakThis->GetSelectedEntityHudData().ForceIDRaw;
				return FText::FromString(FString::Printf(TEXT("%s (ForceID=%d)"), *CesiumDISStyle::GetForceText(FID), FID));
			})
			.ColorAndOpacity_Lambda([WeakThis]()
			{
				if (!WeakThis.IsValid()) return CesiumDISStyle::ForceUnknown;
				return CesiumDISStyle::GetForceColor(WeakThis->GetSelectedEntityHudData().ForceIDRaw);
			})
			.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
		]
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow_Lambda(WeakThis, TEXT("实体类型"),
			[](ACesiumDISDemoManager* M) { return FText::FromString(M->GetSelectedEntityHudData().EntityTypeText); })
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow_Lambda(WeakThis, TEXT("映射资源"),
			[](ACesiumDISDemoManager* M) { return FText::FromString(M->GetSelectedEntityHudData().MappedClassName); })
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow_Lambda(WeakThis, TEXT("速度"),
			[](ACesiumDISDemoManager* M) { return FText::FromString(FString::Printf(TEXT("%.1f m/s"), M->GetSelectedEntityHudData().SpeedMetersPerSecond)); })
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow_Lambda(WeakThis, TEXT("航向/俯仰/横滚"),
			[](ACesiumDISDemoManager* M) {
				const auto D = M->GetSelectedEntityHudData();
				return FText::FromString(FString::Printf(TEXT("%.1f / %.1f / %.1f deg"), D.HeadingDegrees, D.PitchDegrees, D.RollDegrees));
			})
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow_Lambda(WeakThis, TEXT("经纬高"),
			[](ACesiumDISDemoManager* M) { return FText::FromString(M->GetSelectedEntityHudData().LlaSummaryText); })
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow_Lambda(WeakThis, TEXT("ECEF"),
			[](ACesiumDISDemoManager* M) { return FText::FromString(M->GetSelectedEntityHudData().EcefSummaryText); })
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 2, 12, 2)
		[
			SNew(SBox).WidthOverride(110.0f)
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("最后PDU")))
				.ColorAndOpacity(CesiumDISStyle::DimText)
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(STextBlock)
			.Text_Lambda([WeakThis]()
			{
				if (!WeakThis.IsValid()) return FText::GetEmpty();
				return FText::FromString(FString::Printf(TEXT("%.2fs 前"), WeakThis->GetSelectedEntityHudData().SecondsSinceUpdate));
			})
			.ColorAndOpacity_Lambda([WeakThis]()
			{
				if (!WeakThis.IsValid()) return CesiumDISStyle::TacticalGreen;
				return WeakThis->GetSelectedEntityHudData().SecondsSinceUpdate > 5.0f
					? CesiumDISStyle::WarningRed
					: CesiumDISStyle::TacticalGreen;
			})
			.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
		]
	];

	SelectedEntityPanelWidget = SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Bottom)
		.Padding(18.0f)
		[
			SNew(SBox)
			.WidthOverride(560.0f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(CesiumDISStyle::PanelBorder)
				.Padding(1.0f)
				[
					SNew(SCesiumDISInputBlocker)
					.BackgroundColor(CesiumDISStyle::PanelDark)
					.Padding(12.0f)
					[
						DetailsBox
					]
				]
			]
		];

	if (UGameViewportClient* VC = GetWorld()->GetGameViewport())
	{
		VC->AddViewportWidgetContent(SelectedEntityPanelWidget.ToSharedRef(), 90);
	}
	EnableUiInputMode();
}

void ACesiumDISDemoManager::HideSelectedEntityPanel()
{
	ClearAircraftCameraPreview();
	if (SelectedEntityPanelWidget.IsValid() && GetWorld())
	{
		if (UGameViewportClient* VC = GetWorld()->GetGameViewport())
		{
			VC->RemoveViewportWidgetContent(SelectedEntityPanelWidget.ToSharedRef());
		}
		SelectedEntityPanelWidget.Reset();
	}
}
