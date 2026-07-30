// 包含对应的头文件，该头文件中定义了本cpp文件中实现的结构体和函数
#include "CesiumDISMainMenuTypes.h"

// 包含 JSON 对象相关的头文件，用于序列化和反序列化 JSON 数据
#include "Dom/JsonObject.h"
// 包含平台文件管理器头文件，提供跨平台的文件和目录操作功能
#include "HAL/PlatformFileManager.h"
// 包含平台杂项头文件，提供一些平台相关的辅助功能
#include "HAL/PlatformMisc.h"
// 包含文件辅助头文件，提供文件读写等辅助操作
#include "Misc/FileHelper.h"
// 包含路径处理头文件，提供文件路径操作的工具函数
#include "Misc/Paths.h"
// 包含 JSON 读取器头文件，用于从字符串中读取 JSON 数据
#include "Serialization/JsonReader.h"
// 包含 JSON 序列化器头文件，用于将 JSON 对象序列化到字符串或从字符串反序列化
#include "Serialization/JsonSerializer.h"

// ── FCesiumDISTilesetConfig 序列化辅助函数 ────────────────────────────
// 以下两个静态函数用于在 FCesiumDISTilesetConfig 结构体和 JSON 对象之间进行转换

/**
 * 将 FCesiumDISTilesetConfig 结构体转换为 JSON 对象
 * @param C - 要转换的瓦片集配置结构体（地形或影像的配置）
 * @return 返回包含配置信息的 JSON 对象的共享指针
 */
static TSharedPtr<FJsonObject> TilesetToJson(const FCesiumDISTilesetConfig& C)
{
	// 创建一个新的 JSON 对象，使用智能指针进行内存管理
	TSharedPtr<FJsonObject> Obj = MakeShared<FJsonObject>();
	// 将瓦片集的名称写入 JSON 对象的 "Name" 字段
	Obj->SetStringField(TEXT("Name"), C.Name);
	// 将数据源类型（uint8 枚举）转换为 double 后写入 "Source" 字段
	Obj->SetNumberField(TEXT("Source"), static_cast<double>(C.Source));
	// 将 Ion 资产 ID（int64）格式化为字符串后写入 "IonAssetID" 字段
	Obj->SetStringField(TEXT("IonAssetID"), FString::Printf(TEXT("%lld"), static_cast<int64>(C.IonAssetID)));
	// 将 Ion 访问令牌写入 "IonAccessToken" 字段
	Obj->SetStringField(TEXT("IonAccessToken"), C.IonAccessToken);
	// 将自定义 URL 写入 "Url" 字段（用于非 Ion 数据源）
	Obj->SetStringField(TEXT("Url"), C.Url);
	// 将是否启用的布尔值写入 "bEnabled" 字段
	Obj->SetBoolField(TEXT("bEnabled"), C.bEnabled);
	// 返回构建好的 JSON 对象
	return Obj;
}

/**
 * 将 JSON 对象转换回 FCesiumDISTilesetConfig 结构体
 * @param Obj - 包含配置信息的 JSON 对象
 * @param C - 输出参数，用于接收反序列化后的配置数据
 */
static void JsonToTileset(const TSharedPtr<FJsonObject>& Obj, FCesiumDISTilesetConfig& C)
{
	// 如果传入的 JSON 对象无效，直接返回，不做任何操作
	if (!Obj.IsValid()) return;
	// 从 JSON 的 "Name" 字段读取瓦片集名称
	C.Name = Obj->GetStringField(TEXT("Name"));
	// 从 JSON 的 "Source" 字段读取数值并转换为 uint8 类型赋给数据源类型
	C.Source = static_cast<uint8>(Obj->GetNumberField(TEXT("Source")));
	// 从 JSON 的 "IonAssetID" 字段读取字符串并转换为 int64 类型的资产 ID
	C.IonAssetID = FCString::Atoi64(*Obj->GetStringField(TEXT("IonAssetID")));
	// 从 JSON 的 "IonAccessToken" 字段读取 Ion 访问令牌
	C.IonAccessToken = Obj->GetStringField(TEXT("IonAccessToken"));
	// 从 JSON 的 "Url" 字段读取自定义 URL
	C.Url = Obj->GetStringField(TEXT("Url"));
	// 从 JSON 的 "bEnabled" 字段读取是否启用的布尔值
	C.bEnabled = Obj->GetBoolField(TEXT("bEnabled"));
}

// ── FCesiumDISTerrainImageryConfig 地形与影像配置类的实现 ──────────────

/**
 * 获取配置文件的存储路径
 * @return 返回配置文件的完整路径字符串
 */
FString FCesiumDISTerrainImageryConfig::GetConfigFilePath() const
{
	// 获取项目用户目录，并在其下创建 "CesiumDIS" 子目录
	const FString UserDir = FPaths::ProjectUserDir() / TEXT("CesiumDIS");
	// 确保该目录树存在，如果不存在则自动创建
	FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*UserDir);
	// 返回目录路径拼接上配置文件名 "terrain_imagery.json"
	return UserDir / TEXT("terrain_imagery.json");
}

/**
 * 从 JSON 配置文件中加载地形与影像配置
 * @return 成功加载返回 true，否则返回 false
 */
