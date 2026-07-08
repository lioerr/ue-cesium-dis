#include "CesiumDISEntityActor.h"

#include "CesiumDISReceiveComponent.h"
#include "CesiumDISStateConverter.h"
#include "CesiumDISTrailComponent.h"
#include "CesiumGlobeAnchorComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/SpringArmComponent.h"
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

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Root);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(90.0f);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetVisibility(false);
	Label->SetCastShadow(false);
	// Billboard effect: rotate label to face the camera every tick
	// Note: UTextRenderComponent doesn't have SetTicksPerSpace, bTickWhenOffscreen, or SetActorRelativeRotation
	// These properties are set by default appropriately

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

	ReceiveComponent = CreateDefaultSubobject<UCesiumDISReceiveComponent>(TEXT("DISReceiveState"));
	TrailComponent = CreateDefaultSubobject<UCesiumDISTrailComponent>(TEXT("DISTrail"));
}

void ACesiumDISEntityActor::BeginPlay()
{
	Super::BeginPlay();
}

void ACesiumDISEntityActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ACesiumDISEntityActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Smooth camera orbit in LocalOrbit mode
	UpdateFollowCameraTransform(DeltaTime);

	// Billboard: update label orientation every frame to face camera
	UpdateLabel();

	if (!ReceiveComponent)
	{
		return;
	}

	FEntityStatePDU DeadReckonedPdu;
	if (ReceiveComponent->ComputeStateForTick(DeltaTime, DeadReckonedPdu))
	{
		ApplyStateToCesium(DeadReckonedPdu, false);
	}
}

void ACesiumDISEntityActor::InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode)
{
	EntityID = Pdu.EntityID;
	Marking = Pdu.Marking.TrimStartAndEnd();
	ForceID = Pdu.ForceID;
	VisualProfile = InProfile;
	MovementMode = InMovementMode;
	if (ReceiveComponent)
	{
		ReceiveComponent->SetMovementMode(MovementMode);
		ReceiveComponent->SetMaxSingleUpdateMeters(MaxSingleUpdateMeters);
	}

	ApplyVisualProfile();
	UpdateLabel();
	HandleEntityStatePDU(Pdu);
}

void ACesiumDISEntityActor::HandleEntityStatePDU(const FEntityStatePDU& Pdu)
{
	if (ReceiveComponent)
	{
		ReceiveComponent->SetEntityState(Pdu);
	}

	if (MovementMode == ECesiumDISMovementMode::RawPDU)
	{
		ApplyStateToCesium(Pdu, true);
		return;
	}

	ApplyStateToCesium(Pdu, true);
}

void ACesiumDISEntityActor::HandleEntityStateUpdatePDU(const FEntityStateUpdatePDU& Pdu)
{
	FEntityStatePDU Converted;
	Converted = Pdu;
	if (ReceiveComponent)
	{
		ReceiveComponent->SetEntityStateUpdate(Pdu);
	}
	ApplyStateToCesium(Converted, true);
}

FCesiumDISEntityHudData ACesiumDISEntityActor::GetHudData(float CurrentWorldTime, float LastUpdateWorldTime) const
{
	const float SecondsSinceUpdate = LastUpdateWorldTime >= 0.0f ? FMath::Max(CurrentWorldTime - LastUpdateWorldTime, 0.0f) : -1.0f;
	const FEntityStatePDU& HudPdu = ReceiveComponent ? ReceiveComponent->GetLastEntityState() : FEntityStatePDU();
	return FCesiumDISEntityHudData::FromEntityState(HudPdu, SecondsSinceUpdate, MovementMode);
}

void ACesiumDISEntityActor::ApplyCameraViewMode(ECesiumDISEntityViewMode ViewMode)
{
	CurrentCameraViewMode = ViewMode;

	if (!CameraBoom)
	{
		return;
	}

	switch (ViewMode)
	{
	case ECesiumDISEntityViewMode::DirectView:
		CameraBoom->TargetArmLength = 850.0f;
		CameraBoom->SetRelativeRotation(FRotator(-8.0f, 0.0f, 0.0f));
		break;
	case ECesiumDISEntityViewMode::LocalOrbit:
		// Use relative rotation so the camera follows the entity's rotation.
		CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
		break;
	case ECesiumDISEntityViewMode::FreeFlying:
		break;
	}
}

