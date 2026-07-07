#include "CesiumDISPduRouter.h"

#include "PDUProcessor.h"

void UCesiumDISPduRouter::Bind(UPDUProcessor* InProcessor, const FCesiumDISPduFilter& InFilter)
{
	Unbind();
	Processor = InProcessor;
	Filter = InFilter;
	if (!Processor)
	{
		return;
	}

	Processor->OnEntityStatePDUProcessed.AddDynamic(this, &UCesiumDISPduRouter::HandleEntityStatePDU);
	Processor->OnEntityStateUpdatePDUProcessed.AddDynamic(this, &UCesiumDISPduRouter::HandleEntityStateUpdatePDU);
	Processor->OnRemoveEntityPDUProcessed.AddDynamic(this, &UCesiumDISPduRouter::HandleRemoveEntityPDU);
}

void UCesiumDISPduRouter::Unbind()
{
	if (Processor)
	{
		Processor->OnEntityStatePDUProcessed.RemoveDynamic(this, &UCesiumDISPduRouter::HandleEntityStatePDU);
		Processor->OnEntityStateUpdatePDUProcessed.RemoveDynamic(this, &UCesiumDISPduRouter::HandleEntityStateUpdatePDU);
		Processor->OnRemoveEntityPDUProcessed.RemoveDynamic(this, &UCesiumDISPduRouter::HandleRemoveEntityPDU);
	}
	Processor = nullptr;
}

void UCesiumDISPduRouter::HandleEntityStatePDU(FEntityStatePDU Pdu)
{
	if (Filter.Accepts(Pdu))
	{
		OnEntityState.Broadcast(Pdu);
	}
}

void UCesiumDISPduRouter::HandleEntityStateUpdatePDU(FEntityStateUpdatePDU Pdu)
{
	if (Filter.Accepts(Pdu))
	{
		OnEntityStateUpdate.Broadcast(Pdu);
	}
}

void UCesiumDISPduRouter::HandleRemoveEntityPDU(FRemoveEntityPDU Pdu)
{
	OnRemoveEntity.Broadcast(Pdu);
}
