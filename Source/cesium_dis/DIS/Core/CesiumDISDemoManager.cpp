#include "CesiumDISDemoManager.h"

#include "CesiumDISCameraRigComponent.h"
#include "CesiumDISCameraTypes.h"
#include "CesiumDISNetworkSubsystem.h"
#include "CesiumDISPduRouter.h"
#include "CesiumDISSettings.h"
#include "CesiumDISEntityVisualSettings.h"
#include "CesiumDISEntityActor.h"
#include "CesiumDISAirEntity.h"
#include "CesiumDISLandEntity.h"
#include "CesiumDISStyle.h"
#include "CesiumGlobeAnchorComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/InputComponent.h"
#include "Components/CapsuleComponent.h"
#include "DISClassEnumMappings.h"
#include "PDUProcessor.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SListView.h"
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
	CameraRig = CreateDefaultSubobject<UCesiumDISCameraRigComponent>(TEXT("CesiumDISCameraRig"));
}

void ACesiumDISDemoManager::BeginPlay()
{
	Super::BeginPlay();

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
	}

	PduRouter = NewObject<UCesiumDISPduRouter>(this);
	if (PduRouter)
	{
		FCesiumDISPduFilter Filter;
		Filter.ExerciseID = static_cast<uint8>(FMath::Clamp(ExerciseID, 0, 255));
		PduRouter->OnEntityState.AddDynamic(this, &ACesiumDISDemoManager::HandleEntityStatePDU);
		PduRouter->OnEntityStateUpdate.AddDynamic(this, &ACesiumDISDemoManager::HandleEntityStateUpdatePDU);
		PduRouter->OnRemoveEntity.AddDynamic(this, &ACesiumDISDemoManager::HandleRemoveEntityPDU);
		PduRouter->Bind(PduProcessor, Filter);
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

	if (bShowOptionsPanelOnBeginPlay)
	{
		CreateOptionsPanel();
	}
	CreateStatusPanel();
	CreateEntitiesPanel();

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
	PC->InputComponent->BindAction(TEXT("ToggleOptions"), IE_Pressed, this, &ACesiumDISDemoManager::HandleToggleOptionsShortcut);
	PC->InputComponent->BindAction(TEXT("Focus"), IE_Pressed, this, &ACesiumDISDemoManager::HandleFocusShortcut);
}

void ACesiumDISDemoManager::HandleFreeViewShortcut()
{
	HandleFreeViewClicked();
}

void ACesiumDISDemoManager::HandleNextDirectViewShortcut()
{
	HandleSelectNextEntityClicked();
}

void ACesiumDISDemoManager::HandleToggleOptionsShortcut()
{
	if (OptionsPanelWidget.IsValid())
	{
		DestroyOptionsPanel();
	}
	else
	{
		CreateOptionsPanel();
	}
}

void ACesiumDISDemoManager::HandleFocusShortcut()
{
	HandleFocusSelectedEntityClicked();
}

void ACesiumDISDemoManager::AutoRestoreFreeViewIfNeeded(const FEntityID& RemovedEntityID)
{
	if (bHasSelectedEntity && RemovedEntityID == SelectedEntityID)
	{
		if (CameraRig && CameraRig->GetViewMode() != ECesiumDISEntityViewMode::FreeFlying)
		{
			CameraRig->RestoreFreeView(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
		}
		bHasSelectedEntity = false;
		HideSelectedEntityPanel();
	}
}

void ACesiumDISDemoManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DestroyEntitiesPanel();
	DestroyOptionsPanel();
	DestroyStatusPanel();
	StopListening();

	if (PduRouter)
	{
		PduRouter->Unbind();
	}

	ClearEntities();
	Super::EndPlay(EndPlayReason);
}

void ACesiumDISDemoManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	RemoveStaleEntities();
	RefreshEntityListItems();

	// Pawn 碰撞调整（一次性）：禁用所有碰撞组件使相机能自由飞行到任何高度
	// GlobeAwareDefaultPawn 继承自 ADefaultPawn，使用 USphereComponent（非 UCapsuleComponent）
	// 因此需要遍历所有 UPrimitiveComponent 来彻底禁用碰撞
	if (!bPawnCollisionAdjusted)
	{
		if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
		{
			if (APawn* Pawn = PC->GetPawn())
			{
				TArray<UPrimitiveComponent*> PrimitiveComponents;
				Pawn->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
				for (UPrimitiveComponent* PrimComp : PrimitiveComponents)
				{
					PrimComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				}
				bPawnCollisionAdjusted = true;
			}
		}
	}

	// Handle mouse input for Focus mode.
	// In FreeFlying mode, the GlobeAwareDefaultPawn handles all input.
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
		SetWarning(TEXT("Cesium DIS network subsystem is unavailable"));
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
	LastUpdateTimes.Empty();
	LastEntityStatePdus.Empty();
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
		Snapshot.bReceiveSocketOpen = ReceiveStatus.IsListening();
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

