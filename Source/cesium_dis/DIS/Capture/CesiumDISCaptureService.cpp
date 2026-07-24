#include "CesiumDISCaptureService.h"

#include "CesiumCamera.h"
#include "CesiumCameraManager.h"
#include "CesiumDISCaptureCameraActor.h"
#include "CesiumDISCaptureMath.h"
#include "CesiumGeoreference.h"
#include "CesiumGlobeAnchorComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Modules/ModuleManager.h"
#include "RenderingThread.h"
#include "TextureResource.h"

ACesiumGeoreference* UCesiumDISCaptureService::ResolveGeoreference(UWorld* World) const
{
	return ACesiumGeoreference::GetDefaultGeoreference(World);
}

bool UCesiumDISCaptureService::EnsureCaptureActor(UWorld* World, FString& OutError)
{
	if (!IsValid(CaptureActor) || CaptureActor->GetWorld() != World)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.ObjectFlags |= RF_Transient;
		CaptureActor = World->SpawnActor<ACesiumDISCaptureCameraActor>(SpawnParams);
		CesiumCameraId = INDEX_NONE;
	}

	if (!IsValid(CaptureActor))
	{
		OutError = TEXT("failed to spawn capture actor");
		return false;
	}
	return true;
}

void UCesiumDISCaptureService::UpdateCesiumLodCamera(UWorld* World, float HorizontalFovDegrees)
{
	ACesiumCameraManager* CameraManager = ACesiumCameraManager::GetDefaultCameraManager(World);
	if (!CameraManager || !IsValid(CaptureActor))
	{
		return;
	}

	const FCesiumCamera LodCamera(
		FVector2D(static_cast<double>(LastMerged.Width), static_cast<double>(LastMerged.Height)),
		CaptureActor->GetActorLocation(),
		CaptureActor->GetActorRotation(),
		static_cast<double>(HorizontalFovDegrees));

	if (CesiumCameraId == INDEX_NONE || !CameraManager->UpdateCamera(CesiumCameraId, LodCamera))
	{
		CesiumCameraId = CameraManager->AddCamera(LodCamera);
	}
}

bool UCesiumDISCaptureService::EncodeRenderTarget(
	UTextureRenderTarget2D* RT,
	ECesiumDISCaptureImageFormat Format,
	int32 JpegQuality,
	TArray<uint8>& OutBytes,
	FString& OutContentType,
	FString& OutError) const
{
	if (!RT)
	{
		OutError = TEXT("render target unavailable");
		return false;
	}

	FTextureRenderTargetResource* Resource = RT->GameThread_GetRenderTargetResource();
	TArray<FColor> Pixels;
	if (!Resource || !Resource->ReadPixels(Pixels))
	{
		OutError = TEXT("failed to read render target pixels");
		return false;
	}

	IImageWrapperModule& ImageWrapperModule =
		FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
	const EImageFormat ImageFormat =
		(Format == ECesiumDISCaptureImageFormat::Png) ? EImageFormat::PNG : EImageFormat::JPEG;
	TSharedPtr<IImageWrapper> Wrapper = ImageWrapperModule.CreateImageWrapper(ImageFormat);
	if (!Wrapper.IsValid())
	{
		OutError = TEXT("failed to create image wrapper");
		return false;
	}

	TArray<uint8> Raw;
	Raw.SetNumUninitialized(Pixels.Num() * 4);
	for (int32 Index = 0; Index < Pixels.Num(); ++Index)
	{
		Raw[Index * 4 + 0] = Pixels[Index].R;
		Raw[Index * 4 + 1] = Pixels[Index].G;
		Raw[Index * 4 + 2] = Pixels[Index].B;
		Raw[Index * 4 + 3] = Pixels[Index].A;
	}

	if (!Wrapper->SetRaw(Raw.GetData(), Raw.Num(), RT->SizeX, RT->SizeY, ERGBFormat::RGBA, 8))
	{
		OutError = TEXT("failed to set raw image data");
		return false;
	}

	const TArray64<uint8> Compressed = (Format == ECesiumDISCaptureImageFormat::Jpeg)
		? Wrapper->GetCompressed(JpegQuality)
		: Wrapper->GetCompressed();
	if (Compressed.Num() == 0)
	{
		OutError = TEXT("failed to compress image");
		return false;
	}

	OutBytes.Append(Compressed.GetData(), Compressed.Num());
	OutContentType =
		(Format == ECesiumDISCaptureImageFormat::Png) ? TEXT("image/png") : TEXT("image/jpeg");
	return true;
}

