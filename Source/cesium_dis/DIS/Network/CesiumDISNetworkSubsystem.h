#pragma once

#include "CoreMinimal.h"
#include "CesiumDISNetworkTypes.h"
#include "CesiumDISSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CesiumDISNetworkSubsystem.generated.h"

class UUDPSubsystem;

UCLASS()
class CESIUM_DIS_API UCesiumDISNetworkSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Network")
	bool StartReceive(const FCesiumDISReceiveSettings& Settings);

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Network")
	void StopReceive();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Network")
	bool RestartReceive(const FCesiumDISReceiveSettings& Settings);

	const FCesiumDISReceiveSocketStatus& GetReceiveStatus() const { return ReceiveStatus; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UUDPSubsystem> UdpSubsystem = nullptr;

	FCesiumDISReceiveSocketStatus ReceiveStatus;
};