void ACesiumDISDemoManager::HandleEntityStatePDU(FEntityStatePDU Pdu)
{
	ACesiumDISEntityActor* EntityActor = FindOrSpawnEntity(Pdu);
	if (!EntityActor)
	{
		SetWarning(TEXT("Failed to spawn DIS entity"));
		return;
	}

	EntityActor->HandleEntityStatePDU(Pdu);
	LastUpdateTimes.Add(Pdu.EntityID, GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f);
	LastEntityStatePdus.Add(Pdu.EntityID, Pdu);
	LastPduWorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : LastPduWorldTime;
}

void ACesiumDISDemoManager::HandleEntityStateUpdatePDU(FEntityStateUpdatePDU Pdu)
{
	if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(Pdu.EntityID))
	{
		EntityActor->HandleEntityStateUpdatePDU(Pdu);
		LastUpdateTimes.Add(Pdu.EntityID, GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f);
		FEntityStatePDU Converted;
		Converted = Pdu;
		LastEntityStatePdus.Add(Pdu.EntityID, Converted);
		LastPduWorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : LastPduWorldTime;
	}
}

void ACesiumDISDemoManager::HandleRemoveEntityPDU(FRemoveEntityPDU Pdu)
{
	const FEntityID Key = Pdu.ReceivingEntityID;
	AutoRestoreFreeViewIfNeeded(Key);
	if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(Key))
	{
		EntityActor->Destroy();
	}
	EntityActors.Remove(Key);
	LastUpdateTimes.Remove(Key);
	LastEntityStatePdus.Remove(Key);
}

