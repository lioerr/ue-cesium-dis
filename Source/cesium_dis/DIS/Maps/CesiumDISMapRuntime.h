#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DIS/Maps/CesiumDISMapTypes.h"
#include "DIS/Maps/CesiumDISTmsMetadata.h"
#include "CesiumDISMapRuntime.generated.h"

class ACesium3DTileset;
class UCesiumRasterOverlay;

/** WMTS 影像源运行时参数 */
struct CESIUM_DIS_API FCesiumDISWmtsSpec
{
	FString BaseUrl;
	FString Layer;
	FString Style;
	FString Format;
	FString TileMatrixSetId;
	FString LabelPrefix;
	TArray<FString> ExplicitLabels;
};

/** 从地图配置翻译出的运行时参数 */
struct CESIUM_DIS_API FCesiumDISMapRuntimeSpec
{
	FString TerrainUrl;
	FCesiumDISGeoBounds Coverage;
	TOptional<FCesiumDISTmsMetadata> Tms;
	TOptional<FCesiumDISWmtsSpec> Wmts;
};

/**
 * 从地图配置构建运行时参数。
 * TMS 会解析本地元数据文件，WMTS 直接复制字段。
 * @param Profile 地图配置
 * @param OutSpec 输出运行时参数
 * @param Error 中文错误信息
 * @return 成功返回 true
 */
CESIUM_DIS_API bool MakeRuntimeSpec(const FCesiumDISMapProfile& Profile, FCesiumDISMapRuntimeSpec& OutSpec, FString& Error);

/**
 * 运行时地图 Actor。
 * 动态创建 Cesium 瓦片集和影像叠加层。
 */
UCLASS()
class CESIUM_DIS_API ACesiumDISMapRuntime : public AActor
{
	GENERATED_BODY()

public:
	ACesiumDISMapRuntime();

	/**
	 * 从配置初始化运行时：创建瓦片集和叠加层。
	 * @param Profile 地图配置
	 * @param Error 中文错误信息
	 * @return 成功返回 true
	 */
	bool InitializeFromProfile(const FCesiumDISMapProfile& Profile, FString& Error);

	/** 关闭并释放所有资源（幂等） */
	void Shutdown();

	/** 获取瓦片集 */
	ACesium3DTileset* GetTileset() const { return Tileset; }

protected:
	/** Cesium 瓦片集 */
	UPROPERTY(Transient)
	TObjectPtr<ACesium3DTileset> Tileset;

	/** 影像叠加层 */
	UPROPERTY(Transient)
	TObjectPtr<UCesiumRasterOverlay> Overlay;
};
