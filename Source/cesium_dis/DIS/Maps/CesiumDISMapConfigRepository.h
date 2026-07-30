#pragma once

#include "CoreMinimal.h"
#include "DIS/Maps/CesiumDISMapTypes.h"
#include "DIS/Maps/CesiumDISUserConfigSaveGame.h"

class UCesiumDISUserConfigSaveGame;

/**
 * 用户配置仓库。
 * 管理 SaveGame 的加载、保存、迁移和地图配置的增删改查。
 * 仅在游戏线程使用。
 */
class CESIUM_DIS_API FCesiumDISMapConfigRepository
{
public:
	FCesiumDISMapConfigRepository();
	~FCesiumDISMapConfigRepository();

	/** 从 SaveGame 槽位加载，若不存在则从默认值创建并迁移旧 JSON */
	bool Load(FString& Error);

	/** 保存到 SaveGame 槽位 */
	bool Save(FString& Error) const;

	/** 添加地图配置（自动清理和补 GUID） */
	bool AddMap(FCesiumDISMapProfile Profile, FString& Error);

	/** 更新已有地图配置 */
	bool UpdateMap(const FCesiumDISMapProfile& Profile, FString& Error);

	/** 删除地图配置；若删除的是默认地图，则选择第一个启用的地图 */
	bool RemoveMap(const FGuid& Id, FString& Error);

	/** 交换两个地图的位置 */
	bool MoveMap(int32 FromIndex, int32 ToIndex);

	/** 设置默认地图 ID */
	bool SetDefaultMap(const FGuid& Id, FString& Error);

	/** 获取地图列表（只读） */
	const TArray<FCesiumDISMapProfile>& GetMaps() const;

	/** 获取默认地图 ID */
	FGuid GetDefaultMapId() const;

	/** 获取可修改的主菜单设置引用 */
	FCesiumDISPersistedMenuSettings& GetMutableMenuSettings();

	/** 获取只读的主菜单设置 */
	const FCesiumDISPersistedMenuSettings& GetMenuSettings() const;

	/** 获取内部 SaveGame 对象（用于测试或直接操作） */
	UCesiumDISUserConfigSaveGame* GetSaveGame() const { return SaveGame; }

	/** 设置内部 SaveGame 对象（用于测试注入） */
	void SetSaveGame(UCesiumDISUserConfigSaveGame* InSaveGame) { SaveGame = InSaveGame; }

private:
	/** 从 UCesiumDISSettings 初始化默认值 */
	void InitFromDefaults();

	/** 从旧 terrain_imagery.json 迁移一个地图 */
	void TryMigrateLegacyJson();

	/** 查找地图索引 */
	int32 FindMapIndex(const FGuid& Id) const;

	/** 当前支持的架构版本 */
	static constexpr int32 CurrentSchemaVersion = 1;

	TObjectPtr<UCesiumDISUserConfigSaveGame> SaveGame = nullptr;
};
