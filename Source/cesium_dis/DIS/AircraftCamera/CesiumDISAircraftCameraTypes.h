#pragma once

#include "CoreMinimal.h"
#include "CesiumDISAircraftCameraTypes.generated.h"

UENUM(BlueprintType)
enum class ECesiumDISAircraftCameraSlotStatus : uint8
{
	Inactive,
	Active,
	SkippedQuota,
	StartFailed
};

USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISAircraftCameraSlotDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FGuid SlotId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FString DisplayName;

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

	void Sanitize(int32 SlotIndex);
};

USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISAircraftCameraGlobalSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 MaxActiveCameras = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 MaxStreamSubscribers = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera|WebRTC")
	FString SignallingAddress = TEXT("127.0.0.1");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera|WebRTC")
	int32 SignallingPort = 8888;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	TArray<FCesiumDISAircraftCameraSlotDefinition> CameraSlots;

	void Sanitize();
	FString MakeSignallingServerURL() const;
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

CESIUM_DIS_API FString MakeAircraftCameraTabLabel(const FCesiumDISAircraftCameraSlotDefinition& Slot, int32 Index);
CESIUM_DIS_API bool ShouldShowAircraftCameraWindow(bool bIsAircraft, bool bCameraViewEnabled);
