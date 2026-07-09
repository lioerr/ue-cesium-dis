#pragma once

#include "CoreMinimal.h"
#include "CesiumDISEntityVisualSettings.h"

struct FCesiumDISEntityCatalog
{
	static TArray<FCesiumDISEntityTypeVisualMapping> MakeDefaultMappings();
};
