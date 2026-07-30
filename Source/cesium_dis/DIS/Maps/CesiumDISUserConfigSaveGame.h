#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"
#include "DIS/Maps/CesiumDISMapTypes.h"
#include "CesiumDISVisualProfile.h"
#include "CesiumDISUserConfigSaveGame.generated.h"

/** 可持久化的主菜单设置（与 FCesiumDISMainMenuSettings 字段对应，使用 SaveGame 标记） */
USTRUCT()
struct CESIUM_DIS_API FCesiumDISPersistedMenuSettings
{
	GENERATED_BODY()

	UPROPERTY(SaveGame) FString ListenAddress = TEXT("0.0.0.0");
	UPROPERTY(SaveGame) int32 UDPPort = 3001;
	UPROPERTY(SaveGame) int32 ExerciseID = 1;
	UPROPERTY(SaveGame) float EntityTimeoutSeconds = 30.f;
	UPROPERTY(SaveGame) float OrbitSensitivity = 1.f;
	UPROPERTY(SaveGame) float ZoomSensitivity = 500.f;
	UPROPERTY(SaveGame) bool bShowIcons = true;
	UPROPERTY(SaveGame) float IconDistanceThresholdMeters = 1000.f;
	UPROPERTY(SaveGame) ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;
	UPROPERTY(SaveGame) FCesiumDISAircraftCameraGlobalSettings AircraftCamera;
};

/**
 * 用户配置 SaveGame。
 * 所有运行时可编辑的配置都存储在此对象中。
 */
UCLASS()
class CESIUM_DIS_API UCesiumDISUserConfigSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** 当前架构版本号 */
	UPROPERTY(SaveGame) int32 SchemaVersion = 1;

	/** 主菜单设置 */
	UPROPERTY(SaveGame) FCesiumDISPersistedMenuSettings Menu;

	/** 有序地图配置列表 */
	UPROPERTY(SaveGame) TArray<FCesiumDISMapProfile> Maps;

	/** 默认地图 ID */
	UPROPERTY(SaveGame) FGuid DefaultMapId;

	/** SaveGame 槽位名称 */
	static const FString& GetSlotName()
	{
		static FString SlotName = TEXT("CesiumDISUserConfig");
		return SlotName;
	}
};
