#pragma once

#include "CoreMinimal.h"
#include "DIS/Maps/CesiumDISMapTypes.h"
#include "CesiumDISTmsMetadata.generated.h"

/**
 * 从本地 tilemapresource.xml 解析出的 TMS 元数据。
 * 仅支持本地文件路径，不做任何网络请求。
 */
USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISTmsMetadata
{
	GENERATED_BODY()

	/** 地图标题 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TMS Metadata")
	FString Title;

	/** TMS 服务基础 URL（file:/// 形式的父目录） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TMS Metadata")
	FString ServiceBaseUrl;

	/** 瓦片图片 MIME 类型 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TMS Metadata")
	FString MimeType;

	/** 地理覆盖范围 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TMS Metadata")
	FCesiumDISGeoBounds Coverage;

	/** 瓦片宽度（像素） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TMS Metadata")
	int32 TileWidth = 0;

	/** 瓦片高度（像素） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TMS Metadata")
	int32 TileHeight = 0;

	/** 最大缩放级别 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TMS Metadata")
	int32 MaximumLevel = INDEX_NONE;
};

/**
 * 从本地 tilemapresource.xml 文件解析 TMS 元数据。
 * 仅接受本地文件路径，拒绝 http/https URL。
 *
 * @param Path 本地文件路径
 * @param Out 解析结果
 * @param Error 中文错误信息
 * @return 成功返回 true
 */
CESIUM_DIS_API bool ParseTmsMetadataFile(const FString& Path, FCesiumDISTmsMetadata& Out, FString& Error);
