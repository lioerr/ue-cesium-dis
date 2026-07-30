#include "CesiumDISMapConfigRepository.h"
#include "Kismet/GameplayStatics.h"
#include "DIS/Core/CesiumDISSettings.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializerMacros.h"

FCesiumDISMapConfigRepository::FCesiumDISMapConfigRepository()
{
	SaveGame = NewObject<UCesiumDISUserConfigSaveGame>(GetTransientPackage());
	InitFromDefaults();
}

FCesiumDISMapConfigRepository::~FCesiumDISMapConfigRepository()
{
}

bool FCesiumDISMapConfigRepository::Load(FString& Error)
{
	Error.Reset();

	// 尝试从槽位加载
	const FString& SlotName = UCesiumDISUserConfigSaveGame::GetSlotName();
	constexpr int32 UserIndex = 0;

	if (UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex))
	{
		USaveGame* Loaded = UGameplayStatics::LoadGameFromSlot(SlotName, UserIndex);
		UCesiumDISUserConfigSaveGame* TypedSave = Cast<UCesiumDISUserConfigSaveGame>(Loaded);
		if (!TypedSave)
		{
			Error = TEXT("存档文件存在但类型不正确");
			return false;
		}

		if (TypedSave->SchemaVersion > CurrentSchemaVersion)
		{
			Error = FString::Printf(TEXT("存档架构版本 %d 高于当前支持版本 %d，已中止加载以保护数据"),
				TypedSave->SchemaVersion, CurrentSchemaVersion);
			return false;
		}

		SaveGame = TypedSave;
		return true;
	}

	// 不存在存档：从默认值创建并迁移旧 JSON
	InitFromDefaults();
	TryMigrateLegacyJson();

	// 保存新创建的存档
	if (!Save(Error))
	{
		return false;
	}

	return true;
}

bool FCesiumDISMapConfigRepository::Save(FString& Error) const
{
	Error.Reset();

	if (!SaveGame)
	{
		Error = TEXT("内部 SaveGame 为空");
		return false;
	}

	const FString& SlotName = UCesiumDISUserConfigSaveGame::GetSlotName();
	constexpr int32 UserIndex = 0;

	if (!UGameplayStatics::SaveGameToSlot(SaveGame, SlotName, UserIndex))
	{
		Error = TEXT("保存到存档槽位失败");
		return false;
	}

	return true;
}

bool FCesiumDISMapConfigRepository::AddMap(FCesiumDISMapProfile Profile, FString& Error)
{
	Error.Reset();

	if (!SaveGame)
	{
		Error = TEXT("内部 SaveGame 为空");
		return false;
	}

	Profile.Sanitize();

	if (FindMapIndex(Profile.Id) != INDEX_NONE)
	{
		Error = TEXT("地图 ID 已存在，不能重复添加");
		return false;
	}

	if (!Profile.Validate(Error))
	{
		return false;
	}

	SaveGame->Maps.Add(MoveTemp(Profile));

	// 如果是第一个地图，自动设为默认
	if (SaveGame->Maps.Num() == 1 && !SaveGame->DefaultMapId.IsValid())
	{
		SaveGame->DefaultMapId = SaveGame->Maps[0].Id;
	}

	return true;
}

bool FCesiumDISMapConfigRepository::UpdateMap(const FCesiumDISMapProfile& Profile, FString& Error)
{
	Error.Reset();

	const int32 Index = FindMapIndex(Profile.Id);
	if (Index == INDEX_NONE)
	{
		Error = TEXT("未找到要更新的地图 ID");
		return false;
	}

	FCesiumDISMapProfile Temp = Profile;
	Temp.Sanitize();

	if (!Temp.Validate(Error))
	{
		return false;
	}

	SaveGame->Maps[Index] = MoveTemp(Temp);
	return true;
}

bool FCesiumDISMapConfigRepository::RemoveMap(const FGuid& Id, FString& Error)
{
	Error.Reset();

	const int32 Index = FindMapIndex(Id);
	if (Index == INDEX_NONE)
	{
		Error = TEXT("未找到要删除的地图 ID");
		return false;
	}

	SaveGame->Maps.RemoveAt(Index);

	// 如果删除的是默认地图，选择第一个启用的地图
	if (SaveGame->DefaultMapId == Id)
	{
		SaveGame->DefaultMapId = FGuid();
		for (const FCesiumDISMapProfile& Map : SaveGame->Maps)
		{
			if (Map.bEnabled)
			{
				SaveGame->DefaultMapId = Map.Id;
				break;
			}
		}
	}

	return true;
}

bool FCesiumDISMapConfigRepository::MoveMap(int32 FromIndex, int32 ToIndex)
{
	if (!SaveGame)
	{
		return false;
	}

	if (FromIndex == ToIndex
		|| !SaveGame->Maps.IsValidIndex(FromIndex)
		|| !SaveGame->Maps.IsValidIndex(ToIndex))
	{
		return false;
	}

	SaveGame->Maps.Swap(FromIndex, ToIndex);
	return true;
}