ACesiumDISEntityActor* ACesiumDISDemoManager::FindOrSpawnEntity(const FEntityStatePDU& Pdu)
{
	if (ACesiumDISEntityActor* Existing = EntityActors.FindRef(Pdu.EntityID))
	{
		return Existing;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TSubclassOf<ACesiumDISEntityActor> SpawnClass = EntityActorClass;
	if (!SpawnClass.Get())
	{
		switch (Pdu.EntityType.Domain)
		{
		case 2:  SpawnClass = ACesiumDISAirEntity::StaticClass();  break;
		case 1:  SpawnClass = ACesiumDISLandEntity::StaticClass(); break;
		default: SpawnClass = ACesiumDISEntityActor::StaticClass(); break;
		}
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ACesiumDISEntityActor* NewActor = World->SpawnActor<ACesiumDISEntityActor>(SpawnClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (!NewActor)
	{
		return nullptr;
	}

	NewActor->InitializeFromEntityState(Pdu, ResolveVisualProfile(Pdu), MovementMode);
	if (const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>())
	{
		NewActor->SetVisualizationOptions(
			Settings->Visualization.bShowLabels,
			Settings->Visualization.bShowIcons,
			Settings->Visualization.bShowTrails,
			Settings->Visualization.MaxTrailPointsPerEntity);
	}
	NewActor->OrbitRotationSensitivity = CurrentOrbitSensitivity;
	NewActor->ZoomSensitivity = CurrentZoomSensitivity;
	EntityActors.Add(Pdu.EntityID, NewActor);
	// Do NOT auto-select entities; user must double-click to select
	return NewActor;
}

FCesiumDISVisualProfile ACesiumDISDemoManager::ResolveVisualProfile(const FEntityStatePDU& Pdu) const
{
	if (const UCesiumDISEntityVisualSettings* VisualSettings = GetDefault<UCesiumDISEntityVisualSettings>())
	{
		FCesiumDISVisualProfile SettingsProfile;
		if (VisualSettings->ResolveVisualProfile(Pdu, SettingsProfile))
		{
			return SettingsProfile;
		}
	}

	for (const FCesiumDISVisualProfile& Profile : VisualProfiles)
	{
		if (Profile.Matches(Pdu))
		{
			return Profile;
		}
	}

	FCesiumDISVisualProfile DefaultProfile;
	DefaultProfile.Marking = TEXT("*");
	DefaultProfile.Scale = 1.0f;
	DefaultProfile.LabelOffset = FVector(0.0, 0.0, 220.0);
	return DefaultProfile;
}

void ACesiumDISDemoManager::RemoveStaleEntities()
{
	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	TArray<FEntityID> StaleKeys;
	for (const TPair<FEntityID, float>& Pair : LastUpdateTimes)
	{
		if (Now - Pair.Value > EntityTimeoutSeconds)
		{
			StaleKeys.Add(Pair.Key);
		}
	}

	for (const FEntityID& Key : StaleKeys)
	{
		AutoRestoreFreeViewIfNeeded(Key);
		if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(Key))
		{
			EntityActor->Destroy();
		}
		EntityActors.Remove(Key);
		LastUpdateTimes.Remove(Key);
		LastEntityStatePdus.Remove(Key);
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

void ACesiumDISDemoManager::CreateOptionsPanel()
{
	if (OptionsPanelWidget.IsValid() || !GetWorld())
	{
		return;
	}

	UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport();
	if (!ViewportClient)
	{
		return;
	}

	TWeakObjectPtr<ACesiumDISDemoManager> WeakThis(this);
	auto MakeModeText = [WeakThis]() -> FText
	{
		if (!WeakThis.IsValid())
		{
			return FText::FromString(TEXT("运动模式: 未知"));
		}

		switch (WeakThis->MovementMode)
		{
		case ECesiumDISMovementMode::RawPDU:
			return FText::FromString(TEXT("运动模式: 原始PDU"));
		case ECesiumDISMovementMode::DeadReckoning:
			return FText::FromString(TEXT("运动模式: 航位推算"));
		case ECesiumDISMovementMode::DeadReckoningSmoothed:
			return FText::FromString(TEXT("运动模式: 航位推算平滑"));
		}
		return FText::FromString(TEXT("运动模式: 未知"));
	};

	ListenAddressTextBox = SNew(SEditableTextBox).Text(FText::FromString(ListenAddress));
	UDPPortTextBox = SNew(SEditableTextBox).Text(FText::FromString(FString::FromInt(UDPPort)));
	ExerciseIDTextBox = SNew(SEditableTextBox).Text(FText::FromString(FString::FromInt(ExerciseID)));
	EntityTimeoutTextBox = SNew(SEditableTextBox).Text(FText::FromString(FString::SanitizeFloat(EntityTimeoutSeconds, 0)));

	OrbitSensitivityTextBox = SNew(SEditableTextBox)
		.Text(FText::FromString(FString::SanitizeFloat(CurrentOrbitSensitivity, 2)))
		.OnTextCommitted_Lambda([WeakThis](const FText&, ETextCommit::Type)
		{
			if (WeakThis.IsValid())
			{
				WeakThis->ApplySensitivityValues();
			}
		});
	ZoomSensitivityTextBox = SNew(SEditableTextBox)
		.Text(FText::FromString(FString::SanitizeFloat(CurrentZoomSensitivity, 2)))
		.OnTextCommitted_Lambda([WeakThis](const FText&, ETextCommit::Type)
		{
			if (WeakThis.IsValid())
			{
				WeakThis->ApplySensitivityValues();
			}
		});

	OptionsPanelWidget = SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SNew(SCesiumDISInputBlocker)
			.BackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.78f))
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Padding(24.0f)
		[
			SNew(SBox)
			.WidthOverride(680.0f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(CesiumDISStyle::PanelBorder)
				.Padding(1.0f)
				[
					SNew(SCesiumDISInputBlocker)
					.BackgroundColor(CesiumDISStyle::PanelDark)
					.Padding(22.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("DIS 设置")))
								.ColorAndOpacity(CesiumDISStyle::TacticalGreen)
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 22))
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								MakeTacticalButton(TEXT("X"), CesiumDISStyle::WarningRed,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleHideOptionsClicked))
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 16.0f)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("配置 DIS 数据接收参数。")))
							.ColorAndOpacity(CesiumDISStyle::DimText)
							.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("监听地址")))
							.ColorAndOpacity(CesiumDISStyle::DimText)
							.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
						[
							ListenAddressTextBox.ToSharedRef()
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("监听端口")))
							.ColorAndOpacity(CesiumDISStyle::DimText)
							.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
						[
							UDPPortTextBox.ToSharedRef()
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("演习编号")))
							.ColorAndOpacity(CesiumDISStyle::DimText)
							.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
						[
							ExerciseIDTextBox.ToSharedRef()
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("实体超时时间(秒)")))
							.ColorAndOpacity(CesiumDISStyle::DimText)
							.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
						[
							EntityTimeoutTextBox.ToSharedRef()
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("环绕旋转灵敏度")))
							.ColorAndOpacity(CesiumDISStyle::DimText)
							.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
						[
							OrbitSensitivityTextBox.ToSharedRef()
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("缩放灵敏度")))
							.ColorAndOpacity(CesiumDISStyle::DimText)
							.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
						[
							ZoomSensitivityTextBox.ToSharedRef()
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
						[
							SNew(SButton)
							.ButtonColorAndOpacity(FLinearColor(0.08f, 0.1f, 0.07f, 0.9f))
							.ForegroundColor(CesiumDISStyle::Amber)
							.ContentPadding(FMargin(10.0f, 4.0f))
							.OnClicked_UObject(this, &ACesiumDISDemoManager::HandleCycleMovementModeClicked)
							[
								SNew(STextBlock)
								.Text_Lambda(MakeModeText)
								.ColorAndOpacity(CesiumDISStyle::Amber)
								.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SUniformGridPanel).SlotPadding(4.0f)
							+ SUniformGridPanel::Slot(0, 0)
							[
								MakeTacticalButton(TEXT("开始接收"), CesiumDISStyle::TacticalGreen,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleStartCaptureClicked))
							]
							+ SUniformGridPanel::Slot(1, 0)
							[
								MakeTacticalButton(TEXT("停止接收"), CesiumDISStyle::WarningRed,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleStopCaptureClicked))
							]
							+ SUniformGridPanel::Slot(0, 1)
							[
								MakeTacticalButton(TEXT("重启接收"), CesiumDISStyle::Amber,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleRestartCaptureClicked))
							]
							+ SUniformGridPanel::Slot(1, 1)
							[
								MakeTacticalButton(TEXT("清除实体"), CesiumDISStyle::WarningRed,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleClearEntitiesClicked))
							]
							+ SUniformGridPanel::Slot(0, 2)
							[
								MakeTacticalButton(TEXT("关闭"), CesiumDISStyle::DimText,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleHideOptionsClicked))
							]
						]
					]
				]
			]
		];

	ViewportClient->AddViewportWidgetContent(OptionsPanelWidget.ToSharedRef(), 200);
	EnableUiInputMode();
}

