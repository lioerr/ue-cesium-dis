#pragma once

#include "CoreMinimal.h"
#include "CesiumDISAircraftCameraTypes.generated.h"

USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISAircraftCameraSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FVector RelativeLocationMeters = FVector(0.0, 0.0, -2.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FRotator RelativeRotation = FRotator(90.0, 0.0, 0.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FRotator CameraLocalAxisCorrection = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 Width = 1280;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 Height = 720;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 FrameRate = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	float HorizontalFovDegrees = 70.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 BitrateKbps = 4000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 MaxActiveCameras = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 MaxStreamSubscribers = 8;

	/** Pixel Streaming signalling host (without scheme). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera|WebRTC")
	FString SignallingAddress = TEXT("127.0.0.1");

	/** Pixel Streaming signalling WebSocket port. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera|WebRTC")
	int32 SignallingPort = 8888;

	void Sanitize();
	FString MakeSignallingServerURL() const;
};

USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISAircraftCameraOverrides
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideRelativeLocationMeters = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FVector RelativeLocationMeters = FVector(0.0, 0.0, -2.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideRelativeRotation = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FRotator RelativeRotation = FRotator(90.0, 0.0, 0.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideCameraLocalAxisCorrection = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FRotator CameraLocalAxisCorrection = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideWidth = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 Width = 1280;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideHeight = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 Height = 720;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideFrameRate = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 FrameRate = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideHorizontalFovDegrees = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	float HorizontalFovDegrees = 70.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideBitrateKbps = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 BitrateKbps = 4000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideMaxActiveCameras = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 MaxActiveCameras = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideMaxStreamSubscribers = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 MaxStreamSubscribers = 8;
};

USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISAircraftCameraConfig : public FCesiumDISAircraftCameraSettings
{
	GENERATED_BODY()

	static FCesiumDISAircraftCameraConfig Merge(
		const FCesiumDISAircraftCameraSettings& Defaults,
		const FCesiumDISAircraftCameraOverrides& Overrides);

	static FTransform MakeMountedTransform(
		const FTransform& AircraftTransform,
		const FCesiumDISAircraftCameraConfig& Config);
};

USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISAircraftCameraDemand
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aircraft Camera")
	bool bPreviewRequested = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aircraft Camera")
	int32 StreamSubscriberCount = 0;

	void SetPreviewRequested(bool bRequested) { bPreviewRequested = bRequested; }
	void SetStreamSubscriberCount(int32 Count) { StreamSubscriberCount = FMath::Max(0, Count); }
	bool IsActive() const { return bPreviewRequested || StreamSubscriberCount > 0; }
};
