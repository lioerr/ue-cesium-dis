#include "CesiumDISCameraRigComponent.h"

#include "CesiumDISEntityActor.h"
#include "GameFramework/PlayerController.h"

void UCesiumDISCameraRigComponent::SetViewMode(APlayerController* PlayerController, ACesiumDISEntityActor* EntityActor, ECesiumDISEntityViewMode NewMode)
{
	if (!PlayerController || !EntityActor)
	{
		return;
	}

	if (ViewMode == ECesiumDISEntityViewMode::FreeFlying)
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

	if (PreviousViewTarget.IsValid())
	{
		PlayerController->SetViewTargetWithBlend(PreviousViewTarget.Get(), 0.35f);
	}

	TrackedEntity.Reset();
	ViewMode = ECesiumDISEntityViewMode::FreeFlying;
}
