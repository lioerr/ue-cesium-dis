#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CesiumDISEntityHudData.h"
#include "CesiumDISMainMenuTypes.h"
#include "CesiumDISStatusTypes.h"
#include "CesiumDISVisualProfile.h"
#include "PDUMasterInclude.h"
#include "Widgets/Views/STableViewBase.h"
#include "CesiumDISDemoManager.generated.h"

class ACesiumDISEntityActor;
class UCesiumDISAircraftCameraService;
class UCesiumDISCameraRigComponent;
class UCesiumDISNetworkSubsystem;
class ADISGameManager;
class UDISClassEnumMappings;
class UPDUProcessor;
class SWidget;
class SCesiumDISMainMenu;
class ITableRow;
class STableViewBase;

template <typename ItemType> class SListView;

struct FEntityListItemData
{
	FEntityID EntityID;
	FString Marking;
	FString DisIdText;
	float SpeedMps = 0.0f;
	FString MovementModeText;
	float SecondsSinceUpdate = 0.0f;
	FString MappedClassName;
	bool bIsSelected = false;

	uint8 ForceIDRaw = 0;
	FString ForceText;
	FString EntityTypeText;
};

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISDemoManager : public AActor
{
	GENERATED_BODY()

public:
	ACesiumDISDemoManager();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Demo", meta = (WorldContext = "WorldContextObject"))
	static ACesiumDISDemoManager* Get(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	bool StartListening();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	void StopListening();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	void ClearEntities();

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Demo")
	FCesiumDISStatusSnapshot GetStatusSnapshot() const;

	void RegisterEntity(FEntityID ID, ACesiumDISEntityActor* Actor);
	void UnregisterEntity(FEntityID ID);
	void NotifyPduReceived();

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
	TSoftObjectPtr<UDISClassEnumMappings> DISClassEnumMappings;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|UI")
	bool bShowStatusPanel = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|UI")
	bool bShowMainMenuOnBeginPlay = true;

private:
	void SetWarning(const FString& Warning);
	void ShowMainMenu();
	void HideMainMenu();
	void HandleMainMenuConfirm(const FCesiumDISMainMenuSettings& InSettings);
	void HandleToggleMainMenu();
	void EnsureCombatHudCreated();
	FCesiumDISMainMenuSettings MakeMainMenuSettings() const;
	void CreateStatusPanel();
	void DestroyStatusPanel();
	void CreateEntitiesPanel();
	void DestroyEntitiesPanel();
	void EnableUiInputMode();
	void RestoreGameInputMode();
	void ApplyGameAndUIInputMode();
	void BindKeyboardShortcuts();
	void HandleFreeViewShortcut();
	void HandleNextDirectViewShortcut();
	void HandleFocusShortcut();
	FCesiumDISEntityHudData GetSelectedEntityHudData() const;
	FString ResolveMappedClassName(const FEntityType& EntityType) const;
	void ApplyMovementModeToEntities();
	FReply HandleSelectNextEntityClicked();
	FReply HandleFreeViewClicked();
	FReply HandleFocusSelectedEntityClicked();
	FReply HandleDeselectEntityClicked();
	FReply HandleStopListeningClicked();
	FReply HandleClearEntitiesClicked();
	void ApplySensitivityValues();
	void ApplyVisualizationSettingsToEntities();

	UPROPERTY(Transient)
	TObjectPtr<UPDUProcessor> PduProcessor = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCesiumDISNetworkSubsystem> NetworkSubsystem = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<ADISGameManager> DISGameManager = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Cesium DIS|Camera")
	TObjectPtr<UCesiumDISCameraRigComponent> CameraRig = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCesiumDISAircraftCameraService> AircraftCameraService = nullptr;

	UPROPERTY(Transient)
	TMap<FEntityID, TObjectPtr<ACesiumDISEntityActor>> EntityActors;

	TSharedPtr<SCesiumDISMainMenu> MainMenuWidget;
	TSharedPtr<SWidget> StatusPanelWidget;
	TSharedPtr<SWidget> EntitiesPanelWidget;
	TSharedPtr<SWidget> SelectedEntityPanelWidget;

	TArray<TSharedPtr<FEntityListItemData>> EntityListItems;
	TSharedPtr<SListView<TSharedPtr<FEntityListItemData>>> EntityListViewWidget;
	TSet<FString> LastEntityKeySet;

	TSharedRef<ITableRow> HandleGenerateEntityListRow(
		TSharedPtr<FEntityListItemData> Item,
		const TSharedRef<STableViewBase>& OwnerTable);
	void HandleEntityListSelectionChanged(TSharedPtr<FEntityListItemData> NewSelection, ESelectInfo::Type SelectInfo);
	void HandleEntityListDoubleClicked(TSharedPtr<FEntityListItemData> Item);
	void RefreshEntityListItems();

	void ShowSelectedEntityPanel();
	void HideSelectedEntityPanel();
	void ClearAircraftCameraPreview();
	void RequestAircraftCameraPreview(const FEntityID& EntityID);

	/** Turn off Cesium tileset physics meshes (coarse LODs block free flight). */
	void DisableTilesetPhysicsMeshes();

	/** Make the possessed DynamicPawn ignore world collision and use manual speed. */
	void ConfigureFreeFlightPawn(APawn* Pawn);

	/** Apply WASDQE by teleporting the pawn with no collision sweep. */
	void ApplyManualFreeFlightMovement(float DeltaTime);

	/** Query Cesium terrain height at the pawn lon/lat (async, accurate). */
	void RequestTerrainHeightSample(APawn* Pawn);

	/** Push the pawn up if it is below the last sampled terrain height. */
	void ClampPawnAboveTerrain(APawn* Pawn);

	bool bPawnCollisionAdjusted = false;
	bool bTilesetPhysicsDisabled = false;
	float TilesetPhysicsRetrySeconds = 0.0f;
	float FreeFlightSpeed = 500000.0f;
	float TerrainSampleRetrySeconds = 0.0f;
	float CachedTerrainHeightMeters = 0.0f;
	bool bHasCachedTerrainHeight = false;
	bool bTerrainSamplePending = false;
	/** Minimum camera height above sampled terrain, in meters. */
	float MinTerrainClearanceMeters = 5.0f;

	bool bShowIcons = true;
	float IconDistanceThresholdMeters = 1000.0f;

	float CurrentOrbitSensitivity = 1.0f;
	float CurrentZoomSensitivity = 500.0f;
	float LastPduWorldTime = -1.0f;
	FString LastWarning;
	FEntityID SelectedEntityID;
	bool bHasSelectedEntity = false;
	FEntityID PreviewAircraftEntityID;
	bool bHasPreviewAircraftCamera = false;
	bool bHasEnteredSimulation = false;
};
