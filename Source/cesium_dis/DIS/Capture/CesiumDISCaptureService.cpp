#include "CesiumDISCaptureService.h"

#include "CesiumDISCaptureCameraActor.h"
#include "CesiumDISCaptureMath.h"
#include "CesiumGeoreference.h"
#include "CesiumGlobeAnchorComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Modules/ModuleManager.h"
#include "RenderingThread.h"
#include "TextureResource.h"

ACesiumGeoreference* UCesiumDISCaptureService::ResolveGeoreference(UWorld* World) const
{
	return ACesiumGeoreference::GetDefaultGeoreference(World);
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

FCesiumDISCaptureResult UCesiumDISCaptureService::Capture(
	UWorld* World,
	const FCesiumDISCaptureRequest& Request)
{
	check(IsInGameThread());

	FCesiumDISCaptureResult Result;

	if (!World)
	{
		Result.HttpStatus = 500;
		Result.Error = TEXT("world unavailable");
		return Result;
	}

	FCesiumDISCaptureRequest Merged;
	FString MergeError;
	if (!FCesiumDISCaptureMath::MergeWithDefaults(Request, Merged, MergeError))
	{
		Result.HttpStatus = 400;
		Result.Error = MergeError;
		return Result;
	}

	if (!ResolveGeoreference(World))
	{
		Result.HttpStatus = 503;
		Result.Error = TEXT("georeference unavailable");
		return Result;
	}

	if (!IsValid(CaptureActor) || CaptureActor->GetWorld() != World)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.ObjectFlags |= RF_Transient;
		CaptureActor = World->SpawnActor<ACesiumDISCaptureCameraActor>(SpawnParams);
	}

	if (!IsValid(CaptureActor))
	{
		Result.HttpStatus = 500;
		Result.Error = TEXT("failed to spawn capture actor");
		return Result;
	}

	UCesiumGlobeAnchorComponent* GlobeAnchor = CaptureActor->GetGlobeAnchor();
	if (!GlobeAnchor)
	{
		Result.HttpStatus = 500;
		Result.Error = TEXT("globe anchor unavailable");
		return Result;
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

	UE_LOG(LogTemp, Log, TEXT("Capture HTTP: capturing %dx%d fov=%.2f at LLH=(%.6f,%.6f,%.2f)"),
		Merged.Width, Merged.Height, HFov, Merged.Lat, Merged.Lon, Merged.Alt);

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
