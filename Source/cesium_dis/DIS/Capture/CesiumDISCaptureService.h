#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCaptureTypes.h"
#include "UObject/Object.h"
#include "CesiumDISCaptureService.generated.h"

class ACesiumDISCaptureCameraActor;
class ACesiumGeoreference;
class UTextureRenderTarget2D;

UCLASS()
class CESIUM_DIS_API UCesiumDISCaptureService : public UObject
{
	GENERATED_BODY()

public:
	/** Must run on game thread. Pose + Cesium LOD camera + immediate capture (no settle wait). */
	FCesiumDISCaptureResult Capture(UWorld* World, const FCesiumDISCaptureRequest& Request);

	/** Must run on game thread. Pose actor and register/update Cesium additional camera for tile LOD. */
	bool PrepareView(UWorld* World, const FCesiumDISCaptureRequest& Request, FString& OutError);

	/** Must run on game thread. CaptureScene + encode using last PrepareView pose/size. */
	FCesiumDISCaptureResult CaptureFrame(UWorld* World, const FCesiumDISCaptureRequest& Request);

private:
	UPROPERTY(Transient)
	TObjectPtr<ACesiumDISCaptureCameraActor> CaptureActor;

	int32 CesiumCameraId = INDEX_NONE;
	FCesiumDISCaptureRequest LastMerged;

	ACesiumGeoreference* ResolveGeoreference(UWorld* World) const;
	bool EnsureCaptureActor(UWorld* World, FString& OutError);
	void UpdateCesiumLodCamera(UWorld* World, float HorizontalFovDegrees);
	bool EncodeRenderTarget(
		UTextureRenderTarget2D* RT,
		ECesiumDISCaptureImageFormat Format,
		int32 JpegQuality,
		TArray<uint8>& OutBytes,
		FString& OutContentType,
		FString& OutError) const;
};
