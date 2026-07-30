#include "DIS/AircraftCamera/CesiumDISAircraftCameraService.h"

#include "DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h"
#include "CesiumDISSettings.h"
#include "CesiumDISEntityActor.h"
#include "Engine/TextureRenderTarget2D.h"
#include "TimerManager.h"

bool UCesiumDISAircraftCameraService::IsAircraftPdu(const FEntityStatePDU& Pdu)
{
	return Pdu.EntityType.Domain == 2;
}

void UCesiumDISAircraftCameraService::RegisterEntity(
	const FEntityID& EntityID,
	ACesiumDISEntityActor* Entity)
{
	if (!IsValid(Entity) || !IsAircraftPdu(Entity->GetMostRecentEntityStatePdu()))
	{
		UnregisterEntity(EntityID);
		return;
	}

	FCesiumDISAircraftCameraRecord& Record = CameraRecords.FindOrAdd(EntityID);
	Record.Entity = Entity;

	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	if (Settings)
	{
		Entity->RebuildCameraSlots(Settings->AircraftCamera);
	}
}

void UCesiumDISAircraftCameraService::UnregisterEntity(const FEntityID& EntityID)
{
	StopEntityCameras(EntityID);
	CameraRecords.Remove(EntityID);
}

void UCesiumDISAircraftCameraService::SetSelectedEntity(const FEntityID& EntityID)
{
	if (bHasSelectedEntity && SelectedEntityID == EntityID)
	{
		return;
	}

	if (bHasSelectedEntity)
	{
		StopEntityCameras(SelectedEntityID);
	}

	SelectedEntityID = EntityID;
	bHasSelectedEntity = true;

	ACesiumDISEntityActor* Actor = FindEntity(EntityID);
	if (Actor && Actor->IsCameraViewEnabled())
	{
		StartEntityCameras(EntityID);
	}
}

void UCesiumDISAircraftCameraService::ClearSelectedEntity()
{
	if (bHasSelectedEntity)
	{
		StopEntityCameras(SelectedEntityID);
	}
	bHasSelectedEntity = false;
	SelectedEntityID = FEntityID();
}

void UCesiumDISAircraftCameraService::SetCameraViewEnabled(const FEntityID& EntityID, bool bEnabled)
{
	ACesiumDISEntityActor* Actor = FindEntity(EntityID);
	if (!Actor)
	{
		return;
	}

	if (!bHasSelectedEntity || !(SelectedEntityID == EntityID))
	{
		Actor->SetCameraViewEnabled(false);
		return;
	}

	Actor->SetCameraViewEnabled(bEnabled);
	if (bEnabled)
	{
		StartEntityCameras(EntityID);
	}
	else
	{
		StopEntityCameras(EntityID);
	}
}

void UCesiumDISAircraftCameraService::SetActiveTabIndex(const FEntityID& EntityID, int32 TabIndex)
{
	if (ACesiumDISEntityActor* Actor = FindEntity(EntityID))
	{
		Actor->SetActiveCameraTabIndex(TabIndex);
	}
}

UTextureRenderTarget2D* UCesiumDISAircraftCameraService::GetRenderTarget(const FEntityID& EntityID, int32 TabIndex) const
{
	ACesiumDISEntityActor* Actor = FindEntity(EntityID);
	return Actor ? Actor->GetCameraSlotRenderTarget(TabIndex) : nullptr;
}

ECesiumDISAircraftCameraSlotStatus UCesiumDISAircraftCameraService::GetSlotStatus(const FEntityID& EntityID, int32 TabIndex) const
{
	ACesiumDISEntityActor* Actor = FindEntity(EntityID);
	if (!Actor)
	{
		return ECesiumDISAircraftCameraSlotStatus::Inactive;
	}
	return Actor->GetCameraSlotStatus(TabIndex);
}

bool UCesiumDISAircraftCameraService::StopEntityCameras(const FEntityID& EntityID)
{
	if (ACesiumDISEntityActor* Actor = FindEntity(EntityID))
	{
		Actor->StopAllCameraSlots();
	}
	return true;
}

void UCesiumDISAircraftCameraService::RebuildAllEntitiesFromGlobalSettings()
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	if (!Settings)
	{
		return;
	}

	for (TPair<FEntityID, FCesiumDISAircraftCameraRecord>& Pair : CameraRecords)
	{
		ACesiumDISEntityActor* Actor = Pair.Value.Entity.Get();
		if (!Actor)
		{
			continue;
		}
		StopEntityCameras(Pair.Key);
		Actor->RebuildCameraSlots(Settings->AircraftCamera);
	}

	if (bHasSelectedEntity)
	{
		ACesiumDISEntityActor* Selected = FindEntity(SelectedEntityID);
		if (Selected && Selected->IsCameraViewEnabled())
		{
			StartEntityCameras(SelectedEntityID);
		}
	}
}

