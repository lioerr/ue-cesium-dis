#include "CesiumDISCameraRigComponent.h"

#include "CesiumDISEntityActor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

void UCesiumDISCameraRigComponent::SetViewMode(APlayerController* PlayerController, ACesiumDISEntityActor* EntityActor, ECesiumDISEntityViewMode NewMode)
{
	if (!PlayerController || !EntityActor)
	{
		return;
	}

	// When leaving FreeFlying, remember the current view target (the pawn) so we can restore it later.
	if (ViewMode == ECesiumDISEntityViewMode::FreeFlying && NewMode != ECesiumDISEntityViewMode::FreeFlying)
	{
		PreviousViewTarget = PlayerController->GetViewTarget();
	}

	TrackedEntity = EntityActor;
	ViewMode = NewMode;
	EntityActor->ApplyCameraViewMode(NewMode);
	PlayerController->SetViewTargetWithBlend(EntityActor, 0.35f);
}

void UCesiumDISCameraRigComponent::RestoreFreeView(APlayerController* PlayerController)
{
	if (!PlayerController)
	{
		return;
	}

	ViewMode = ECesiumDISEntityViewMode::FreeFlying;
	TrackedEntity.Reset();

	// Prefer the previously stored view target (e.g. the GlobeAwareDefaultPawn).
	if (PreviousViewTarget.IsValid())
	{
		PlayerController->SetViewTargetWithBlend(PreviousViewTarget.Get(), 0.35f);
		PreviousViewTarget.Reset();
		return;
	}

	// Fallback: use the player's current pawn.
	if (PlayerController->GetPawn())
	{
		PlayerController->SetViewTargetWithBlend(PlayerController->GetPawn(), 0.35f);
	}
}

ECesiumDISEntityViewMode UCesiumDISCameraRigComponent::CycleViewMode(APlayerController* PlayerController, ACesiumDISEntityActor* EntityActor)
{
	if (!PlayerController || !EntityActor)
	{
		return ViewMode;
	}

	// If currently in FreeFlying, start from DirectView.
	ECesiumDISEntityViewMode BaseMode = (ViewMode == ECesiumDISEntityViewMode::FreeFlying)
		? ECesiumDISEntityViewMode::DirectView
		: ViewMode;

	ECesiumDISEntityViewMode NextMode;
	switch (BaseMode)
	{
	case ECesiumDISEntityViewMode::DirectView:
		NextMode = ECesiumDISEntityViewMode::LocalOrbit;
		break;
	case ECesiumDISEntityViewMode::LocalOrbit:
		NextMode = ECesiumDISEntityViewMode::WorldOrbit;
		break;
	case ECesiumDISEntityViewMode::WorldOrbit:
		NextMode = ECesiumDISEntityViewMode::DirectView;
		break;
	default:
		NextMode = ECesiumDISEntityViewMode::DirectView;
		break;
	}

	SetViewMode(PlayerController, EntityActor, NextMode);
	return NextMode;
}
