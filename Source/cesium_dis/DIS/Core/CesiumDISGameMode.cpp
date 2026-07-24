#include "CesiumDISGameMode.h"

#include "GameFramework/Pawn.h"
#include "UObject/ConstructorHelpers.h"

ACesiumDISGameMode::ACesiumDISGameMode()
{
	// Match DISForUnrealExample: use Cesium DynamicPawn (Blueprint), not bare GlobeAwareDefaultPawn.
	// DynamicPawn disables blocking collision and scales movement speed by height above terrain,
	// so the camera can fly arbitrarily close to the ground.
	static ConstructorHelpers::FClassFinder<APawn> DynamicPawnFinder(
		TEXT("/CesiumForUnreal/DynamicPawn.DynamicPawn_C"));

	if (DynamicPawnFinder.Succeeded())
	{
		DefaultPawnClass = DynamicPawnFinder.Class;
	}
}
