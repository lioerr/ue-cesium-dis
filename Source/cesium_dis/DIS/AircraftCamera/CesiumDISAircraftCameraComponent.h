#pragma once

#include "Components/ActorComponent.h"
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"
#include "DIS/AircraftCamera/CesiumDISAircraftVideoStreamer.h"
#include "CesiumDISAircraftCameraComponent.generated.h"

class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class ASceneCapture2D;
class ACesiumCameraManager;

UCLASS(ClassGroup = (CesiumDIS), meta = (BlueprintSpawnableComponent))
class CESIUM_DIS_API UCesiumDISAircraftCameraComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCesiumDISAircraftCameraComponent();

	void ApplyConfiguration(const FCesiumDISAircraftCameraConfig& InConfiguration);
	void SetCameraEnabled(bool bEnabled);
	void SetPreviewRequested(bool bRequested);
	void SetStreamSubscriberCount(int32 Count);
	void SetStreamerId(const FString& InStreamerId);

	bool IsCameraEnabled() const { return bCameraEnabled; }
	bool IsCaptureActive() const;
	const FCesiumDISAircraftCameraConfig& GetConfiguration() const { return Configuration; }
	UTextureRenderTarget2D* GetRenderTarget() const { return RenderTarget; }
	USceneCaptureComponent2D* GetSceneCaptureComponent() const { return SceneCapture; }
	ASceneCapture2D* GetCaptureProxyActor() const { return CaptureProxyActor; }
	const FString& GetStreamerId() const { return StreamerId; }

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

private:
	void UpdateCaptureState();
	void EnsureCaptureResources();
	bool EnsureRenderTarget();
	bool EnsureVideoStreamer();
	void StopVideoStreamer();
	void HandleSubscriberCountChanged(int32 Count);
	void ApplyCaptureSettings();
	void ReleaseCaptureResources(bool bReleaseRenderTarget = true);
	void ReleaseRenderTarget();
	void RegisterCesiumLodCapture();
	void UnregisterCesiumLodCapture();

	FCesiumDISAircraftCameraConfig Configuration;
	FCesiumDISAircraftCameraDemand Demand;
	FString StreamerId;
	bool bCameraEnabled = false;
	bool bReportedMissingAttachment = false;
	bool bReportedMissingCameraManager = false;
	bool bStoppingVideoStreamer = false;
	bool bVideoStreamerStartFailed = false;
	TUniquePtr<FCesiumDISAircraftVideoStreamer> VideoStreamer;

	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> SceneCapture;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;

	UPROPERTY(Transient)
	TObjectPtr<ASceneCapture2D> CaptureProxyActor;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<ACesiumCameraManager>> RegisteredCameraManagers;
};
