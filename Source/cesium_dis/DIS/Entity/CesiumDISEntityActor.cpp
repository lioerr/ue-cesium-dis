#include "CesiumDISEntityActor.h"

#include "CesiumDISStateConverter.h"
#include "CesiumDISTrailComponent.h"
#include "CesiumDISEntityVisualSettings.h"
#include "CesiumDISSettings.h"
#include "CesiumDISDemoManager.h"
#include "CesiumGlobeAnchorComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "CesiumDISEntityLabelWidget.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ACesiumDISEntityActor::ACesiumDISEntityActor()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetRelativeScale3D(FVector(120.0f, 60.0f, 30.0f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (ConeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(ConeMesh.Object);
	}

	SkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMesh"));
	SkeletalMesh->SetupAttachment(Root);
	SkeletalMesh->SetVisibility(false);

	LabelWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("LabelWidget"));
	LabelWidgetComponent->SetupAttachment(Root);
	LabelWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	LabelWidgetComponent->SetDrawAtDesiredSize(false);
	LabelWidgetComponent->SetDrawSize(FVector2D(100.0f, 20.0f));
	LabelWidgetComponent->SetVisibility(true);
	LabelWidgetComponent->SetCastShadow(false);
	LabelWidgetComponent->SetWidgetClass(UCesiumDISEntityLabelWidget::StaticClass());

	GlobeAnchor = CreateDefaultSubobject<UCesiumGlobeAnchorComponent>(TEXT("CesiumGlobeAnchor"));
	GlobeAnchor->SetAdjustOrientationForGlobeWhenMoving(true);
	GlobeAnchor->SetTeleportWhenUpdatingTransform(true);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("FollowCameraBoom"));
	CameraBoom->SetupAttachment(Root);
	CameraBoom->TargetArmLength = CameraOrbitDistance;
	CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
	CameraBoom->bDoCollisionTest = false;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);

	// === GRILL DISReceiveComponent ===
	GrDISReceiveComponent = CreateDefaultSubobject<UDISReceiveComponent>(TEXT("GrDISReceive"));
	GrDISReceiveComponent->PerformDeadReckoning = true;
	GrDISReceiveComponent->PerformDeadReckoningSmoothing = true;
	GrDISReceiveComponent->DeadReckoningSmoothingPeriodSeconds = 0.5f;
	GrDISReceiveComponent->ApplyToOwner = false;
	GrDISReceiveComponent->DISTimeoutSeconds = 30.0f;
	GrDISReceiveComponent->DISCullingMode = EDISCullingMode::CullDeadReckoning;
	GrDISReceiveComponent->DISCullingDistance = 5000000.0f; // UE units (cm), ~50km

	TrailComponent = CreateDefaultSubobject<UCesiumDISTrailComponent>(TEXT("DISTrail"));

	SelectionIndicator = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SelectionIndicator"));
	SelectionIndicator->SetupAttachment(Root);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		SelectionIndicator->SetStaticMesh(CylinderMesh.Object);
	}
	SelectionIndicator->SetRelativeScale3D(FVector(2.5f, 2.5f, 0.02f));
	SelectionIndicator->SetRelativeLocation(FVector(0.0f, 0.0f, -2.0f));
	SelectionIndicator->SetVisibility(false);
	SelectionIndicator->SetCastShadow(false);
}

void ACesiumDISEntityActor::BeginPlay()
{
	Super::BeginPlay();

	if (GrDISReceiveComponent)
	{
		GrDISReceiveComponent->OnDeadReckoningUpdate.AddDynamic(this, &ACesiumDISEntityActor::HandleDeadReckoningUpdate);
		GrDISReceiveComponent->OnReceivedEntityStatePDU.AddDynamic(this, &ACesiumDISEntityActor::HandleReceivedEntityState);
		GrDISReceiveComponent->OnReceivedRemoveEntityPDU.AddDynamic(this, &ACesiumDISEntityActor::HandleReceivedRemoveEntity);
	}
}

void ACesiumDISEntityActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ACesiumDISDemoManager* Manager = ACesiumDISDemoManager::Get(this))
	{
		Manager->UnregisterEntity(EntityID);
	}
	Super::EndPlay(EndPlayReason);
}

void ACesiumDISEntityActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateFollowCameraTransform(DeltaTime);
	UpdateLabel();
	TickEffects(DeltaTime);
	// DeadReckoning is called by ADISGameManager::Tick on GrDISReceiveComponent.
	// No custom DR or smoothing logic here.
}

void ACesiumDISEntityActor::InitializeFromEntityState(const FEntityStatePDU& Pdu)
{
	EntityID = Pdu.EntityID;
	Marking = Pdu.Marking.TrimStartAndEnd();
	ForceID = Pdu.ForceID;

	// Resolve visual profile internally
	const UCesiumDISEntityVisualSettings* VisualSettings = GetDefault<UCesiumDISEntityVisualSettings>();
	if (VisualSettings)
	{
		VisualSettings->ResolveVisualProfile(Pdu, VisualProfile);
	}

	ApplyVisualProfile();

	// Set selection indicator color (amber)
	if (SelectionIndicator)
	{
		UMaterialInstanceDynamic* SelMat = SelectionIndicator->CreateDynamicMaterialInstance(0);
		if (SelMat)
		{
			SelMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.85f, 0.65f, 0.20f, 1.0f));
		}
	}

	// Apply visualization options from settings
	if (const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>())
	{
		SetVisualizationOptions(
			Settings->Visualization.bShowLabels,
			Settings->Visualization.bShowTrails,
			Settings->Visualization.MaxTrailPointsPerEntity);
	}

	UpdateLabel();

	// Register with DemoManager
	if (ACesiumDISDemoManager* Manager = ACesiumDISDemoManager::Get(this))
	{
		Manager->RegisterEntity(EntityID, this);
	}
}

void ACesiumDISEntityActor::HandleDeadReckoningUpdate(FEntityStatePDU DeadReckonedPdu)
{
	ApplyStateToCesium(DeadReckonedPdu, false);
}

void ACesiumDISEntityActor::HandleReceivedEntityState(FEntityStatePDU Pdu)
{
	LastEntityStateWorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	if (ACesiumDISDemoManager* Manager = ACesiumDISDemoManager::Get(this))
	{
		Manager->NotifyPduReceived();
	}

	if (!bHasInitialized)
	{
		InitializeFromEntityState(Pdu);
		bHasInitialized = true;
	}
	ApplyStateToCesium(Pdu, true);
}

void ACesiumDISEntityActor::HandleReceivedRemoveEntity(FRemoveEntityPDU Pdu)
{
	Destroy();
}

const FEntityStatePDU& ACesiumDISEntityActor::GetMostRecentEntityStatePdu() const
{
	static FEntityStatePDU EmptyPdu;
	return GrDISReceiveComponent ? GrDISReceiveComponent->MostRecentEntityStatePDU : EmptyPdu;
}

FCesiumDISEntityHudData ACesiumDISEntityActor::GetHudData(float CurrentWorldTime) const
{
	const float SecondsSinceUpdate = LastEntityStateWorldTime >= 0.0f
		? FMath::Max(CurrentWorldTime - LastEntityStateWorldTime, 0.0f)
		: -1.0f;
	const FEntityStatePDU& HudPdu = GetMostRecentEntityStatePdu();
	return FCesiumDISEntityHudData::FromEntityState(HudPdu, SecondsSinceUpdate, MovementMode);
}

