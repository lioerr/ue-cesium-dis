#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CesiumDISStatusTypes.h"
#include "CesiumDISStatusWidget.generated.h"

class ACesiumDISDemoManager;

UCLASS(BlueprintType)
class CESIUM_DIS_API UCesiumDISStatusWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Status")
	void SetDemoManager(ACesiumDISDemoManager* InManager);

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Status")
	FCesiumDISStatusSnapshot GetStatusSnapshot() const;

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Status")
	bool RestartListening();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Status")
	void StopListening();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Status")
	void ClearEntities();

private:
	UPROPERTY(Transient)
	TObjectPtr<ACesiumDISDemoManager> DemoManager;
};