void UCesiumDISAircraftCameraService::ReleaseAll()
{
	TArray<FEntityID> EntityIDs;
	CameraRecords.GetKeys(EntityIDs);
	for (const FEntityID& EntityID : EntityIDs)
	{
		UnregisterEntity(EntityID);
	}
}

ACesiumDISEntityActor* UCesiumDISAircraftCameraService::FindEntity(const FEntityID& EntityID) const
{
	const FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
	if (!Record)
	{
		return nullptr;
	}
	return Record->Entity.Get();
}

int32 UCesiumDISAircraftCameraService::CountSlotsWithStatus(const FEntityID& EntityID, ECesiumDISAircraftCameraSlotStatus Status) const
{
	ACesiumDISEntityActor* Actor = FindEntity(EntityID);
	if (!Actor)
	{
		return 0;
	}
	int32 Count = 0;
	for (const FCesiumDISAircraftCameraSlotRuntime& Slot : Actor->GetCameraSlots())
	{
		if (Slot.Status == Status)
		{
			++Count;
		}
	}
	return Count;
}

TArray<ECesiumDISAircraftCameraSlotStatus> UCesiumDISAircraftCameraService::BuildQuotaStatuses(int32 SlotCount, int32 MaxActiveCameras)
{
	TArray<ECesiumDISAircraftCameraSlotStatus> Result;
	Result.SetNum(SlotCount);
	for (int32 i = 0; i < SlotCount; ++i)
	{
		Result[i] = (i < MaxActiveCameras)
			? ECesiumDISAircraftCameraSlotStatus::Active
			: ECesiumDISAircraftCameraSlotStatus::SkippedQuota;
	}
	return Result;
}

void UCesiumDISAircraftCameraService::StartEntityCameras(const FEntityID& EntityID)
{
	ACesiumDISEntityActor* Actor = FindEntity(EntityID);
	if (!Actor)
	{
		return;
	}

	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	const int32 MaxActive = Settings ? Settings->AircraftCamera.MaxActiveCameras : 4;
	const TArray<ECesiumDISAircraftCameraSlotStatus> Statuses =
		BuildQuotaStatuses(Actor->GetCameraSlotCount(), MaxActive);

	TArray<FCesiumDISAircraftCameraSlotRuntime>& Slots = Actor->GetCameraSlotsMutable();
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		FCesiumDISAircraftCameraSlotRuntime& Slot = Slots[i];
		if (Statuses[i] == ECesiumDISAircraftCameraSlotStatus::Active)
		{
			if (IsValid(Slot.Component))
			{
				Slot.Component->SetCameraEnabled(true);
			}
			Slot.Status = ECesiumDISAircraftCameraSlotStatus::Active;
		}
		else
		{
			if (IsValid(Slot.Component))
			{
				Slot.Component->SetCameraEnabled(false);
			}
			Slot.Status = ECesiumDISAircraftCameraSlotStatus::SkippedQuota;
		}
	}

	if (Actor->GetCameraSlotCount() == 0 || !Actor->GetWorld())
	{
		return;
	}

	TWeakObjectPtr<UCesiumDISAircraftCameraService> WeakThis(this);
	Actor->GetWorld()->GetTimerManager().SetTimerForNextTick(
		FTimerDelegate::CreateLambda([WeakThis, EntityID]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->ActivateCameraSlotOnNextTick(EntityID, 0);
			}
		}));
}

void UCesiumDISAircraftCameraService::ActivateCameraSlotOnNextTick(
	const FEntityID& EntityID,
	int32 SlotIndex)
{
	ACesiumDISEntityActor* Actor = FindEntity(EntityID);
	if (!Actor || !bHasSelectedEntity || !(SelectedEntityID == EntityID) ||
		!Actor->IsCameraViewEnabled())
	{
		return;
	}

	TArray<FCesiumDISAircraftCameraSlotRuntime>& Slots = Actor->GetCameraSlotsMutable();
	if (!Slots.IsValidIndex(SlotIndex))
	{
		return;
	}

	FCesiumDISAircraftCameraSlotRuntime& Slot = Slots[SlotIndex];
	if (Slot.Status == ECesiumDISAircraftCameraSlotStatus::Active &&
		IsValid(Slot.Component))
	{
		Slot.Component->SetPreviewRequested(true);
	}

	const int32 NextSlotIndex = SlotIndex + 1;
	if (NextSlotIndex >= Slots.Num() || !Actor->GetWorld())
	{
		return;
	}

	TWeakObjectPtr<UCesiumDISAircraftCameraService> WeakThis(this);
	Actor->GetWorld()->GetTimerManager().SetTimerForNextTick(
		FTimerDelegate::CreateLambda([WeakThis, EntityID, NextSlotIndex]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->ActivateCameraSlotOnNextTick(EntityID, NextSlotIndex);
			}
		}));
}
