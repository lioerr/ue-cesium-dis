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

	// Restore label visibility on the previously tracked entity
	if (TrackedEntity.IsValid())
	{
		TrackedEntity->ApplyCameraViewMode(ECesiumDISEntityViewMode::FreeFlying);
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
