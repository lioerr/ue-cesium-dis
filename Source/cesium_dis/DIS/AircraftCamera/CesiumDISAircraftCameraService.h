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

	UPROPERTY(Transient)
	TObjectPtr<UCesiumDISAircraftCameraComponent> Camera = nullptr;

	FCesiumDISAircraftCameraOverrides Overrides;
};

UCLASS()
class CESIUM_DIS_API UCesiumDISAircraftCameraService : public UObject
{
	GENERATED_BODY()

public:
	static bool IsAircraftPdu(const FEntityStatePDU& Pdu);

	void RegisterEntity(
		const FEntityID& EntityID,
		ACesiumDISEntityActor* Entity,
		const FCesiumDISAircraftCameraOverrides& Overrides = FCesiumDISAircraftCameraOverrides());
	void UnregisterEntity(const FEntityID& EntityID);

	bool IsCameraEnabled(const FEntityID& EntityID) const;
	void SetCameraEnabled(const FEntityID& EntityID, bool bEnabled);
	void SetPreviewRequested(const FEntityID& EntityID, bool bRequested);
	UTextureRenderTarget2D* GetRenderTarget(const FEntityID& EntityID) const;
	FString GetStreamerId(const FEntityID& EntityID) const;
	bool TryGetConfiguration(const FEntityID& EntityID, FCesiumDISAircraftCameraConfig& OutConfig) const;
	void ApplyGlobalDefaultsToAll();
	void ReleaseAll();

private:
	FCesiumDISAircraftCameraConfig MakeConfiguration(
		const FCesiumDISAircraftCameraOverrides& Overrides) const;

	UPROPERTY(Transient)
	TMap<FEntityID, FCesiumDISAircraftCameraRecord> CameraRecords;
};
