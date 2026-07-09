#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCameraTypes.h"
#include "GameFramework/Actor.h"
#include "CesiumDISEntityHudData.h"
#include "CesiumDISVisualProfile.h"
#include "PDUMasterInclude.h"
#include "CesiumDISEntityActor.generated.h"

class UCesiumGlobeAnchorComponent;
class UCesiumDISReceiveComponent;
class UCesiumDISTrailComponent;
class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UWidgetComponent;
class UCesiumDISEntityLabelWidget;

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISEntityActor : public AActor
{
	GENERATED_BODY()

public:
	ACesiumDISEntityActor();
	virtual void Tick(float DeltaTime) override;

	virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode);
	void HandleEntityStatePDU(const FEntityStatePDU& Pdu);
	void HandleEntityStateUpdatePDU(const FEntityStateUpdatePDU& Pdu);

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	FEntityID GetEntityID() const { return EntityID; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	FString GetEntityMarking() const { return Marking; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	bool IsUsingFallbackVisual() const { return bUsingFallbackVisual; }

	void SetSelected(bool bSelected);

	FCesiumDISEntityHudData GetHudData(float CurrentWorldTime, float LastUpdateWorldTime) const;
	void ApplyCameraViewMode(ECesiumDISEntityViewMode ViewMode);
	void SetVisualizationOptions(bool bInShowLabels, bool bInShowIcons, bool bInShowTrails, int32 MaxTrailPoints);
	void AddCameraOrbitInput(float YawDelta, float PitchDelta);
	void AddCameraZoomInput(float ZoomDelta);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement", meta = (ClampMin = "0.0"))
	float MaxSingleUpdateMeters = 50000.0f;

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

	float TargetOrbitYawDegrees = 0.0f;
	float TargetOrbitPitchDegrees = -18.0f;
	float TargetCameraDistance = 1600.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWidgetComponent> LabelWidgetComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCesiumGlobeAnchorComponent> GlobeAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCesiumDISReceiveComponent> ReceiveComponent;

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
	void ApplyStateToCesium(const FEntityStatePDU& Pdu, bool bAllowJumpReset);
	void UpdateFollowCameraTransform(float DeltaTime);
	void UpdateLabel();
	FColor GetForceColor() const;

	/** Tracks the current camera view mode to decide Relative vs World rotation in UpdateFollowCameraTransform. */
	ECesiumDISEntityViewMode CurrentCameraViewMode = ECesiumDISEntityViewMode::FreeFlying;

	/** Whether labels should be visible (controlled by settings). */
	bool bShowLabels = true;

	/** Smoothed ECEF position for DeadReckoningSmoothed mode to prevent stuttering. */
	FVector SmoothedEcefLocation = FVector::ZeroVector;
	bool bHasSmoothedLocation = false;
};