void ACesiumDISDemoManager::DestroyOptionsPanel()
{
	if (!OptionsPanelWidget.IsValid() || !GetWorld())
	{
		OptionsPanelWidget.Reset();
		return;
	}

	if (UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport())
	{
		ViewportClient->RemoveViewportWidgetContent(OptionsPanelWidget.ToSharedRef());
	}
	OptionsPanelWidget.Reset();
}

FReply ACesiumDISDemoManager::HandleStartCaptureClicked()
{
	ApplyOptionsPanelValues();
	StartListening();
	return FReply::Handled();
}

FReply ACesiumDISDemoManager::HandleStopCaptureClicked()
{
	StopListening();
	return FReply::Handled();
}

FReply ACesiumDISDemoManager::HandleRestartCaptureClicked()
{
	StopListening();
	ApplyOptionsPanelValues();
	StartListening();
	return FReply::Handled();
}

FReply ACesiumDISDemoManager::HandleClearEntitiesClicked()
{
	// Deselect all entities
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

FReply ACesiumDISDemoManager::HandleCycleMovementModeClicked()
{
	switch (MovementMode)
	{
	case ECesiumDISMovementMode::RawPDU:
		MovementMode = ECesiumDISMovementMode::DeadReckoning;
		break;
	case ECesiumDISMovementMode::DeadReckoning:
		MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;
		break;
	case ECesiumDISMovementMode::DeadReckoningSmoothed:
		MovementMode = ECesiumDISMovementMode::RawPDU;
		break;
	}
	return FReply::Handled();
}

FReply ACesiumDISDemoManager::HandleOpenOptionsClicked()
{
	CreateOptionsPanel();
	return FReply::Handled();
}

FReply ACesiumDISDemoManager::HandleHideOptionsClicked()
{
	DestroyOptionsPanel();
	return FReply::Handled();
}

void ACesiumDISDemoManager::ApplySensitivityValues()
{
	if (OrbitSensitivityTextBox.IsValid())
	{
		CurrentOrbitSensitivity = FMath::Clamp(FCString::Atof(*OrbitSensitivityTextBox->GetText().ToString()), 0.01f, 10.0f);
		OrbitSensitivityTextBox->SetText(FText::FromString(FString::SanitizeFloat(CurrentOrbitSensitivity, 2)));
	}

	if (ZoomSensitivityTextBox.IsValid())
	{
		CurrentZoomSensitivity = FMath::Clamp(FCString::Atof(*ZoomSensitivityTextBox->GetText().ToString()), 1.0f, 10000.0f);
		ZoomSensitivityTextBox->SetText(FText::FromString(FString::SanitizeFloat(CurrentZoomSensitivity, 2)));
	}

	// Update all existing entities immediately
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (Pair.Value)
		{
			Pair.Value->OrbitRotationSensitivity = CurrentOrbitSensitivity;
			Pair.Value->ZoomSensitivity = CurrentZoomSensitivity;
		}
	}

	// Persist to config file
	if (UCesiumDISSettings* Settings = GetMutableDefault<UCesiumDISSettings>())
	{
		Settings->Camera.OrbitRotationSensitivity = CurrentOrbitSensitivity;
		Settings->Camera.ZoomSensitivity = CurrentZoomSensitivity;
		Settings->SaveConfig();
	}
}

