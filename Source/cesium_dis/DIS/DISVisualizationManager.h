#pragma once

// Legacy prototype retained for existing maps. Prefer ACesiumDISDemoManager for new DIS/Cesium demos.

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PDUMasterInclude.h"
#include "DISVisualizationManager.generated.h"

class ADISSmoothEntityActor;
class UPDUProcessor;
class UUDPSubsystem;

UCLASS(BlueprintType)
class CESIUM_DIS_API ADISVisualizationManager : public AActor
{
	GENERATED_BODY()

public:
	ADISVisualizationManager();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DIS")
	int32 UDPPort = 3001;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DIS")
	float EntityTimeoutSeconds = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DIS")
	TSubclassOf<ADISSmoothEntityActor> EntityActorClass;

	UFUNCTION(BlueprintPure, Category = "DIS")
	int32 GetTrackedEntityCount() const { return EntityActors.Num(); }

private:
	UFUNCTION()
	void HandleEntityStatePdu(FEntityStatePDU Pdu);

	void RemoveStaleEntities();

	UPROPERTY(Transient)
	UPDUProcessor* PduProcessor = nullptr;

	UPROPERTY(Transient)
	UUDPSubsystem* UdpSubsystem = nullptr;

	int32 ReceiveSocketID = INDEX_NONE;
	TMap<FEntityID, ADISSmoothEntityActor*> EntityActors;
	TMap<FEntityID, float> LastUpdateTimes;
};