void ACesiumDISEntityActor::ApplyCameraViewMode(ECesiumDISEntityViewMode ViewMode)
{
	CurrentCameraViewMode = ViewMode;

	if (LabelWidgetComponent)
	{
		const bool bShouldShow = bShowLabels && ViewMode != ECesiumDISEntityViewMode::Focus;
		LabelWidgetComponent->SetVisibility(bShouldShow);
	}

	if (!CameraBoom)
	{
		return;
	}

	switch (ViewMode)
	{
	case ECesiumDISEntityViewMode::Focus:
	{
		const FRotator ActorRot = GetActorRotation();
		const FRotator NoRollBase(ActorRot.Pitch, ActorRot.Yaw, 0.0f);
		CameraBoom->SetWorldRotation(NoRollBase + FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
	}
	break;
	case ECesiumDISEntityViewMode::FreeFlying:
		break;
	}
}

void ACesiumDISEntityActor::SetVisualizationOptions(bool bInShowLabels, bool bInShowTrails, int32 MaxTrailPoints)
{
	bShowTrails = bInShowTrails;
	bShowLabels = bInShowLabels;
	if (LabelWidgetComponent)
	{
		const bool bShouldShow = bShowLabels && CurrentCameraViewMode != ECesiumDISEntityViewMode::Focus;
		LabelWidgetComponent->SetVisibility(bShouldShow);
	}

	if (TrailComponent)
	{
		TrailComponent->SetMaxTrailPoints(MaxTrailPoints);
		if (!bInShowTrails)
		{
			TrailComponent->ClearTrail();
		}
	}
}

void ACesiumDISEntityActor::AddCameraOrbitInput(float YawDelta, float PitchDelta)
{
	TargetOrbitYawDegrees += YawDelta * OrbitRotationSensitivity;
	TargetOrbitPitchDegrees = FMath::Clamp(TargetOrbitPitchDegrees + PitchDelta * OrbitRotationSensitivity, -85.0f, 10.0f);
}

void ACesiumDISEntityActor::AddCameraZoomInput(float ZoomDelta)
{
	TargetCameraDistance = FMath::Clamp(TargetCameraDistance + ZoomDelta * ZoomSensitivity, 250.0f, 12000.0f);
}

void ACesiumDISEntityActor::UpdateFollowCameraTransform(float DeltaTime)
{
	if (!CameraBoom)
	{
		return;
	}

	CameraOrbitYawDegrees = FMath::FInterpTo(CameraOrbitYawDegrees, TargetOrbitYawDegrees, DeltaTime, 12.0f);
	CameraOrbitPitchDegrees = FMath::FInterpTo(CameraOrbitPitchDegrees, TargetOrbitPitchDegrees, DeltaTime, 12.0f);
	CameraOrbitDistance = FMath::FInterpTo(CameraOrbitDistance, TargetCameraDistance, DeltaTime, 12.0f);

	CameraBoom->TargetArmLength = CameraOrbitDistance;

	if (CurrentCameraViewMode == ECesiumDISEntityViewMode::Focus)
	{
		const FRotator ActorRot = GetActorRotation();
		const FRotator NoRollBase(ActorRot.Pitch, ActorRot.Yaw, 0.0f);
		const FRotator OrbitOffset(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f);
		CameraBoom->SetWorldRotation(NoRollBase + OrbitOffset);
	}
	else
	{
		CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
	}
}

void ACesiumDISEntityActor::ApplyVisualProfile()
{
	const bool bHasStatic = VisualProfile.StaticMesh != nullptr;
	const bool bHasSkeletal = VisualProfile.SkeletalMesh != nullptr;

	if (bHasStatic && Mesh)
	{
		Mesh->SetStaticMesh(VisualProfile.StaticMesh);
		Mesh->SetVisibility(true);
		if (SkeletalMesh) SkeletalMesh->SetVisibility(false);
		bUsingFallbackVisual = false;
	}
	else if (bHasSkeletal && SkeletalMesh)
	{
		SkeletalMesh->SetSkeletalMeshAsset(VisualProfile.SkeletalMesh);
		SkeletalMesh->SetVisibility(true);
		if (Mesh) Mesh->SetVisibility(false);
		bUsingFallbackVisual = false;
	}
	else
	{
		if (Mesh) Mesh->SetVisibility(true);
		if (SkeletalMesh) SkeletalMesh->SetVisibility(false);
		bUsingFallbackVisual = true;
	}

	if (Mesh)
	{
		Mesh->SetRelativeScale3D(FVector(VisualProfile.Scale));
		Mesh->SetRelativeRotation(FRotator(0.0f, VisualProfile.MeshYawOffsetDegrees, 0.0f));
	}

	if (SkeletalMesh)
	{
		SkeletalMesh->SetRelativeScale3D(FVector(VisualProfile.Scale));
		SkeletalMesh->SetRelativeRotation(FRotator(0.0f, VisualProfile.MeshYawOffsetDegrees, 0.0f));
	}

	if (LabelWidgetComponent)
	{
		LabelWidgetComponent->SetRelativeLocation(VisualProfile.LabelOffset);
	}
}

void ACesiumDISEntityActor::ApplyStateToCesium(const FEntityStatePDU& Pdu, bool bAllowJumpReset)
{
	if (!GlobeAnchor || !FCesiumDISStateConverter::IsValidEntityState(Pdu))
	{
		return;
	}

	if (!bAllowJumpReset && ShouldRejectJump(Pdu.EcefLocation))
	{
		return;
	}

	GlobeAnchor->MoveToEarthCenteredEarthFixedPosition(Pdu.EcefLocation);
	GlobeAnchor->SetEastSouthUpRotation(FCesiumDISStateConverter::MakeEastSouthUpRotation(Pdu));
	MarkAppliedEcef(Pdu.EcefLocation);

	if (bShowTrails && TrailComponent)
	{
		TrailComponent->AppendEcefPoint(Pdu.EcefLocation);
	}
}

bool ACesiumDISEntityActor::ShouldRejectJump(const FVector& NewEcefLocation) const
{
	if (!bHasAppliedState)
	{
		return false;
	}
	return FCesiumDISStateConverter::IsLargeJump(LastAppliedEcef, NewEcefLocation, MaxSingleUpdateMeters * 100.0f);
}

void ACesiumDISEntityActor::UpdateLabel()
{
	if (!LabelWidgetComponent)
	{
		return;
	}

	const bool bShouldShowLabel = bShowLabels && CurrentCameraViewMode != ECesiumDISEntityViewMode::Focus;
	LabelWidgetComponent->SetVisibility(bShouldShowLabel);

	if (UCesiumDISEntityLabelWidget* LabelWidget = Cast<UCesiumDISEntityLabelWidget>(LabelWidgetComponent->GetUserWidgetObject()))
	{
		// Read entity name and force from GRILL component
		const FString EntityName = (GrDISReceiveComponent && !GrDISReceiveComponent->EntityMarking.IsEmpty())
			? GrDISReceiveComponent->EntityMarking
			: FString::Printf(TEXT("%d:%d:%d"), EntityID.Site, EntityID.Application, EntityID.Entity);
		LabelWidget->SetLabelText(EntityName);

		const uint8 ForceIdRaw = GrDISReceiveComponent
			? static_cast<uint8>(GrDISReceiveComponent->EntityForceID)
			: static_cast<uint8>(ForceID);
		LabelWidget->SetForceID(ForceIdRaw);

		const FVector2D DesiredSize = LabelWidget->GetDesiredLabelSize();
		LabelWidgetComponent->SetDrawSize(DesiredSize);
	}

	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (APlayerCameraManager* CameraManager = PC ? PC->PlayerCameraManager : nullptr)
		{
			const float Distance = FMath::Max(
				FVector::Distance(CameraManager->GetCameraLocation(),
								  LabelWidgetComponent->GetComponentLocation()), 1.0f);
			constexpr float ReferenceDistance = 5000.0f;
			const float ScaleFactor = FMath::Clamp(Distance / ReferenceDistance, 0.5f, 3.0f);
			LabelWidgetComponent->SetRelativeScale3D(FVector(ScaleFactor, ScaleFactor, ScaleFactor));
		}
	}
}

void ACesiumDISEntityActor::SetSelected(bool bSelected)
{
	if (SelectionIndicator)
	{
		SelectionIndicator->SetVisibility(bSelected);
	}
}