void ACesiumDISDemoManager::ApplyOptionsPanelValues()
{
	if (ListenAddressTextBox.IsValid())
	{
		ListenAddress = ListenAddressTextBox->GetText().ToString().TrimStartAndEnd();
		if (ListenAddress.IsEmpty())
		{
			ListenAddress = TEXT("0.0.0.0");
		}
	}

	if (UDPPortTextBox.IsValid())
	{
		UDPPort = FMath::Clamp(FCString::Atoi(*UDPPortTextBox->GetText().ToString()), 1024, 65535);
		UDPPortTextBox->SetText(FText::FromString(FString::FromInt(UDPPort)));
	}

	if (ExerciseIDTextBox.IsValid())
	{
		ExerciseID = FMath::Clamp(FCString::Atoi(*ExerciseIDTextBox->GetText().ToString()), 0, 255);
		ExerciseIDTextBox->SetText(FText::FromString(FString::FromInt(ExerciseID)));
	}

	if (EntityTimeoutTextBox.IsValid())
	{
		EntityTimeoutSeconds = FMath::Max(FCString::Atof(*EntityTimeoutTextBox->GetText().ToString()), 1.0f);
		EntityTimeoutTextBox->SetText(FText::FromString(FString::SanitizeFloat(EntityTimeoutSeconds, 0)));
	}

	if (OrbitSensitivityTextBox.IsValid())
	{
		CurrentOrbitSensitivity = FMath::Clamp(FCString::Atof(*OrbitSensitivityTextBox->GetText().ToString()), 0.01f, 10.0f);
		OrbitSensitivityTextBox->SetText(FText::FromString(FString::SanitizeFloat(CurrentOrbitSensitivity, 2)));
	}

	if (ZoomSensitivityTextBox.IsValid())
	{
		CurrentZoomSensitivity = FMath::Clamp(FCString::Atof(*ZoomSensitivityTextBox->GetText().ToString()), 1.0f, 10000.0f);
		ZoomSensitivityTextBox->SetText(FText::FromString(FString::SanitizeFloat(CurrentZoomSensitivity, 2)));
	}

	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (Pair.Value)
		{
			Pair.Value->OrbitRotationSensitivity = CurrentOrbitSensitivity;
			Pair.Value->ZoomSensitivity = CurrentZoomSensitivity;
		}
	}

	if (PduRouter)
	{
		FCesiumDISPduFilter Filter;
		Filter.ExerciseID = static_cast<uint8>(FMath::Clamp(ExerciseID, 0, 255));
		PduRouter->SetFilter(Filter);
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
		const TCHAR* ModeText = TEXT("DeadReckoningSmoothed");
		switch (Status.MovementMode)
		{
		case ECesiumDISMovementMode::RawPDU:
			ModeText = TEXT("RawPDU");
			break;
		case ECesiumDISMovementMode::DeadReckoning:
			ModeText = TEXT("DeadReckoning");
			break;
		case ECesiumDISMovementMode::DeadReckoningSmoothed:
			ModeText = TEXT("DeadReckoningSmoothed");
			break;
		}

		const FString SecondsText = Status.SecondsSinceLastPdu >= 0.0f
			? FString::Printf(TEXT("%.2fs"), Status.SecondsSinceLastPdu)
			: TEXT("No PDU");
		const FString WarningText = Status.LastWarning.IsEmpty() ? TEXT("None") : Status.LastWarning;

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
						]
					]
				]
			]
		];

	ViewportClient->AddViewportWidgetContent(EntitiesPanelWidget.ToSharedRef(), 90);
	EnableUiInputMode();
}

