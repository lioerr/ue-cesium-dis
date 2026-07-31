// 包含对应的头文件
#include "CesiumDISGameMode.h"
#include "CesiumDISStartupCoordinator.h"

// 包含 Pawn 基类头文件，用于查找和设置默认 Pawn 类
#include "GameFramework/Pawn.h"
// 包含构造函数辅助工具头文件，用于在构造函数中通过路径查找资源
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"

// 构造函数：设置游戏模式的默认 Pawn 类
ACesiumDISGameMode::ACesiumDISGameMode()
{
	// 参考 DISForUnrealExample 示例项目：使用 Cesium 的 DynamicPawn（蓝图类），而不是基础的 GlobeAwareDefaultPawn
	// DynamicPawn 禁用了阻挡碰撞，并根据离地高度缩放移动速度
	// 因此相机可以任意贴近地面飞行
	// 通过路径 "/CesiumForUnreal/DynamicPawn.DynamicPawn_C" 查找 DynamicPawn 蓝图类
	static ConstructorHelpers::FClassFinder<APawn> DynamicPawnFinder(
		TEXT("/CesiumForUnreal/DynamicPawn.DynamicPawn_C"));

	// 如果成功找到 DynamicPawn 蓝图类
	if (DynamicPawnFinder.Succeeded())
	{
		// 将默认 Pawn 类设置为 DynamicPawn，玩家进入游戏时会使用此 Pawn
		DefaultPawnClass = DynamicPawnFinder.Class;
	}
}

void ACesiumDISGameMode::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World || !RequiresStartupCoordinator(World->GetMapName()))
	{
		return;
	}

	for (TActorIterator<ACesiumDISStartupCoordinator> It(World); It; ++It)
	{
		return;
	}

	World->SpawnActor<ACesiumDISStartupCoordinator>(ACesiumDISStartupCoordinator::StaticClass());
}

bool ACesiumDISGameMode::RequiresStartupCoordinator(const FString& LevelName)
{
	return LevelName.Contains(TEXT("MapSelection"))
		|| LevelName.Contains(TEXT("CameraMode"))
		|| LevelName.Contains(TEXT("Main"));
}
