#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CesiumDISEntityHudData.h"
#include "CesiumDISStatusTypes.h"
#include "CesiumDISVisualProfile.h"
#include "PDUMasterInclude.h"
#include "CesiumDISDemoManager.generated.h"

class ACesiumDISEntityActor;
class UCesiumDISCameraRigComponent;
class UCesiumDISNetworkSubsystem;
class UCesiumDISPduRouter;
class UDISClassEnumMappings;
class UPDUProcessor;
class SEditableTextBox;
class SWidget;

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISDemoManager : public AActor
{
	GENERATED_BODY()

public:
	ACesiumDISDemoManager();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	bool StartListening();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	void StopListening();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	void ClearEntities();

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Demo")
	FCesiumDISStatusSnapshot GetStatusSnapshot() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Network")
	FString ListenAddress = TEXT("0.0.0.0");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Network", meta = (ClampMin = "1024", ClampMax = "65535"))
	int32 UDPPort = 3001;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Network")
	bool bStartListeningOnBeginPlay = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|DIS", meta = (ClampMin = "0", ClampMax = "255"))
	int32 ExerciseID = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Entity", meta = (ClampMin = "1.0"))
	float EntityTimeoutSeconds = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Entity")
	TSubclassOf<ACesiumDISEntityActor> EntityActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TArray<FCesiumDISVisualProfile> VisualProfiles;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<UDISClassEnumMappings> DISClassEnumMappings;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|UI")
	bool bShowStatusPanel = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|UI")
	bool bShowOptionsPanelOnBeginPlay = true;

private:
	UFUNCTION()
	void HandleEntityStatePDU(FEntityStatePDU Pdu);

	UFUNCTION()
	void HandleEntityStateUpdatePDU(FEntityStateUpdatePDU Pdu);

	UFUNCTION()
	void HandleRemoveEntityPDU(FRemoveEntityPDU Pdu);

	ACesiumDISEntityActor* FindOrSpawnEntity(const FEntityStatePDU& Pdu);
	FCesiumDISVisualProfile ResolveVisualProfile(const FEntityStatePDU& Pdu) const;
	void RemoveStaleEntities();
	void SetWarning(const FString& Warning);
	void CreateOptionsPanel();
	void DestroyOptionsPanel();
	void CreateStatusPanel();
	void DestroyStatusPanel();
	void CreateEntitiesPanel();
	void DestroyEntitiesPanel();
	void EnableUiInputMode();
	void RestoreGameInputMode();
	void BindKeyboardShortcuts();
	void HandleFreeViewShortcut();
	void HandleNextDirectViewShortcut();
	void HandleToggleOptionsShortcut();
	void HandleLocalOrbitShortcut();
	void AutoRestoreFreeViewIfNeeded(const FEntityID& RemovedEntityID);
	TArray<FCesiumDISEntityHudData> GetEntityHudData() const;
	FCesiumDISEntityHudData GetSelectedEntityHudData() const;
	FString ResolveMappedClassName(const FEntityType& EntityType) const;
	FText MakeEntitiesPanelText() const;
	FText MakeSelectedEntityPanelText() const;
	FReply HandleStartCaptureClicked();
	FReply HandleStopCaptureClicked();
	FReply HandleRestartCaptureClicked();
	FReply HandleClearEntitiesClicked();
	FReply HandleSelectNextEntityClicked();
	FReply HandleLockSelectedEntityClicked();
	FReply HandleFreeViewClicked();
	FReply HandleFocusSelectedEntityClicked();
	FReply HandleCycleMovementModeClicked();
	FReply HandleOpenOptionsClicked();
	FReply HandleHideOptionsClicked();
	void ApplyOptionsPanelValues();

	UPROPERTY(Transient)
	TObjectPtr<UPDUProcessor> PduProcessor = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCesiumDISNetworkSubsystem> NetworkSubsystem = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCesiumDISPduRouter> PduRouter = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Cesium DIS|Camera")
	TObjectPtr<UCesiumDISCameraRigComponent> CameraRig = nullptr;

	UPROPERTY(Transient)
	TMap<FEntityID, TObjectPtr<ACesiumDISEntityActor>> EntityActors;

	TMap<FEntityID, float> LastUpdateTimes;
	TMap<FEntityID, FEntityStatePDU> LastEntityStatePdus;
	TSharedPtr<SWidget> OptionsPanelWidget;
	TSharedPtr<SWidget> StatusPanelWidget;
	TSharedPtr<SWidget> EntitiesPanelWidget;
	TSharedPtr<SWidget> SelectedEntityPanelWidget;
	TSharedPtr<SEditableTextBox> ListenAddressTextBox;
	TSharedPtr<SEditableTextBox> UDPPortTextBox;
	TSharedPtr<SEditableTextBox> ExerciseIDTextBox;
	TSharedPtr<SEditableTextBox> EntityTimeoutTextBox;
	TSharedPtr<SEditableTextBox> OrbitSensitivityTextBox;
	TSharedPtr<SEditableTextBox> ZoomSensitivityTextBox;
	float CurrentOrbitSensitivity = 1.0f;
	float CurrentZoomSensitivity = 500.0f;
	float LastPduWorldTime = -1.0f;
	FString LastWarning;
	FEntityID SelectedEntityID;
	bool bHasSelectedEntity = false;
};
