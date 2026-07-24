#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CesiumDISCaptureCameraActor.generated.h"

class UCesiumGlobeAnchorComponent;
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
	void SetStreamingCaptureEnabled(bool bEnabled);
	void CaptureNow();
	UTextureRenderTarget2D* GetRenderTarget() const { return RenderTarget; }

	UCesiumGlobeAnchorComponent* GetGlobeAnchor() const { return GlobeAnchor; }

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCesiumGlobeAnchorComponent> GlobeAnchor;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneCaptureComponent2D> SceneCapture;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;
};
