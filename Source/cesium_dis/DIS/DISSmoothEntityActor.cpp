#include "DISSmoothEntityActor.h"

#include "CesiumGlobeAnchorComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ADISSmoothEntityActor::ADISSmoothEntityActor()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("UnitMesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetRelativeScale3D(FVector(120.0f, 60.0f, 30.0f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (ConeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(ConeMesh.Object);
	}

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Root);
	Label->SetRelativeLocation(FVector(0.0, 0.0, 220.0));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(90.0f);

	GlobeAnchor = CreateDefaultSubobject<UCesiumGlobeAnchorComponent>(TEXT("CesiumGlobeAnchor"));
	GlobeAnchor->SetAdjustOrientationForGlobeWhenMoving(true);
	GlobeAnchor->SetTeleportWhenUpdatingTransform(true);
}

void ADISSmoothEntityActor::BeginPlay()
{
	Super::BeginPlay();
	UpdateVisuals();
}

void ADISSmoothEntityActor::InitializeFromPdu(const FEntityStatePDU& Pdu)
{
	EntityID = Pdu.EntityID;
	Marking = Pdu.Marking.TrimStartAndEnd();
	ForceID = Pdu.ForceID;
	ApplyEntityStateUpdate(Pdu);
	UpdateVisuals();
}

void ADISSmoothEntityActor::ApplyEntityStateUpdate(const FEntityStatePDU& Pdu)
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	LastPacketWorldTime = Now;
	LastPacketEcef = Pdu.EcefLocation;
	LastVelocity = Pdu.EntityLinearVelocity;
	TargetRotation = MakeEastSouthUpRotation(Pdu);

	if (!bHasState)
	{
		DisplayEcef = LastPacketEcef;
		DisplayRotation = TargetRotation;
		bHasState = true;
	}
}

void ADISSmoothEntityActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bHasState || !GlobeAnchor)
	{
		return;
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : LastPacketWorldTime;
	const float PredictionSeconds = FMath::Clamp(Now - LastPacketWorldTime, 0.0f, MaxPredictionSeconds);
	const FVector PredictedEcef = LastPacketEcef + LastVelocity * PredictionSeconds;

	DisplayEcef = FMath::VInterpTo(DisplayEcef, PredictedEcef, DeltaTime, PositionInterpSpeed);
	DisplayRotation = FQuat::Slerp(DisplayRotation, TargetRotation, FMath::Clamp(DeltaTime * RotationInterpSpeed, 0.0f, 1.0f)).GetNormalized();

	GlobeAnchor->MoveToEarthCenteredEarthFixedPosition(DisplayEcef);
	GlobeAnchor->SetEastSouthUpRotation(DisplayRotation);
}

FQuat ADISSmoothEntityActor::MakeEastSouthUpRotation(const FEntityStatePDU& Pdu)
{
	// DIS psi: 0=North, clockwise positive (compass heading)
	// ESU Yaw: 0=East, positive rotates East→South→West→North (clockwise from above)
	// Mapping: UE_Yaw = psi - 90 (offset from North-based to East-based)
	const float YawDeg = FMath::RadiansToDegrees(Pdu.EntityOrientation.Yaw) - 90.0f;
	const float PitchDeg = FMath::RadiansToDegrees(Pdu.EntityOrientation.Pitch);
	const float RollDeg = FMath::RadiansToDegrees(Pdu.EntityOrientation.Roll);
	return FRotator(PitchDeg, YawDeg, RollDeg).Quaternion();
}

void ADISSmoothEntityActor::UpdateVisuals()
{
	if (Label)
	{
		const FString EntityName = Marking.IsEmpty()
			? FString::Printf(TEXT("%d:%d:%d"), EntityID.Site, EntityID.Application, EntityID.Entity)
			: Marking;
		Label->SetText(FText::FromString(EntityName));
		Label->SetTextRenderColor(GetForceColor());
	}
}

FColor ADISSmoothEntityActor::GetForceColor() const
{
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