void ACesiumDISEntityActor::SetVisualizationOptions(bool bInShowLabels, bool bInShowIcons, bool bInShowTrails, int32 MaxTrailPoints)
{
	bShowTrails = bInShowTrails;
	if (Label)
	{
		Label->SetVisibility(bInShowLabels);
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

	// Smooth interpolation toward target values using actual frame time
	CameraOrbitYawDegrees = FMath::FInterpTo(CameraOrbitYawDegrees, TargetOrbitYawDegrees, DeltaTime, 12.0f);
	CameraOrbitPitchDegrees = FMath::FInterpTo(CameraOrbitPitchDegrees, TargetOrbitPitchDegrees, DeltaTime, 12.0f);
	CameraOrbitDistance = FMath::FInterpTo(CameraOrbitDistance, TargetCameraDistance, DeltaTime, 12.0f);

	CameraBoom->TargetArmLength = CameraOrbitDistance;

	// LocalOrbit: relative rotation (follows entity rotation)
	CameraBoom->SetRelativeRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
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

	if (Label)
	{
		Label->SetRelativeLocation(VisualProfile.LabelOffset);
	}
}

void ACesiumDISEntityActor::ApplyStateToCesium(const FEntityStatePDU& Pdu, bool bAllowJumpReset)
{
	if (!GlobeAnchor || !FCesiumDISStateConverter::IsValidEntityState(Pdu))
	{
		return;
	}

	if (!bAllowJumpReset && ReceiveComponent && ReceiveComponent->ShouldRejectJump(Pdu.EcefLocation))
	{
		return;
	}

	GlobeAnchor->MoveToEarthCenteredEarthFixedPosition(Pdu.EcefLocation);
	GlobeAnchor->SetEastSouthUpRotation(FCesiumDISStateConverter::MakeEastSouthUpRotation(Pdu));
	if (ReceiveComponent)
	{
		ReceiveComponent->MarkAppliedEcef(Pdu.EcefLocation);
	}
	if (bShowTrails && TrailComponent)
	{
		TrailComponent->AppendEcefPoint(Pdu.EcefLocation);
	}
}

void ACesiumDISEntityActor::UpdateLabel()
{
	if (!Label)
	{
		return;
	}

	// Billboard: rotate label to always face the camera
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (APlayerCameraManager* CameraManager = PC ? PC->PlayerCameraManager : nullptr)
		{
			const FVector CameraLocation = CameraManager->GetCameraLocation();
			const FRotator CameraRotation = CameraManager->GetCameraRotation();
			// Convert FRotator to FQuat for multiplication
			const FQuat CameraQuaternion = CameraRotation.Quaternion();
			const FQuat InverseActorQuat = GetActorTransform().Inverse().GetRotation();
			const FQuat ResultQuat = InverseActorQuat * CameraQuaternion;
			Label->SetRelativeRotation(ResultQuat.Rotator());
		}
	}

	const FString EntityName = Marking.IsEmpty()
		? FString::Printf(TEXT("%d:%d:%d"), EntityID.Site, EntityID.Application, EntityID.Entity)
		: Marking;
	Label->SetText(FText::FromString(EntityName));
	Label->SetTextRenderColor(GetForceColor());
}

FColor ACesiumDISEntityActor::GetForceColor() const
{
	if (VisualProfile.bOverrideForceColor)
	{
		return VisualProfile.ForceColorOverride;
	}

	switch (static_cast<uint8>(ForceID))
	{
	case 1:
	case 4:
		return FColor::Green;
	case 2:
	case 5:
		return FColor::Red;
	case 3:
	case 6:
		return FColor::Yellow;
	default:
		return FColor::White;
	}
}
