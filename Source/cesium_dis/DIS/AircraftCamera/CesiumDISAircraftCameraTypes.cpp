#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"

namespace
{
	constexpr double MaxSafeWorldCoordinateCentimeters = 100000000.0;

	bool IsFinite(const FVector& Value)
	{
		return FMath::IsFinite(Value.X) && FMath::IsFinite(Value.Y) && FMath::IsFinite(Value.Z);
	}

	bool IsSafeRelativeLocationMeters(const FVector& Value)
	{
		const FVector ValueCentimeters = Value * 100.0;
		return IsFinite(ValueCentimeters)
			&& FMath::Abs(ValueCentimeters.X) <= MaxSafeWorldCoordinateCentimeters
			&& FMath::Abs(ValueCentimeters.Y) <= MaxSafeWorldCoordinateCentimeters
			&& FMath::Abs(ValueCentimeters.Z) <= MaxSafeWorldCoordinateCentimeters;
	}

	bool IsFinite(const FRotator& Value)
	{
		return FMath::IsFinite(Value.Pitch) && FMath::IsFinite(Value.Yaw) && FMath::IsFinite(Value.Roll);
	}

	int32 ClampEven(int32 Value)
	{
		Value = FMath::Clamp(Value, 64, 4096);
		return Value % 2 == 0 ? Value : Value + 1;
	}
}

void FCesiumDISAircraftCameraSlotDefinition::Sanitize(int32 SlotIndex)
{
	if (!SlotId.IsValid())
	{
		SlotId = FGuid::NewGuid();
	}

	if (DisplayName.IsEmpty())
	{
		DisplayName = FString::Printf(TEXT("相机 %d"), SlotIndex + 1);
	}

	const FCesiumDISAircraftCameraSlotDefinition Defaults;
	if (!IsFinite(RelativeLocationMeters) || !IsSafeRelativeLocationMeters(RelativeLocationMeters))
	{
		RelativeLocationMeters = Defaults.RelativeLocationMeters;
	}
	if (!IsFinite(RelativeRotation))
	{
		RelativeRotation = Defaults.RelativeRotation;
	}
	if (!IsFinite(CameraLocalAxisCorrection))
	{
		CameraLocalAxisCorrection = Defaults.CameraLocalAxisCorrection;
	}

	Width = ClampEven(Width);
	Height = ClampEven(Height);
	FrameRate = FMath::Clamp(FrameRate, 1, 60);
	HorizontalFovDegrees = FMath::Clamp(HorizontalFovDegrees, 5.0f, 170.0f);
	BitrateKbps = FMath::Clamp(BitrateKbps, 250, 50000);
}

void FCesiumDISAircraftCameraGlobalSettings::Sanitize()
{
	MaxActiveCameras = FMath::Clamp(MaxActiveCameras, 1, 16);
	MaxStreamSubscribers = FMath::Clamp(MaxStreamSubscribers, 1, 64);

	SignallingAddress.TrimStartAndEndInline();
	if (SignallingAddress.IsEmpty())
	{
		SignallingAddress = TEXT("127.0.0.1");
	}
	SignallingPort = FMath::Clamp(SignallingPort, 1, 65535);

	TSet<FGuid> SeenIds;
	for (int32 Index = 0; Index < CameraSlots.Num(); ++Index)
	{
		FCesiumDISAircraftCameraSlotDefinition& Slot = CameraSlots[Index];
		Slot.Sanitize(Index);

		while (SeenIds.Contains(Slot.SlotId))
		{
			Slot.SlotId = FGuid::NewGuid();
		}
		SeenIds.Add(Slot.SlotId);
	}
}

FString FCesiumDISAircraftCameraGlobalSettings::MakeSignallingServerURL() const
{
	return FString::Printf(TEXT("ws://%s:%d"), *SignallingAddress, SignallingPort);
}

FString MakeAircraftCameraTabLabel(const FCesiumDISAircraftCameraSlotDefinition& Slot, int32 Index)
{
	if (!Slot.DisplayName.IsEmpty())
	{
		return Slot.DisplayName;
	}
	return FString::Printf(TEXT("相机 %d"), Index + 1);
}

bool ShouldShowAircraftCameraWindow(bool bIsAircraft, bool bCameraViewEnabled)
{
	return bIsAircraft && bCameraViewEnabled;
}
