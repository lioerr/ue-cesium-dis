#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "CesiumDISMainMenuTypes.h"

class SEditableText;

DECLARE_DELEGATE_OneParam(FOnCesiumDISMainMenuConfirm, const FCesiumDISMainMenuSettings&);

class SCesiumDISMainMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCesiumDISMainMenu) {}
		SLATE_ARGUMENT(FCesiumDISMainMenuSettings, InitialSettings)
		SLATE_ARGUMENT(bool, bHasEnteredSimulation)
		SLATE_EVENT(FOnCesiumDISMainMenuConfirm, OnConfirm)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetHasEnteredSimulation(bool bEntered);
	void SetWarningText(const FString& InWarning);
	FCesiumDISMainMenuSettings GetSettings() const { return Settings; }

private:
	TSharedRef<SWidget> BuildCategoryBar();
	TSharedRef<SWidget> BuildNetworkList();
	TSharedRef<SWidget> BuildCameraList();
	TSharedRef<SWidget> BuildVisualList();
	TSharedRef<SWidget> BuildAircraftCameraList();
	TSharedRef<SWidget> BuildSettingsRow(const FText& Label, TSharedRef<SWidget> Right);
	TSharedRef<SWidget> BuildEditableValue(TSharedPtr<SEditableText>& OutBox, const FString& Initial);
	FReply OnCategoryClicked(ECesiumDISMainMenuCategory Cat);
	FReply OnToggleIcons();
	FReply OnCycleMovement();
	FReply OnConfirmClicked();
	FText GetConfirmText() const;
	FText GetWarningText() const;
	EVisibility GetListVisibility(ECesiumDISMainMenuCategory Cat) const;
	EVisibility GetWarningVisibility() const;

	FCesiumDISMainMenuSettings Settings;
	bool bHasEnteredSimulation = false;
	ECesiumDISMainMenuCategory ActiveCategory = ECesiumDISMainMenuCategory::Network;
	FOnCesiumDISMainMenuConfirm OnConfirm;
	FString WarningText;

	TSharedPtr<SEditableText> ListenAddressEdit;
	TSharedPtr<SEditableText> UDPPortEdit;
	TSharedPtr<SEditableText> ExerciseIDEdit;
	TSharedPtr<SEditableText> TimeoutEdit;
	TSharedPtr<SEditableText> OrbitEdit;
	TSharedPtr<SEditableText> ZoomEdit;
	TSharedPtr<SEditableText> IconDistanceEdit;
	TSharedPtr<SEditableText> AircraftLocationXEdit;
	TSharedPtr<SEditableText> AircraftLocationYEdit;
	TSharedPtr<SEditableText> AircraftLocationZEdit;
	TSharedPtr<SEditableText> AircraftPitchEdit;
	TSharedPtr<SEditableText> AircraftYawEdit;
	TSharedPtr<SEditableText> AircraftRollEdit;
	TSharedPtr<SEditableText> AircraftWidthEdit;
	TSharedPtr<SEditableText> AircraftHeightEdit;
	TSharedPtr<SEditableText> AircraftFrameRateEdit;
	TSharedPtr<SEditableText> AircraftFovEdit;
	TSharedPtr<SEditableText> AircraftBitrateEdit;
	TSharedPtr<SEditableText> AircraftMaxActiveEdit;
	TSharedPtr<SEditableText> AircraftMaxSubscribersEdit;
	TSharedPtr<SEditableText> AircraftSignallingAddressEdit;
	TSharedPtr<SEditableText> AircraftSignallingPortEdit;
};