void ACesiumDISDemoManager::EnableUiInputMode()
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

void ACesiumDISDemoManager::RestoreGameInputMode()
{
	APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PlayerController)
	{
		return;
	}

	const bool bAnyHudPanelVisible = StatusPanelWidget.IsValid() || EntitiesPanelWidget.IsValid() || SelectedEntityPanelWidget.IsValid();
	if (bAnyHudPanelVisible)
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerController->SetInputMode(InputMode);
		PlayerController->bShowMouseCursor = true;
		PlayerController->bEnableClickEvents = true;
		PlayerController->bEnableMouseOverEvents = true;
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

TArray<FCesiumDISEntityHudData> ACesiumDISDemoManager::GetEntityHudData() const
{
	TArray<FCesiumDISEntityHudData> Result;
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (IsValid(Pair.Value))
		{
			const float LastUpdate = LastUpdateTimes.FindRef(Pair.Key);
			FCesiumDISEntityHudData Data = Pair.Value->GetHudData(Now, LastUpdate);
			Data.MappedClassName = ResolveMappedClassName(LastEntityStatePdus.FindRef(Pair.Key).EntityType);
			Result.Add(Data);
		}
	}

	Result.Sort([](const FCesiumDISEntityHudData& Left, const FCesiumDISEntityHudData& Right)
	{
		return Left.SecondsSinceUpdate < Right.SecondsSinceUpdate;
	});
	return Result;
}

