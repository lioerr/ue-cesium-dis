#pragma once

#include "CoreMinimal.h"
#include "PDUMasterInclude.h"
#include "UObject/Object.h"
#include "CesiumDISPduRouter.generated.h"

class UPDUProcessor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCesiumDISEntityStatePduEvent, FEntityStatePDU, Pdu);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCesiumDISEntityStateUpdatePduEvent, FEntityStateUpdatePDU, Pdu);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCesiumDISRemoveEntityPduEvent, FRemoveEntityPDU, Pdu);

USTRUCT(BlueprintType)
struct FCesiumDISPduFilter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|PDU", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 ExerciseID = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|PDU")
	bool bFilterSiteID = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|PDU", meta = (ClampMin = "0", ClampMax = "65535"))
	int32 SiteID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|PDU")
	bool bFilterApplicationID = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|PDU", meta = (ClampMin = "0", ClampMax = "65535"))
	int32 ApplicationID = 0;

	bool Accepts(const FEntityStatePDU& Pdu) const
	{
		return Pdu.ExerciseID == ExerciseID
			&& (!bFilterSiteID || Pdu.EntityID.Site == SiteID)
			&& (!bFilterApplicationID || Pdu.EntityID.Application == ApplicationID);
	}

	bool Accepts(const FEntityStateUpdatePDU& Pdu) const
	{
		return Pdu.ExerciseID == ExerciseID
			&& (!bFilterSiteID || Pdu.EntityID.Site == SiteID)
			&& (!bFilterApplicationID || Pdu.EntityID.Application == ApplicationID);
	}

	static FEntityID GetRemoveEntityKey(const FRemoveEntityPDU& Pdu)
	{
		return Pdu.ReceivingEntityID;
	}
};

UCLASS()
class CESIUM_DIS_API UCesiumDISPduRouter : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Cesium DIS|PDU")
	FCesiumDISEntityStatePduEvent OnEntityState;

	UPROPERTY(BlueprintAssignable, Category = "Cesium DIS|PDU")
	FCesiumDISEntityStateUpdatePduEvent OnEntityStateUpdate;

	UPROPERTY(BlueprintAssignable, Category = "Cesium DIS|PDU")
	FCesiumDISRemoveEntityPduEvent OnRemoveEntity;

	void Bind(UPDUProcessor* InProcessor, const FCesiumDISPduFilter& InFilter);
	void Unbind();
	void SetFilter(const FCesiumDISPduFilter& InFilter) { Filter = InFilter; }

private:
	UFUNCTION()
	void HandleEntityStatePDU(FEntityStatePDU Pdu);

	UFUNCTION()
	void HandleEntityStateUpdatePDU(FEntityStateUpdatePDU Pdu);

	UFUNCTION()
	void HandleRemoveEntityPDU(FRemoveEntityPDU Pdu);

	UPROPERTY(Transient)
	TObjectPtr<UPDUProcessor> Processor = nullptr;

	FCesiumDISPduFilter Filter;
};