bool UCesiumDISCaptureService::PrepareView(
	UWorld* World,
	const FCesiumDISCaptureRequest& Request,
	FString& OutError)
{
	check(IsInGameThread());

	if (!World)
	{
		OutError = TEXT("world unavailable");
		return false;
	}

	FCesiumDISCaptureRequest Merged;
	if (!FCesiumDISCaptureMath::MergeWithDefaults(Request, Merged, OutError))
	{
		return false;
	}

	if (!ResolveGeoreference(World))
	{
		OutError = TEXT("georeference unavailable");
		return false;
	}

	if (!EnsureCaptureActor(World, OutError))
	{
		return false;
	}

	UCesiumGlobeAnchorComponent* GlobeAnchor = CaptureActor->GetGlobeAnchor();
	if (!GlobeAnchor)
	{
		OutError = TEXT("globe anchor unavailable");
		return false;
	}

	GlobeAnchor->MoveToLongitudeLatitudeHeight(FVector(Merged.Lon, Merged.Lat, Merged.Alt));

	const FRotator EsuRot = FCesiumDISCaptureMath::EnuQuatToEsuRotator(Merged.Quat);
	GlobeAnchor->SetEastSouthUpRotation(EsuRot.Quaternion());

	const float HFov = FCesiumDISCaptureMath::HorizontalFovDegrees(Merged.Width, Merged.Fx);
	CaptureActor->EnsureRenderTarget(Merged.Width, Merged.Height);
	CaptureActor->SetCapturePose(
		CaptureActor->GetActorLocation(),
		CaptureActor->GetActorRotation(),
		HFov);
	CaptureActor->SetStreamingCaptureEnabled(true);

	LastMerged = Merged;
	UpdateCesiumLodCamera(World, HFov);

	// Player cameras also drive Cesium LOD; keep the pawn near the capture view while settling.
	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			if (UCesiumGlobeAnchorComponent* PawnAnchor =
					Pawn->FindComponentByClass<UCesiumGlobeAnchorComponent>())
			{
				PawnAnchor->MoveToLongitudeLatitudeHeight(FVector(Merged.Lon, Merged.Lat, Merged.Alt));
				PawnAnchor->SetEastSouthUpRotation(EsuRot.Quaternion());
			}
			else
			{
				Pawn->SetActorLocationAndRotation(
					CaptureActor->GetActorLocation(),
					CaptureActor->GetActorRotation(),
					false,
					nullptr,
					ETeleportType::TeleportPhysics);
			}
		}
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("Capture HTTP: prepared %dx%d fov=%.2f at LLH=(%.6f,%.6f,%.2f) unreal=(%.1f,%.1f,%.1f) cesiumCam=%d"),
		Merged.Width,
		Merged.Height,
		HFov,
		Merged.Lat,
		Merged.Lon,
		Merged.Alt,
		CaptureActor->GetActorLocation().X,
		CaptureActor->GetActorLocation().Y,
		CaptureActor->GetActorLocation().Z,
		CesiumCameraId);
	return true;
}

FCesiumDISCaptureResult UCesiumDISCaptureService::CaptureFrame(
	UWorld* World,
	const FCesiumDISCaptureRequest& Request)
{
	check(IsInGameThread());

	FCesiumDISCaptureResult Result;
	FString Error;

	if (!World || !IsValid(CaptureActor) || CaptureActor->GetWorld() != World)
	{
		Result.HttpStatus = 500;
		Result.Error = TEXT("capture actor not prepared");
		return Result;
	}

	FCesiumDISCaptureRequest Merged;
	if (!FCesiumDISCaptureMath::MergeWithDefaults(Request, Merged, Error))
	{
		Result.HttpStatus = 400;
		Result.Error = Error;
		return Result;
	}

	const float HFov = FCesiumDISCaptureMath::HorizontalFovDegrees(Merged.Width, Merged.Fx);
	UpdateCesiumLodCamera(World, HFov);

	CaptureActor->SetStreamingCaptureEnabled(false);
	CaptureActor->CaptureNow();
	FlushRenderingCommands();

	UTextureRenderTarget2D* RenderTarget = CaptureActor->GetRenderTarget();
	if (!EncodeRenderTarget(
		RenderTarget,
		Merged.Format,
		Merged.JpegQuality,
		Result.ImageBytes,
		Result.ContentType,
		Result.Error))
	{
		UE_LOG(LogTemp, Error, TEXT("Capture HTTP: encode failed: %s"), *Result.Error);
		Result.HttpStatus = 500;
		return Result;
	}

	UE_LOG(LogTemp, Log, TEXT("Capture HTTP: success bytes=%d type=%s"), Result.ImageBytes.Num(), *Result.ContentType);
	Result.bSuccess = true;
	Result.HttpStatus = 200;
	return Result;
}

FCesiumDISCaptureResult UCesiumDISCaptureService::Capture(
	UWorld* World,
	const FCesiumDISCaptureRequest& Request)
{
	FCesiumDISCaptureResult Result;
	FString Error;
	if (!PrepareView(World, Request, Error))
	{
		Result.bSuccess = false;
		Result.HttpStatus = Error.Contains(TEXT("georeference")) ? 503
			: (Error.Contains(TEXT("lat")) || Error.Contains(TEXT("lon")) || Error.Contains(TEXT("quat"))
				|| Error.Contains(TEXT("width")) || Error.Contains(TEXT("height")) || Error.Contains(TEXT("fx")))
				? 400
				: 500;
		Result.Error = Error;
		return Result;
	}
	return CaptureFrame(World, Request);
}
