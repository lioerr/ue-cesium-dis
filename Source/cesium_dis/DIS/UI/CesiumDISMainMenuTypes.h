#pragma once

#include "CoreMinimal.h"
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"
#include "CesiumDISVisualProfile.h" // ECesiumDISMovementMode

enum class ECesiumDISMainMenuCategory : uint8
{
	Network = 0,
	Camera,
	Visual,
	AircraftCamera
};

struct FCesiumDISMainMenuSettings
{
	FString ListenAddress = TEXT("0.0.0.0");
	int32 UDPPort = 3001;
	int32 ExerciseID = 1;
	float EntityTimeoutSeconds = 30.f;
	float OrbitSensitivity = 1.f;
	float ZoomSensitivity = 500.f;
	bool bShowIcons = true;
	float IconDistanceThresholdMeters = 1000.f;
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;
	FCesiumDISAircraftCameraSettings AircraftCamera;

	static FString MovementModeDisplayText(ECesiumDISMovementMode Mode)
	{
		switch (Mode)
		{
		case ECesiumDISMovementMode::RawPDU: return TEXT("原始PDU");
		case ECesiumDISMovementMode::DeadReckoning: return TEXT("航位推算");
		case ECesiumDISMovementMode::DeadReckoningSmoothed: return TEXT("航位推算平滑");
		default: return TEXT("未知");
		}
	}

	static ECesiumDISMovementMode CycleMovementMode(ECesiumDISMovementMode Mode)
	{
		// Cycle: RawPDU -> DeadReckoning -> DeadReckoningSmoothed -> RawPDU.
		switch (Mode)
		{
		case ECesiumDISMovementMode::RawPDU: return ECesiumDISMovementMode::DeadReckoning;
		case ECesiumDISMovementMode::DeadReckoning: return ECesiumDISMovementMode::DeadReckoningSmoothed;
		default: return ECesiumDISMovementMode::RawPDU;
		}
	}

	void Sanitize()
	{
		ListenAddress.TrimStartAndEndInline();
		if (ListenAddress.IsEmpty()) { ListenAddress = TEXT("0.0.0.0"); }
		UDPPort = FMath::Clamp(UDPPort, 1024, 65535);
		ExerciseID = FMath::Clamp(ExerciseID, 0, 255);
		EntityTimeoutSeconds = FMath::Max(EntityTimeoutSeconds, 1.f);
		OrbitSensitivity = FMath::Clamp(OrbitSensitivity, 0.01f, 10.f);
		ZoomSensitivity = FMath::Clamp(ZoomSensitivity, 1.f, 5000.f);
		IconDistanceThresholdMeters = FMath::Clamp(IconDistanceThresholdMeters, 10.f, 1000000.f);
		AircraftCamera.Sanitize();
	}
};
