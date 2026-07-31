#pragma once

#include "CoreMinimal.h"
#include "DIS/Maps/CesiumDISMapTypes.h"
#include "Widgets/SCompoundWidget.h"
#include "CesiumDISMainMenuTypes.h"

class SEditableText;
class FCesiumDISMapConfigRepository;

DECLARE_DELEGATE_OneParam(FOnCesiumDISMainMenuConfirm, const FCesiumDISMainMenuSettings&);

class SCesiumDISMainMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCesiumDISMainMenu) {}
		SLATE_ARGUMENT(FCesiumDISMainMenuSettings, InitialSettings)
		SLATE_ARGUMENT(bool, bHasEnteredSimulation)
		SLATE_ARGUMENT(TSharedPtr<FCesiumDISMapConfigRepository>, Repository)
		SLATE_EVENT(FOnCesiumDISMainMenuConfirm, OnConfirm)
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetHasEnteredSimulation(bool bEntered);
	void SetWarningText(const FString& InWarning);
	FCesiumDISMainMenuSettings GetSettings() const { return PendingSettings; }
	static bool ShouldShowSimulationAction(bool bHasSimulationHandler);

	bool AddMapProfile(FCesiumDISMapProfile Profile, FString& OutError);
	bool UpdateMapProfile(const FCesiumDISMapProfile& Profile, FString& OutError);
	bool RemoveMapProfile(const FGuid& MapId, FString& OutError);
	bool MoveMapProfile(int32 FromIndex, int32 ToIndex, FString& OutError);
	bool SetMapEnabled(const FGuid& MapId, bool bEnabled, FString& OutError);
	bool SetDefaultMapProfile(const FGuid& MapId, FString& OutError);

private:
	TSharedRef<SWidget> BuildCategoryBar();
	TSharedRef<SWidget> BuildNetworkList();
	TSharedRef<SWidget> BuildCameraList();
	TSharedRef<SWidget> BuildVisualList();
	TSharedRef<SWidget> BuildAircraftCameraSlotList();
	TSharedRef<SWidget> BuildMapsList();
	TSharedRef<SWidget> BuildSettingsRow(const FText& Label, TSharedRef<SWidget> Right);
	TSharedRef<SWidget> BuildEditableValue(TSharedPtr<SEditableText>& OutBox, const FString& Initial);
	FReply OnCategoryClicked(ECesiumDISMainMenuCategory Cat);
	FReply OnToggleIcons();
	FReply OnCycleMovement();
	FReply OnConfirmClicked();
	FReply OnAddMapClicked();
	FReply OnSavePendingMapClicked(int32 PendingIndex);
	FReply OnRemoveMapClicked(int32 PendingIndex);
	FReply OnMoveMapClicked(int32 PendingIndex, int32 Direction);
	FReply OnToggleMapEnabledClicked(int32 PendingIndex);
	FReply OnSetDefaultMapClicked(int32 PendingIndex);
	FText GetConfirmText() const;
	EVisibility GetSimulationActionVisibility() const;
	FText GetWarningText() const;
	EVisibility GetListVisibility(ECesiumDISMainMenuCategory Cat) const;
	EVisibility GetWarningVisibility() const;
	void RebuildAircraftCameraSlotList();
	void RebuildMapsList();
	void RefreshPendingMaps();
	bool PersistMaps(FString& OutError) const;

	FCesiumDISMainMenuSettings PendingSettings;
	bool bHasEnteredSimulation = false;
	ECesiumDISMainMenuCategory ActiveCategory = ECesiumDISMainMenuCategory::Network;
	FOnCesiumDISMainMenuConfirm OnConfirm;
	FSimpleDelegate OnClose;
	FString WarningText;
	TSharedPtr<SVerticalBox> AircraftCameraListContainer;
	TSharedPtr<SVerticalBox> MapsListContainer;
	TSharedPtr<FCesiumDISMapConfigRepository> Repository;
	TArray<FCesiumDISMapProfile> PendingMaps;
	TSharedPtr<SEditableText> ListenAddressEdit;
	TSharedPtr<SEditableText> UDPPortEdit;
	TSharedPtr<SEditableText> ExerciseIDEdit;
	TSharedPtr<SEditableText> TimeoutEdit;
	TSharedPtr<SEditableText> OrbitEdit;
	TSharedPtr<SEditableText> ZoomEdit;
	TSharedPtr<SEditableText> IconDistanceEdit;
	TSharedPtr<SEditableText> AircraftMaxActiveEdit;
	TSharedPtr<SEditableText> AircraftMaxSubscribersEdit;
	TSharedPtr<SEditableText> AircraftSignallingAddressEdit;
	TSharedPtr<SEditableText> AircraftSignallingPortEdit;
};
