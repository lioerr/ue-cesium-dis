#include "DIS/AircraftCamera/CesiumDISAircraftCameraService.h"

#include "DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h"
#include "CesiumDISSettings.h"
#include "CesiumDISEntityActor.h"
#include "Engine/TextureRenderTarget2D.h"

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

	if (!IsValid(Record.Camera))
	{
		Record.Camera = NewObject<UCesiumDISAircraftCameraComponent>(Entity);
		Entity->AddInstanceComponent(Record.Camera);
		Record.Camera->RegisterComponent();
	}

	Record.Camera->SetStreamerId(FString::Printf(
		TEXT("aircraft-%d-%d-%d"), EntityID.Site, EntityID.Application, EntityID.Entity));

	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	FCesiumDISAircraftCameraSlotDefinition SlotDef;
	if (Settings && Settings->AircraftCamera.CameraSlots.Num() > 0)
	{
		SlotDef = Settings->AircraftCamera.CameraSlots[0];
	}
	Record.Camera->ApplyConfiguration(SlotDef);
}

void UCesiumDISAircraftCameraService::UnregisterEntity(const FEntityID& EntityID)
{
	if (FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID))
	{
		if (IsValid(Record->Camera))
		{
			Record->Camera->SetPreviewRequested(false);
			Record->Camera->SetStreamSubscriberCount(0);
			Record->Camera->DestroyComponent();
		}
		CameraRecords.Remove(EntityID);
	}
}

bool UCesiumDISAircraftCameraService::IsCameraEnabled(const FEntityID& EntityID) const
{
	const FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
	return Record && IsValid(Record->Camera) && Record->Camera->IsCameraEnabled();
}

void UCesiumDISAircraftCameraService::SetCameraEnabled(const FEntityID& EntityID, bool bEnabled)
{
	if (FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
		Record && IsValid(Record->Camera))
	{
		Record->Camera->SetCameraEnabled(bEnabled);
	}
}

void UCesiumDISAircraftCameraService::SetPreviewRequested(const FEntityID& EntityID, bool bRequested)
{
	if (FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
		Record && IsValid(Record->Camera))
	{
		Record->Camera->SetPreviewRequested(bRequested);
	}
}

UTextureRenderTarget2D* UCesiumDISAircraftCameraService::GetRenderTarget(const FEntityID& EntityID) const
{
	const FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
	return Record && IsValid(Record->Camera) ? Record->Camera->GetRenderTarget() : nullptr;
}

FString UCesiumDISAircraftCameraService::GetStreamerId(const FEntityID& EntityID) const
{
	const FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
	return Record && IsValid(Record->Camera) ? Record->Camera->GetStreamerId() : FString();
}

bool UCesiumDISAircraftCameraService::TryGetConfiguration(const FEntityID& EntityID, FCesiumDISAircraftCameraSlotDefinition& OutConfig) const
{
	const FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
	if (!Record || !IsValid(Record->Camera)) { return false; }
	OutConfig = Record->Camera->GetConfiguration();
	return true;
}

void UCesiumDISAircraftCameraService::ApplyGlobalDefaultsToAll()
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	FCesiumDISAircraftCameraSlotDefinition SlotDef;
	if (Settings && Settings->AircraftCamera.CameraSlots.Num() > 0)
	{
		SlotDef = Settings->AircraftCamera.CameraSlots[0];
	}

	for (TPair<FEntityID, FCesiumDISAircraftCameraRecord>& Pair : CameraRecords)
	{
		FCesiumDISAircraftCameraRecord& Record = Pair.Value;
		if (IsValid(Record.Camera))
		{
			Record.Camera->ApplyConfiguration(SlotDef);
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
