#include "DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h"

#include "CesiumCameraManager.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogCesiumDISAircraftCamera, Log, All);

UCesiumDISAircraftCameraComponent::UCesiumDISAircraftCameraComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	StreamerId = FString::Printf(
		TEXT("AircraftCamera-%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
}

void UCesiumDISAircraftCameraComponent::ApplyConfiguration(
	const FCesiumDISAircraftCameraConfig& InConfiguration)
{
	StopVideoStreamer();
	bVideoStreamerStartFailed = false;
	Configuration = InConfiguration;
	Configuration.Sanitize();
	UpdateCaptureState();
}

void UCesiumDISAircraftCameraComponent::SetCameraEnabled(bool bEnabled)
{
	if (bCameraEnabled != bEnabled)
	{
		bVideoStreamerStartFailed = false;
	}
	bCameraEnabled = bEnabled;
	UpdateCaptureState();
}

void UCesiumDISAircraftCameraComponent::SetStreamerId(
	const FString& InStreamerId)
{
	if (StreamerId == InStreamerId)
	{
		return;
	}

	StopVideoStreamer();
	bVideoStreamerStartFailed = false;
	StreamerId = InStreamerId;
	UpdateCaptureState();
}

void UCesiumDISAircraftCameraComponent::SetPreviewRequested(bool bRequested)
{
	Demand.SetPreviewRequested(bRequested);
	UpdateCaptureState();
}

void UCesiumDISAircraftCameraComponent::SetStreamSubscriberCount(int32 Count)
{
	Demand.SetStreamSubscriberCount(Count);
	UpdateCaptureState();
}

bool UCesiumDISAircraftCameraComponent::IsCaptureActive() const
{
	return bCameraEnabled && Demand.IsActive() && SceneCapture && RenderTarget;
}

void UCesiumDISAircraftCameraComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopVideoStreamer();
	ReleaseCaptureResources();
	Super::EndPlay(EndPlayReason);
}

void UCesiumDISAircraftCameraComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	StopVideoStreamer();
	ReleaseCaptureResources();
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

void UCesiumDISAircraftCameraComponent::UpdateCaptureState()
{
	if (!bCameraEnabled)
	{
		StopVideoStreamer();
		bReportedMissingAttachment = false;
		ReleaseCaptureResources();
		return;
	}

	if (Demand.IsActive())
	{
		EnsureCaptureResources();
		EnsureVideoStreamer();
		return;
	}

	bReportedMissingAttachment = false;
	if (EnsureRenderTarget() && EnsureVideoStreamer())
	{
		// Keep the render target registered with Pixel Streaming for discovery,
		// but do not run SceneCapture until preview or a player requests it.
		ReleaseCaptureResources(false);
		return;
	}

	ReleaseCaptureResources();
}

void UCesiumDISAircraftCameraComponent::EnsureCaptureResources()
{
	AActor* Owner = GetOwner();
	USceneComponent* OwnerRoot = Owner ? Owner->GetRootComponent() : nullptr;
	if (!OwnerRoot)
	{
		if (!bReportedMissingAttachment)
		{
			bReportedMissingAttachment = true;
			UE_LOG(
				LogCesiumDISAircraftCamera,
				Warning,
				TEXT("Aircraft camera '%s' cannot create a scene capture because its owner has no root component."),
				*GetNameSafe(Owner));
		}
		return;
	}
	bReportedMissingAttachment = false;

	if (!SceneCapture)
	{
		UWorld* World = Owner->GetWorld();
		if (!World)
		{
			UE_LOG(
				LogCesiumDISAircraftCamera,
				Warning,
				TEXT("Aircraft camera '%s' cannot create its SceneCapture2D proxy because its owner has no world."),
				*GetNameSafe(Owner));
			return;
		}

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = Owner;
		SpawnParameters.ObjectFlags |= RF_Transient;
		CaptureProxyActor = World->SpawnActor<ASceneCapture2D>(
			ASceneCapture2D::StaticClass(),
			FTransform::Identity,
			SpawnParameters);
		if (!CaptureProxyActor)
		{
			UE_LOG(
				LogCesiumDISAircraftCamera,
				Warning,
				TEXT("Aircraft camera '%s' failed to create its SceneCapture2D proxy."),
				*GetNameSafe(Owner));
			return;
		}

		CaptureProxyActor->AttachToComponent(OwnerRoot, FAttachmentTransformRules::KeepRelativeTransform);
		SceneCapture = CaptureProxyActor->GetCaptureComponent2D();
	}

	if (!EnsureRenderTarget())
	{
		return;
	}

	ApplyCaptureSettings();
	RegisterCesiumLodCapture();
}

bool UCesiumDISAircraftCameraComponent::EnsureRenderTarget()
{
	if (RenderTarget &&
		RenderTarget->SizeX == Configuration.Width &&
		RenderTarget->SizeY == Configuration.Height)
	{
		return true;
	}

	StopVideoStreamer();
	ReleaseRenderTarget();
	RenderTarget = NewObject<UTextureRenderTarget2D>(
		this,
		NAME_None,
		RF_Transient);
	if (!RenderTarget)
	{
		UE_LOG(
			LogCesiumDISAircraftCamera,
			Warning,
			TEXT("Aircraft camera '%s' failed to allocate its render target."),
			*GetName());
		return false;
	}

	RenderTarget->InitCustomFormat(
		Configuration.Width,
		Configuration.Height,
		PF_B8G8R8A8,
		false);
	RenderTarget->UpdateResourceImmediate(true);
	return true;
}

