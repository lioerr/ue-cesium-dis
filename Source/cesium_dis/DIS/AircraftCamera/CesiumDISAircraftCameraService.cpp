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
	ACesiumDISEntityActor* Entity,
	const FCesiumDISAircraftCameraOverrides& Overrides)
{
	if (!IsValid(Entity) || !IsAircraftPdu(Entity->GetMostRecentEntityStatePdu()))
	{
		UnregisterEntity(EntityID);
		return;
	}

	FCesiumDISAircraftCameraRecord& Record = CameraRecords.FindOrAdd(EntityID);
	Record.Overrides = Overrides;
	if (!IsValid(Record.Camera))
	{
		Record.Camera = NewObject<UCesiumDISAircraftCameraComponent>(Entity);
		Entity->AddInstanceComponent(Record.Camera);
		Record.Camera->RegisterComponent();
	}

	Record.Camera->SetStreamerId(FString::Printf(
		TEXT("aircraft-%d-%d-%d"),
		EntityID.Site,
		EntityID.Application,
		EntityID.Entity));
	Record.Camera->ApplyConfiguration(MakeConfiguration(Record.Overrides));
}

void UCesiumDISAircraftCameraService::UnregisterEntity(const FEntityID& EntityID)
{
	if (FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID))
	{
		if (IsValid(Record->Camera))
		{
			// Clear demand before destroy so capture/RT/Cesium LOD unregister cleanly.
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

UTextureRenderTarget2D* UCesiumDISAircraftCameraService::GetRenderTarget(
	const FEntityID& EntityID) const
{
	const FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
	return Record && IsValid(Record->Camera) ? Record->Camera->GetRenderTarget() : nullptr;
}

FString UCesiumDISAircraftCameraService::GetStreamerId(const FEntityID& EntityID) const
{
	const FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
	return Record && IsValid(Record->Camera) ? Record->Camera->GetStreamerId() : FString();
}

bool UCesiumDISAircraftCameraService::TryGetConfiguration(
	const FEntityID& EntityID,
	FCesiumDISAircraftCameraConfig& OutConfig) const
{
	const FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
	if (!Record || !IsValid(Record->Camera))
	{
		return false;
	}

	OutConfig = Record->Camera->GetConfiguration();
	return true;
}

void UCesiumDISAircraftCameraService::ApplyGlobalDefaultsToAll()
{
	for (TPair<FEntityID, FCesiumDISAircraftCameraRecord>& Pair : CameraRecords)
	{
		FCesiumDISAircraftCameraRecord& Record = Pair.Value;
		if (IsValid(Record.Camera))
		{
			Record.Camera->ApplyConfiguration(MakeConfiguration(Record.Overrides));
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

FCesiumDISAircraftCameraConfig UCesiumDISAircraftCameraService::MakeConfiguration(
	const FCesiumDISAircraftCameraOverrides& Overrides) const
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	const FCesiumDISAircraftCameraSettings Defaults =
		Settings ? Settings->AircraftCamera : FCesiumDISAircraftCameraSettings();
	return FCesiumDISAircraftCameraConfig::Merge(Defaults, Overrides);
}
