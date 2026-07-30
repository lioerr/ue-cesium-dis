#pragma once

#include "CoreMinimal.h"
#include "CesiumDISMapTypes.generated.h"

/** 地图影像数据源类型 */
UENUM(BlueprintType)
enum class ECesiumDISMapImagerySource : uint8
{
	Tms  UMETA(DisplayName = "TMS"),
	Wmts UMETA(DisplayName = "WMTS")
};

/** 相机预热参数 */
USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISMapWarmupSettings
{
	GENERATED_BODY()

	/** 目标屏幕空间误差，越小精度越高 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Warmup")
	double TargetScreenSpaceError = 2.0;

	/** 采样网格密度（每条边上的采样点数） */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Warmup", meta = (ClampMin = "1", ClampMax = "16"))
	int32 GridDensity = 3;

	/** 最大采样视图总数 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Warmup", meta = (ClampMin = "1", ClampMax = "256"))
	int32 MaximumSamples = 64;

	/** 瓦片活动无变化后的稳定等待秒数 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Warmup", meta = (ClampMin = "0.1", ClampMax = "60.0"))
	float SettleSeconds = 1.0f;

	/** 预热超时秒数 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Warmup", meta = (ClampMin = "10.0", ClampMax = "600.0"))
	float TimeoutSeconds = 120.0f;

	/** 最大并发瓦片加载数 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Warmup", meta = (ClampMin = "1", ClampMax = "200"))
	int32 MaxConcurrentLoads = 20;

	/** 影像叠加层缓存字节数 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Warmup", meta = (ClampMin = "1048576"))
	int64 OverlayCacheBytes = 64 * 1024 * 1024;

	/** 对参数进行钳制和清理 */
	void Sanitize();
};

/** 地理边界矩形 */
USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISGeoBounds
{
	GENERATED_BODY()

	/** 西边界经度（-180 ~ 180） */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Geo Bounds", meta = (ClampMin = "-180.0", ClampMax = "180.0"))
	double West = 0.0;

	/** 南边界纬度（-90 ~ 90） */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Geo Bounds", meta = (ClampMin = "-90.0", ClampMax = "90.0"))
	double South = 0.0;

	/** 东边界经度（-180 ~ 180） */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Geo Bounds", meta = (ClampMin = "-180.0", ClampMax = "180.0"))
	double East = 0.0;

	/** 北边界纬度（-90 ~ 90） */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Geo Bounds", meta = (ClampMin = "-90.0", ClampMax = "90.0"))
	double North = 0.0;

	/**
	 * 验证边界是否有效
	 * @param OutError 输出中文错误信息（有效时为空）
	 * @return 有效返回 true
	 */
	bool IsValid(FString& OutError) const;
};

/** 单个地图配置文件 */
USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISMapProfile
{
	GENERATED_BODY()

	/** 唯一标识符 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	FGuid Id;

	/** 地图显示名称 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	FString DisplayName;

	/** 本地量化网格地形 layer.json 的 URL 或文件路径 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	FString TerrainLayerJson;

	/** 是否启用此地图 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	bool bEnabled = true;

	/** 影像数据源类型 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	ECesiumDISMapImagerySource ImagerySource = ECesiumDISMapImagerySource::Tms;

	/** TMS 元数据文件路径（tilemapresource.xml） */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	FString TmsMetadataPath;

	/** WMTS 基础 URL */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	FString WmtsBaseUrl;

	/** WMTS 图层标识 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	FString WmtsLayer;

	/** WMTS 样式标识 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	FString WmtsStyle;

	/** WMTS 输出格式（如 image/jpeg） */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	FString WmtsFormat;

	/** WMTS 瓦片矩阵集标识 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	FString WmtsTileMatrixSetId;

	/** 地理覆盖范围 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	FCesiumDISGeoBounds Coverage;

	/** 是否使用手动覆盖范围而非 TMS 派生的范围 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	bool bUseCoverageOverride = false;

	/** 相机预热参数 */
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadWrite, Category = "Map Profile")
	FCesiumDISMapWarmupSettings Warmup;

	/**
	 * 验证配置文件是否有效
	 * @param OutError 输出中文错误信息（有效时为空）
	 * @return 有效返回 true
	 */
	bool Validate(FString& OutError) const;

	/** 清理和规范化字段（去空白、补 GUID、钳制数值） */
	void Sanitize();
};
