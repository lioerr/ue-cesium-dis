#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCameraTypes.h"
#include "Components/ActorComponent.h"
#include "CesiumDISCameraRigComponent.generated.h"

class ACesiumDISEntityActor;

UCLASS(ClassGroup = (CesiumDIS), meta = (BlueprintSpawnableComponent))
class CESIUM_DIS_API UCesiumDISCameraRigComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void SetViewMode(APlayerController* PlayerController, ACesiumDISEntityActor* EntityActor, ECesiumDISEntityViewMode NewMode);
	void RestoreFreeView(APlayerController* PlayerController);
	ECesiumDISEntityViewMode GetViewMode() const { return ViewMode; }

#if WITH_DEV_AUTOMATION_TESTS
	void SetViewModeForTest(ECesiumDISEntityViewMode NewMode) { ViewMode = NewMode; }
	void ClearTrackedEntityForTest() { TrackedEntity.Reset(); ViewMode = ECesiumDISEntityViewMode::FreeFlying; }
#endif

private:
	ECesiumDISEntityViewMode ViewMode = ECesiumDISEntityViewMode::FreeFlying;
	TWeakObjectPtr<ACesiumDISEntityActor> TrackedEntity;
	TWeakObjectPtr<AActor> PreviousViewTarget;
};
