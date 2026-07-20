#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CesiumDISCaptureCameraActor.generated.h"

class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

UCLASS()
class CESIUM_DIS_API ACesiumDISCaptureCameraActor : public AActor
{
	GENERATED_BODY()

public:
	ACesiumDISCaptureCameraActor();

	void EnsureRenderTarget(int32 Width, int32 Height);
	void SetCapturePose(const FVector& WorldLocation, const FRotator& WorldRotation, float HorizontalFovDegrees);
	void CaptureNow();
	UTextureRenderTarget2D* GetRenderTarget() const { return RenderTarget; }

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneCaptureComponent2D> SceneCapture;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;
};
