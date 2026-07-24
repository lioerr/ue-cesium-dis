#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCameraTypes.h"
#include "GameFramework/Actor.h"
#include "CesiumDISEntityHudData.h"
#include "CesiumDISVisualProfile.h"
#include "PDUMasterInclude.h"
#include "DISInterface.h"
#include "DISReceiveComponent.h"
#include "CesiumDISEntityActor.generated.h"

class UCesiumGlobeAnchorComponent;
class UCesiumDISTrailComponent;
class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UWidgetComponent;
class UCesiumDISEntityLabelWidget;
class UCesiumDISEntityIconWidget;

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISEntityActor : public AActor, public IDISInterface
{
	GENERATED_BODY()

public:
	ACesiumDISEntityActor();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu);

	// === IDISInterface 实现 ===
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL DIS")
	UDISReceiveComponent* GetActorDISReceiveComponent();
	virtual UDISReceiveComponent* GetActorDISReceiveComponent_Implementation() override
	{ return GrDISReceiveComponent; }

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GRILL DIS")
	UDISSendComponent* GetActorDISSendComponent();
	virtual UDISSendComponent* GetActorDISSendComponent_Implementation() override
	{ return nullptr; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	FEntityID GetEntityID() const { return EntityID; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	FString GetEntityMarking() const { return Marking; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	bool IsUsingFallbackVisual() const { return bUsingFallbackVisual; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	UDISReceiveComponent* GetGrDISReceiveComponent() const { return GrDISReceiveComponent; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	const FEntityStatePDU& GetMostRecentEntityStatePdu() const;

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	EForceID GetForceID() const { return ForceID; }

	void SetSelected(bool bSelected);

	FCesiumDISEntityHudData GetHudData(float CurrentWorldTime) const;
	void ApplyCameraViewMode(ECesiumDISEntityViewMode ViewMode);
	void SetVisualizationOptions(
		bool bInShowLabels,
		bool bInShowTrails,
		int32 MaxTrailPoints,
		bool bInShowIcons = true,
		float InIconDistanceThresholdMeters = 1000.0f);
	void AddCameraOrbitInput(float YawDelta, float PitchDelta);
	void AddCameraZoomInput(float ZoomDelta);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement", meta = (ClampMin = "0.0"))
	float MaxSingleUpdateMeters = 50000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera")
	float CameraOrbitYawDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera")
	float CameraOrbitPitchDegrees = -18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera")
	float CameraOrbitDistance = 1600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "0.1"))
	float OrbitRotationSensitivity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "0.1"))
	float ZoomSensitivity = 500.0f;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWidgetComponent> LabelWidgetComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWidgetComponent> IconWidgetComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCesiumGlobeAnchorComponent> GlobeAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UDISReceiveComponent> GrDISReceiveComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCesiumDISTrailComponent> TrailComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SelectionIndicator;

	// === Virtual interface for subclasses ===
	virtual void ApplyVisualProfile();
	virtual void TickEffects(float DeltaTime) {}

	// === Promoted from private for subclass access ===
	FEntityID EntityID;
	FString Marking;
	EForceID ForceID = EForceID::Other;
	FCesiumDISVisualProfile VisualProfile;
	bool bUsingFallbackVisual = false;
	bool bShowTrails = false;

private:
	// === GRILL event callbacks ===
	UFUNCTION()
	void HandleDeadReckoningUpdate(FEntityStatePDU DeadReckonedPdu);

	UFUNCTION()
	void HandleReceivedEntityState(FEntityStatePDU Pdu);

	UFUNCTION()
	void HandleReceivedRemoveEntity(FRemoveEntityPDU Pdu);

	void ApplyStateToCesium(const FEntityStatePDU& Pdu, bool bAllowJumpReset);
	bool ShouldRejectJump(const FVector& NewEcefLocation) const;
	void MarkAppliedEcef(const FVector& EcefLocation) { LastAppliedEcef = EcefLocation; bHasAppliedState = true; }
	void UpdateFollowCameraTransform(float DeltaTime);
	void UpdateLabel();
	void UpdateDistantVisuals();
	void ApplyMeshIconVisibility(bool bShowModel);
	void RefreshIconWidget();
	void EnsureHudWidgetsReady();

	/** Tracks the current camera view mode to decide Relative vs World rotation in UpdateFollowCameraTransform. */
	ECesiumDISEntityViewMode CurrentCameraViewMode = ECesiumDISEntityViewMode::FreeFlying;

	/** Whether labels should be visible (controlled by settings). */
	bool bShowLabels = true;

	bool bShowIcons = true;
	float IconDistanceThresholdMeters = 1000.0f;
	bool bShowingDistantIcon = false;
	bool bUsesSkeletalVisual = false;
	float DistantVisualsRetrySeconds = 0.0f;

	/** Target values for smooth camera orbit interpolation. */
	float TargetOrbitYawDegrees = 0.0f;
	float TargetOrbitPitchDegrees = -18.0f;
	float TargetCameraDistance = 1600.0f;

	/** Jump detection state (moved from deleted UCesiumDISReceiveComponent). */
	FVector LastAppliedEcef = FVector::ZeroVector;
	bool bHasAppliedState = false;

	/** Whether InitializeFromEntityState has been called (first PDU only). */
	bool bHasInitialized = false;

	/** World time when the last EntityState PDU was received (for HUD display). */
	float LastEntityStateWorldTime = -1.0f;
};
