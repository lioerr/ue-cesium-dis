#pragma once

#include "CoreMinimal.h"
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"
#include "PDUMasterInclude.h"
#include "UObject/Object.h"
#include "CesiumDISAircraftCameraService.generated.h"

class ACesiumDISEntityActor;
class UCesiumDISAircraftCameraComponent;
class UTextureRenderTarget2D;

USTRUCT()
struct FCesiumDISAircraftCameraRecord
{
	GENERATED_BODY()

	TWeakObjectPtr<ACesiumDISEntityActor> Entity;
};

UCLASS()
class CESIUM_DIS_API UCesiumDISAircraftCameraService : public UObject
{
	GENERATED_BODY()

public:
	static bool IsAircraftPdu(const FEntityStatePDU& Pdu);

	void RegisterEntity(const FEntityID& EntityID, ACesiumDISEntityActor* Entity);
	void UnregisterEntity(const FEntityID& EntityID);

	void SetSelectedEntity(const FEntityID& EntityID);
	void ClearSelectedEntity();

	void SetCameraViewEnabled(const FEntityID& EntityID, bool bEnabled);
	void SetActiveTabIndex(const FEntityID& EntityID, int32 TabIndex);
	UTextureRenderTarget2D* GetRenderTarget(const FEntityID& EntityID, int32 TabIndex) const;
	ECesiumDISAircraftCameraSlotStatus GetSlotStatus(const FEntityID& EntityID, int32 TabIndex) const;
	bool StopEntityCameras(const FEntityID& EntityID);

	void RebuildAllEntitiesFromGlobalSettings();
	void ReleaseAll();

	ACesiumDISEntityActor* FindEntity(const FEntityID& EntityID) const;
	int32 CountSlotsWithStatus(const FEntityID& EntityID, ECesiumDISAircraftCameraSlotStatus Status) const;
	static TArray<ECesiumDISAircraftCameraSlotStatus> BuildQuotaStatuses(int32 SlotCount, int32 MaxActiveCameras);

private:
	void StartEntityCameras(const FEntityID& EntityID);
	void ActivateCameraSlotOnNextTick(const FEntityID& EntityID, int32 SlotIndex);

	TMap<FEntityID, FCesiumDISAircraftCameraRecord> CameraRecords;
	FEntityID SelectedEntityID;
	bool bHasSelectedEntity = false;
};