bool FCesiumDISTerrainImageryConfig::LoadFromFile()
{
	// 获取配置文件的完整路径
	const FString FilePath = GetConfigFilePath();
	// 检查文件是否存在，不存在则返回 false
	if (!FPaths::FileExists(FilePath))
	{
		return false;
	}

	// 用于存储从文件读取的 JSON 字符串内容
	FString JsonStr;
	// 将文件内容读取到 JsonStr 字符串中，失败则返回 false
	if (!FFileHelper::LoadFileToString(JsonStr, *FilePath))
	{
		return false;
	}

	// 声明一个 JSON 对象的共享指针，用于存储反序列化后的根 JSON 对象
	TSharedPtr<FJsonObject> Root;
	// 创建一个 JSON 读取器，用于解析 JsonStr 字符串
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonStr);
	// 尝试反序列化 JSON 字符串到 Root 对象，如果失败或 Root 无效则返回 false
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return false;
	}

	// 从根 JSON 对象的 "Terrain" 字段读取地形配置
	JsonToTileset(Root->GetObjectField(TEXT("Terrain")), Terrain);
	// 从根 JSON 对象的 "Imagery" 字段读取影像配置
	JsonToTileset(Root->GetObjectField(TEXT("Imagery")), Imagery);
	// 从根 JSON 对象的 "GlobalIonAccessToken" 字段读取全局 Ion 访问令牌
	GlobalIonAccessToken = Root->GetStringField(TEXT("GlobalIonAccessToken"));

	// 加载成功，返回 true
	return true;
}

/**
 * 将地形与影像配置保存到 JSON 配置文件
 * @return 成功保存返回 true，否则返回 false
 */
bool FCesiumDISTerrainImageryConfig::SaveToFile() const
{
	// 获取配置文件的完整路径
	const FString FilePath = GetConfigFilePath();

	// 创建一个新的 JSON 根对象
	TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
	// 将地形配置转换为 JSON 对象并写入 "Terrain" 字段
	Root->SetObjectField(TEXT("Terrain"), TilesetToJson(Terrain));
	// 将影像配置转换为 JSON 对象并写入 "Imagery" 字段
	Root->SetObjectField(TEXT("Imagery"), TilesetToJson(Imagery));
	// 将全局 Ion 访问令牌写入 "GlobalIonAccessToken" 字段
	Root->SetStringField(TEXT("GlobalIonAccessToken"), GlobalIonAccessToken);

	// 用于存储序列化后的 JSON 字符串
	FString OutJson;
	// 创建一个 JSON 写入器，将数据写入 OutJson 字符串
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutJson);
	// 将根 JSON 对象序列化为字符串
	FJsonSerializer::Serialize(Root.ToSharedRef(), Writer);

	// 将序列化后的 JSON 字符串写入文件，失败则返回 false
	if (!FFileHelper::SaveStringToFile(OutJson, *FilePath))
	{
		return false;
	}

	// 保存成功，返回 true
	return true;
}

/**
 * 对配置数据进行清理和校验
 * 去除字符串首尾空白，并确保数值在有效范围内
 */
void FCesiumDISTerrainImageryConfig::Sanitize()
{
	// 去除地形配置名称的首尾空白字符
	Terrain.Name.TrimStartAndEndInline();
	// 去除影像配置名称的首尾空白字符
	Imagery.Name.TrimStartAndEndInline();
	// 去除地形配置 URL 的首尾空白字符
	Terrain.Url.TrimStartAndEndInline();
	// 去除影像配置 URL 的首尾空白字符
	Imagery.Url.TrimStartAndEndInline();
	// 去除地形配置 Ion 访问令牌的首尾空白字符
	Terrain.IonAccessToken.TrimStartAndEndInline();
	// 去除影像配置 Ion 访问令牌的首尾空白字符
	Imagery.IonAccessToken.TrimStartAndEndInline();
	// 去除全局 Ion 访问令牌的首尾空白字符
	GlobalIonAccessToken.TrimStartAndEndInline();
	// 将地形数据源类型限制在 0~2 的有效范围内
	Terrain.Source = FMath::Clamp(Terrain.Source, 0, 2);
	// 将影像数据源类型限制在 0~2 的有效范围内
	Imagery.Source = FMath::Clamp(Imagery.Source, 0, 2);
	// 确保地形 Ion 资产 ID 不为负数
	Terrain.IonAssetID = FMath::Max(Terrain.IonAssetID, 0);
	// 确保影像 Ion 资产 ID 不为负数
	Imagery.IonAssetID = FMath::Max(Imagery.IonAssetID, 0);
}

void FCesiumDISMainMenuSettings::AddAircraftCameraSlot()
{
	FCesiumDISAircraftCameraSlotDefinition NewSlot;
	NewSlot.SlotId = FGuid::NewGuid();
	NewSlot.DisplayName = FString::Printf(TEXT("相机 %d"), AircraftCamera.CameraSlots.Num() + 1);
	AircraftCamera.CameraSlots.Add(MoveTemp(NewSlot));
}

bool FCesiumDISMainMenuSettings::RemoveAircraftCameraSlot(int32 Index)
{
	if (!AircraftCamera.CameraSlots.IsValidIndex(Index))
	{
		return false;
	}
	AircraftCamera.CameraSlots.RemoveAt(Index);
	return true;
}

bool FCesiumDISMainMenuSettings::MoveAircraftCameraSlot(int32 FromIndex, int32 ToIndex)
{
	if (FromIndex == ToIndex
		|| !AircraftCamera.CameraSlots.IsValidIndex(FromIndex)
		|| !AircraftCamera.CameraSlots.IsValidIndex(ToIndex))
	{
		return false;
	}
	Swap(AircraftCamera.CameraSlots[FromIndex], AircraftCamera.CameraSlots[ToIndex]);
	return true;
}
