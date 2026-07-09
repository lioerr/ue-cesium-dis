#include "CesiumDISGameMode.h"

#include "GameFramework/Pawn.h"
#include "UObject/ConstructorHelpers.h"

ACesiumDISGameMode::ACesiumDISGameMode()
{
	// Use Cesium's GlobeAwareDefaultPawn as the default pawn for free-flying camera.
	// This pawn supports globe-aware WASD movement, mouse look, and scroll-wheel speed adjustment.
	static ConstructorHelpers::FClassFinder<APawn> GlobeAwarePawnFinder(
		TEXT("/Script/CesiumRuntime.GlobeAwareDefaultPawn"));

	if (GlobeAwarePawnFinder.Succeeded())
	{
		DefaultPawnClass = GlobeAwarePawnFinder.Class;
	}
}
