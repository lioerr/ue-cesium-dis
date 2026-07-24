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

void FCesiumDISAircraftCameraSettings::Sanitize()
{
	const FCesiumDISAircraftCameraSettings DefaultSettings;
	if (!IsFinite(RelativeLocationMeters) || !IsSafeRelativeLocationMeters(RelativeLocationMeters))
	{
		RelativeLocationMeters = DefaultSettings.RelativeLocationMeters;
	}
	if (!IsFinite(RelativeRotation))
	{
		RelativeRotation = DefaultSettings.RelativeRotation;
	}
	if (!IsFinite(CameraLocalAxisCorrection))
	{
		CameraLocalAxisCorrection = DefaultSettings.CameraLocalAxisCorrection;
	}

	Width = ClampEven(Width);
	Height = ClampEven(Height);
	FrameRate = FMath::Clamp(FrameRate, 1, 60);
	HorizontalFovDegrees = FMath::Clamp(HorizontalFovDegrees, 5.0f, 170.0f);
	BitrateKbps = FMath::Clamp(BitrateKbps, 250, 50000);
	MaxActiveCameras = FMath::Clamp(MaxActiveCameras, 1, 16);
	MaxStreamSubscribers = FMath::Clamp(MaxStreamSubscribers, 1, 64);

	SignallingAddress.TrimStartAndEndInline();
	if (SignallingAddress.IsEmpty())
	{
		SignallingAddress = DefaultSettings.SignallingAddress;
	}
	SignallingPort = FMath::Clamp(SignallingPort, 1, 65535);
}

FString FCesiumDISAircraftCameraSettings::MakeSignallingServerURL() const
{
	return FString::Printf(TEXT("ws://%s:%d"), *SignallingAddress, SignallingPort);
}

FCesiumDISAircraftCameraConfig FCesiumDISAircraftCameraConfig::Merge(
	const FCesiumDISAircraftCameraSettings& Defaults,
	const FCesiumDISAircraftCameraOverrides& Overrides)
{
	FCesiumDISAircraftCameraConfig Config;
	Config.RelativeLocationMeters = Defaults.RelativeLocationMeters;
	Config.RelativeRotation = Defaults.RelativeRotation;
	Config.CameraLocalAxisCorrection = Defaults.CameraLocalAxisCorrection;
	Config.Width = Defaults.Width;
	Config.Height = Defaults.Height;
	Config.FrameRate = Defaults.FrameRate;
	Config.HorizontalFovDegrees = Defaults.HorizontalFovDegrees;
	Config.BitrateKbps = Defaults.BitrateKbps;
	Config.MaxActiveCameras = Defaults.MaxActiveCameras;
	Config.MaxStreamSubscribers = Defaults.MaxStreamSubscribers;
	Config.SignallingAddress = Defaults.SignallingAddress;
	Config.SignallingPort = Defaults.SignallingPort;

	if (Overrides.bOverrideRelativeLocationMeters) { Config.RelativeLocationMeters = Overrides.RelativeLocationMeters; }
	if (Overrides.bOverrideRelativeRotation) { Config.RelativeRotation = Overrides.RelativeRotation; }
	if (Overrides.bOverrideCameraLocalAxisCorrection) { Config.CameraLocalAxisCorrection = Overrides.CameraLocalAxisCorrection; }
	if (Overrides.bOverrideWidth) { Config.Width = Overrides.Width; }
	if (Overrides.bOverrideHeight) { Config.Height = Overrides.Height; }
	if (Overrides.bOverrideFrameRate) { Config.FrameRate = Overrides.FrameRate; }
	if (Overrides.bOverrideHorizontalFovDegrees) { Config.HorizontalFovDegrees = Overrides.HorizontalFovDegrees; }
	if (Overrides.bOverrideBitrateKbps) { Config.BitrateKbps = Overrides.BitrateKbps; }
	if (Overrides.bOverrideMaxActiveCameras) { Config.MaxActiveCameras = Overrides.MaxActiveCameras; }
	if (Overrides.bOverrideMaxStreamSubscribers) { Config.MaxStreamSubscribers = Overrides.MaxStreamSubscribers; }

	Config.Sanitize();
	return Config;
}

FTransform FCesiumDISAircraftCameraConfig::MakeMountedTransform(
	const FTransform& AircraftTransform,
	const FCesiumDISAircraftCameraConfig& Config)
{
	// Unreal/Hamilton composition A * B applies B first, so this applies the configured
	// relative rotation first and the camera-local axis correction second.
	const FQuat RelativeRotation = (
		Config.CameraLocalAxisCorrection.Quaternion() * Config.RelativeRotation.Quaternion()).GetNormalized();
	const FTransform RelativeTransform(
		RelativeRotation,
		Config.RelativeLocationMeters * 100.0,
		FVector::OneVector);
	return AircraftTransform * RelativeTransform;
}
