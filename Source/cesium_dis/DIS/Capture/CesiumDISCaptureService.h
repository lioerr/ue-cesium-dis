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
	/** Must run on game thread. */
	FCesiumDISCaptureResult Capture(UWorld* World, const FCesiumDISCaptureRequest& Request);

private:
	UPROPERTY(Transient)
	TObjectPtr<ACesiumDISCaptureCameraActor> CaptureActor;

	ACesiumGeoreference* ResolveGeoreference(UWorld* World) const;
	bool EncodeRenderTarget(
		UTextureRenderTarget2D* RT,
		ECesiumDISCaptureImageFormat Format,
		int32 JpegQuality,
		TArray<uint8>& OutBytes,
		FString& OutContentType,
		FString& OutError) const;
};