bool FCesiumDISMapConfigRepository::SetDefaultMap(const FGuid& Id, FString& Error)
{
	Error.Reset();

	const int32 Index = FindMapIndex(Id);
	if (Index == INDEX_NONE)
	{
		Error = TEXT("未找到要设为默认的地图 ID");
		return false;
	}

	if (!SaveGame->Maps[Index].bEnabled)
	{
		Error = TEXT("不能将未启用的地图设为默认");
		return false;
	}

	SaveGame->DefaultMapId = Id;
	return true;
}

const TArray<FCesiumDISMapProfile>& FCesiumDISMapConfigRepository::GetMaps() const
{
	static const TArray<FCesiumDISMapProfile> Empty;
	return SaveGame ? SaveGame->Maps : Empty;
}

FGuid FCesiumDISMapConfigRepository::GetDefaultMapId() const
{
	return SaveGame ? SaveGame->DefaultMapId : FGuid();
}

FCesiumDISPersistedMenuSettings& FCesiumDISMapConfigRepository::GetMutableMenuSettings()
{
	static FCesiumDISPersistedMenuSettings Dummy;
	return SaveGame ? SaveGame->Menu : Dummy;
}

const FCesiumDISPersistedMenuSettings& FCesiumDISMapConfigRepository::GetMenuSettings() const
{
	static const FCesiumDISPersistedMenuSettings Dummy;
	return SaveGame ? SaveGame->Menu : Dummy;
}

void FCesiumDISMapConfigRepository::InitFromDefaults()
{
	if (!SaveGame)
	{
		return;
	}

	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	if (!Settings)
	{
		return;
	}

	FCesiumDISPersistedMenuSettings& M = SaveGame->Menu;
	M.ListenAddress = Settings->Receive.ReceiveAddress;
	M.UDPPort = Settings->Receive.ReceivePort;
	M.ExerciseID = Settings->Receive.ExerciseID;
	M.EntityTimeoutSeconds = Settings->EntityTimeoutSeconds;
	M.OrbitSensitivity = Settings->Camera.OrbitRotationSensitivity;
	M.ZoomSensitivity = Settings->Camera.ZoomSensitivity;
	M.bShowIcons = Settings->Visualization.bShowIcons;
	M.IconDistanceThresholdMeters = Settings->Visualization.IconDistanceThresholdMeters;
	M.MovementMode = Settings->MovementMode;
	M.AircraftCamera = Settings->AircraftCamera;

	SaveGame->SchemaVersion = CurrentSchemaVersion;
}

void FCesiumDISMapConfigRepository::TryMigrateLegacyJson()
{
	if (!SaveGame)
	{
		return;
	}

	const FString LegacyPath = FPaths::ProjectUserDir() / TEXT("CesiumDIS") / TEXT("terrain_imagery.json");
	if (!FPaths::FileExists(LegacyPath))
	{
		return;
	}

	FString JsonStr;
	if (!FFileHelper::LoadFileToString(JsonStr, *LegacyPath))
	{
		return;
	}

	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonStr);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return;
	}

	const TSharedPtr<FJsonObject> TerrainObj = Root->GetObjectField(TEXT("Terrain"));
	const TSharedPtr<FJsonObject> ImageryObj = Root->GetObjectField(TEXT("Imagery"));

	if (!TerrainObj.IsValid() || !ImageryObj.IsValid())
	{
		return;
	}

	// 从旧配置构建地图配置
	FCesiumDISMapProfile Profile;
	Profile.DisplayName = TerrainObj->GetStringField(TEXT("Name"));
	if (Profile.DisplayName.IsEmpty())
	{
		Profile.DisplayName = TEXT("迁移的地图");
	}

	Profile.TerrainLayerJson = TerrainObj->GetStringField(TEXT("Url"));
	Profile.ImagerySource = ECesiumDISMapImagerySource::Tms;
	Profile.TmsMetadataPath = ImageryObj->GetStringField(TEXT("Url"));
	Profile.bEnabled = true;

	Profile.Sanitize();

	FString Error;
	if (Profile.Validate(Error))
	{
		SaveGame->Maps.Add(MoveTemp(Profile));
		SaveGame->DefaultMapId = SaveGame->Maps[0].Id;
	}

	// 保留旧文件，不删除
}

int32 FCesiumDISMapConfigRepository::FindMapIndex(const FGuid& Id) const
{
	if (!SaveGame)
	{
		return INDEX_NONE;
	}

	for (int32 i = 0; i < SaveGame->Maps.Num(); ++i)
	{
		if (SaveGame->Maps[i].Id == Id)
		{
			return i;
		}
	}
	return INDEX_NONE;
}
