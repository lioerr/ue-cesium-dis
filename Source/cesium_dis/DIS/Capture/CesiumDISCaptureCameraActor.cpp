#include "CesiumDISCaptureCameraActor.h"
#include "CesiumGlobeAnchorComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"

ACesiumDISCaptureCameraActor::ACesiumDISCaptureCameraActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCapture"));
	SetRootComponent(SceneCapture);
	SceneCapture->bCaptureEveryFrame = false;
	SceneCapture->bCaptureOnMovement = false;
	SceneCapture->bAlwaysPersistRenderingState = true;
	SceneCapture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
	SceneCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	SceneCapture->ShowFlags.SetTemporalAA(false);
	SceneCapture->MaxViewDistanceOverride = 1.0e8f;

	GlobeAnchor = CreateDefaultSubobject<UCesiumGlobeAnchorComponent>(TEXT("CesiumGlobeAnchor"));
	GlobeAnchor->SetAdjustOrientationForGlobeWhenMoving(false);
	GlobeAnchor->SetTeleportWhenUpdatingTransform(true);
}

void ACesiumDISCaptureCameraActor::EnsureRenderTarget(int32 Width, int32 Height)
{
	if (!RenderTarget || RenderTarget->SizeX != Width || RenderTarget->SizeY != Height)
	{
		RenderTarget = NewObject<UTextureRenderTarget2D>(this);
		RenderTarget->InitCustomFormat(Width, Height, PF_B8G8R8A8, false);
		RenderTarget->UpdateResourceImmediate(true);
	}
	SceneCapture->TextureTarget = RenderTarget;
}

void ACesiumDISCaptureCameraActor::SetCapturePose(const FVector& WorldLocation, const FRotator& WorldRotation, float HorizontalFovDegrees)
{
	// Do not overwrite actor transform here — GlobeAnchor owns LLH/ESU pose.
	(void)WorldLocation;
	(void)WorldRotation;
	SceneCapture->FOVAngle = HorizontalFovDegrees;
}

void ACesiumDISCaptureCameraActor::SetStreamingCaptureEnabled(bool bEnabled)
{
	if (SceneCapture)
	{
		SceneCapture->bCaptureEveryFrame = bEnabled;
	}
}

void ACesiumDISCaptureCameraActor::CaptureNow()
{
	if (SceneCapture)
	{
		SceneCapture->CaptureScene();
	}
}