bool UCesiumDISAircraftCameraComponent::EnsureVideoStreamer()
{
	if (!RenderTarget)
	{
		return false;
	}
	if (bVideoStreamerStartFailed)
	{
		return false;
	}

	if (!VideoStreamer)
	{
		VideoStreamer =
			MakeUnique<FCesiumDISAircraftVideoStreamer>(StreamerId);
		TWeakObjectPtr<UCesiumDISAircraftCameraComponent> WeakThis(this);
		VideoStreamer->SetSubscriberCountChanged(
			[WeakThis](int32 Count)
			{
				if (WeakThis.IsValid())
				{
					WeakThis->HandleSubscriberCountChanged(Count);
				}
			});
	}

	VideoStreamer->SetMaxSubscribers(Configuration.MaxStreamSubscribers);
	if (VideoStreamer->IsStreaming())
	{
		return true;
	}

	FString Error;
	const bool bStarted = VideoStreamer->Start(
		RenderTarget,
		Configuration.FrameRate,
		Configuration.BitrateKbps,
		Configuration.MakeSignallingServerURL(),
		Error);
	bVideoStreamerStartFailed = !bStarted;
	return bStarted;
}

void UCesiumDISAircraftCameraComponent::StopVideoStreamer()
{
	if (!VideoStreamer)
	{
		Demand.SetStreamSubscriberCount(0);
		return;
	}

	bStoppingVideoStreamer = true;
	VideoStreamer->Stop();
	Demand.SetStreamSubscriberCount(0);
	bStoppingVideoStreamer = false;
	VideoStreamer.Reset();
}

void UCesiumDISAircraftCameraComponent::HandleSubscriberCountChanged(
	int32 Count)
{
	Demand.SetStreamSubscriberCount(Count);
	if (!bStoppingVideoStreamer)
	{
		UpdateCaptureState();
	}
}

void UCesiumDISAircraftCameraComponent::ApplyCaptureSettings()
{
	if (!SceneCapture || !RenderTarget)
	{
		return;
	}

	SceneCapture->SetRelativeLocation(Configuration.RelativeLocationMeters * 100.0);
	SceneCapture->SetRelativeRotation(
		(Configuration.CameraLocalAxisCorrection.Quaternion() *
		 Configuration.RelativeRotation.Quaternion())
			.GetNormalized()
			.Rotator());
	SceneCapture->FOVAngle = Configuration.HorizontalFovDegrees;
	SceneCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	SceneCapture->bCaptureEveryFrame = true;
	SceneCapture->TextureTarget = RenderTarget;
}

void UCesiumDISAircraftCameraComponent::ReleaseCaptureResources(
	bool bReleaseRenderTarget)
{
	if (SceneCapture)
	{
		SceneCapture->bCaptureEveryFrame = false;
		SceneCapture->TextureTarget = nullptr;
		SceneCapture->Deactivate();
	}

	if (bReleaseRenderTarget)
	{
		ReleaseRenderTarget();
	}
	UnregisterCesiumLodCapture();
	bReportedMissingCameraManager = false;

	if (CaptureProxyActor)
	{
		CaptureProxyActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		CaptureProxyActor->Destroy();
		CaptureProxyActor = nullptr;
	}

	SceneCapture = nullptr;
}

void UCesiumDISAircraftCameraComponent::ReleaseRenderTarget()
{
	if (SceneCapture && SceneCapture->TextureTarget == RenderTarget)
	{
		SceneCapture->TextureTarget = nullptr;
	}

	if (RenderTarget)
	{
		RenderTarget->ReleaseResource();
		RenderTarget = nullptr;
	}
}

void UCesiumDISAircraftCameraComponent::RegisterCesiumLodCapture()
{
	if (!CaptureProxyActor)
	{
		return;
	}

	ACesiumCameraManager::GetDefaultCameraManager(this);
	bool bFoundCameraManager = false;
	for (TActorIterator<ACesiumCameraManager> It(GetWorld()); It; ++It)
	{
		bFoundCameraManager = true;
		ACesiumCameraManager* CameraManager = *It;
		CameraManager->SceneCaptures.AddUnique(CaptureProxyActor);
		RegisteredCameraManagers.AddUnique(CameraManager);
	}

	if (bFoundCameraManager)
	{
		bReportedMissingCameraManager = false;
	}
	else if (!bReportedMissingCameraManager)
	{
		bReportedMissingCameraManager = true;
		UE_LOG(
			LogCesiumDISAircraftCamera,
			Warning,
			TEXT("Aircraft camera '%s' could not locate a Cesium camera manager for LOD registration."),
			*GetName());
	}
}

void UCesiumDISAircraftCameraComponent::UnregisterCesiumLodCapture()
{
	for (const TWeakObjectPtr<ACesiumCameraManager>& CameraManager :
		 RegisteredCameraManagers)
	{
		if (CameraManager.IsValid() && CaptureProxyActor)
		{
			CameraManager->SceneCaptures.Remove(CaptureProxyActor);
		}
	}

	RegisteredCameraManagers.Reset();
}
