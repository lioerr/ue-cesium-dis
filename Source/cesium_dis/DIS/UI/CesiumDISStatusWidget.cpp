#include "CesiumDISStatusWidget.h"

#include "CesiumDISDemoManager.h"

void UCesiumDISStatusWidget::SetDemoManager(ACesiumDISDemoManager* InManager)
{
	DemoManager = InManager;
}

FCesiumDISStatusSnapshot UCesiumDISStatusWidget::GetStatusSnapshot() const
{
	return DemoManager ? DemoManager->GetStatusSnapshot() : FCesiumDISStatusSnapshot();
}

bool UCesiumDISStatusWidget::RestartListening()
{
	if (!DemoManager)
	{
		return false;
	}

	DemoManager->StopListening();
	return DemoManager->StartListening();
}

void UCesiumDISStatusWidget::StopListening()
{
	if (DemoManager)
	{
		DemoManager->StopListening();
	}
}

void UCesiumDISStatusWidget::ClearEntities()
{
	if (DemoManager)
	{
		DemoManager->ClearEntities();
	}
}