FCesiumDISEntityHudData ACesiumDISDemoManager::GetSelectedEntityHudData() const
{
	if (bHasSelectedEntity)
	{
		if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(SelectedEntityID))
		{
			const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
			FCesiumDISEntityHudData Data = EntityActor->GetHudData(Now, LastUpdateTimes.FindRef(SelectedEntityID));
			Data.MappedClassName = EntityActor->IsUsingFallbackVisual() ? TEXT("未映射") : ResolveMappedClassName(LastEntityStatePdus.FindRef(SelectedEntityID).EntityType);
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
					const float LastUpdate = LastUpdateTimes.FindRef(Pair.Key);
					FCesiumDISEntityHudData Data = Pair.Value->GetHudData(Now, LastUpdate);
					Data.MappedClassName = ResolveMappedClassName(LastEntityStatePdus.FindRef(Pair.Key).EntityType);
					Item->Marking = Data.Marking;
					Item->DisIdText = Data.DisIdText;
					Item->SpeedMps = Data.SpeedMetersPerSecond;
					Item->MovementModeText = Data.MovementModeText;
					Item->SecondsSinceUpdate = Data.SecondsSinceUpdate;
					Item->MappedClassName = Pair.Value->IsUsingFallbackVisual() ? TEXT("未映射") : Data.MappedClassName;
					Item->ForceIDRaw = static_cast<uint8>(LastEntityStatePdus.FindRef(Pair.Key).ForceID);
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

		const float LastUpdate = LastUpdateTimes.FindRef(Pair.Key);
		FCesiumDISEntityHudData Data = Pair.Value->GetHudData(Now, LastUpdate);
		Data.MappedClassName = ResolveMappedClassName(LastEntityStatePdus.FindRef(Pair.Key).EntityType);

		auto Item = MakeShared<FEntityListItemData>();
		Item->EntityID = Pair.Key;
		Item->Marking = Data.Marking;
		Item->DisIdText = Data.DisIdText;
		Item->SpeedMps = Data.SpeedMetersPerSecond;
		Item->MovementModeText = Data.MovementModeText;
		Item->SecondsSinceUpdate = Data.SecondsSinceUpdate;
		Item->MappedClassName = Pair.Value->IsUsingFallbackVisual() ? TEXT("未映射") : Data.MappedClassName;
		Item->ForceIDRaw = static_cast<uint8>(LastEntityStatePdus.FindRef(Pair.Key).ForceID);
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

void ACesiumDISDemoManager::ShowSelectedEntityPanel()
{
	if (SelectedEntityPanelWidget.IsValid() || !GetWorld()) return;

	TWeakObjectPtr<ACesiumDISDemoManager> WeakThis(this);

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
						SNew(SVerticalBox)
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
										const FCesiumDISEntityHudData D = WeakThis->GetSelectedEntityHudData();
										return CesiumDISStyle::GetForceColor(static_cast<uint8>(WeakThis->LastEntityStatePdus.FindRef(WeakThis->SelectedEntityID).ForceID));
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
									const uint8 FID = static_cast<uint8>(WeakThis->LastEntityStatePdus.FindRef(WeakThis->SelectedEntityID).ForceID);
									return CesiumDISStyle::GetForceColor(FID);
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
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
						[
							SNew(SBorder)
							.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
							.BorderBackgroundColor(FLinearColor(0.1f, 0.16f, 0.12f, 0.8f))
							.Padding(0.0f)
							[
								SNew(SBox).HeightOverride(1.0f)
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							MakeDetailRow(TEXT("相机模式"),
								FText::FromString(CameraRig ? CesiumDISEntityViewModeToText(CameraRig->GetViewMode()) : TEXT("自由视角")))
						]
						+ SVerticalBox::Slot().AutoHeight()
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
						]
						+ SVerticalBox::Slot().AutoHeight()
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
									const auto& Pdus = WeakThis->LastEntityStatePdus;
									const auto* Pdu = Pdus.Find(WeakThis->SelectedEntityID);
									const uint8 FID = Pdu ? static_cast<uint8>(Pdu->ForceID) : 0;
									return FText::FromString(FString::Printf(TEXT("%s (ForceID=%d)"), *CesiumDISStyle::GetForceText(FID), FID));
								})
								.ColorAndOpacity_Lambda([WeakThis]()
								{
									if (!WeakThis.IsValid()) return CesiumDISStyle::ForceUnknown;
									const auto& Pdus = WeakThis->LastEntityStatePdus;
									const auto* Pdu = Pdus.Find(WeakThis->SelectedEntityID);
									const uint8 FID = Pdu ? static_cast<uint8>(Pdu->ForceID) : 0;
									return CesiumDISStyle::GetForceColor(FID);
								})
								.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							MakeDetailRow_Lambda(WeakThis, TEXT("实体类型"),
								[](ACesiumDISDemoManager* M) { return FText::FromString(M->GetSelectedEntityHudData().EntityTypeText); })
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							MakeDetailRow_Lambda(WeakThis, TEXT("映射资源"),
								[](ACesiumDISDemoManager* M) { return FText::FromString(M->GetSelectedEntityHudData().MappedClassName); })
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							MakeDetailRow_Lambda(WeakThis, TEXT("速度"),
								[](ACesiumDISDemoManager* M) { return FText::FromString(FString::Printf(TEXT("%.1f m/s"), M->GetSelectedEntityHudData().SpeedMetersPerSecond)); })
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							MakeDetailRow_Lambda(WeakThis, TEXT("航向/俯仰/横滚"),
								[](ACesiumDISDemoManager* M) {
									const auto D = M->GetSelectedEntityHudData();
									return FText::FromString(FString::Printf(TEXT("%.1f / %.1f / %.1f deg"), D.HeadingDegrees, D.PitchDegrees, D.RollDegrees));
								})
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							MakeDetailRow_Lambda(WeakThis, TEXT("经纬高"),
								[](ACesiumDISDemoManager* M) { return FText::FromString(M->GetSelectedEntityHudData().LlaSummaryText); })
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							MakeDetailRow_Lambda(WeakThis, TEXT("ECEF"),
								[](ACesiumDISDemoManager* M) { return FText::FromString(M->GetSelectedEntityHudData().EcefSummaryText); })
						]
						+ SVerticalBox::Slot().AutoHeight()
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
						]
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
	if (SelectedEntityPanelWidget.IsValid() && GetWorld())
	{
		if (UGameViewportClient* VC = GetWorld()->GetGameViewport())
		{
			VC->RemoveViewportWidgetContent(SelectedEntityPanelWidget.ToSharedRef());
		}
		SelectedEntityPanelWidget.Reset();
	}
}
