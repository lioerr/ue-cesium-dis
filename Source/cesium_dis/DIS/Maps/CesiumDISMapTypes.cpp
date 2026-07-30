#include "CesiumDISMapTypes.h"

void FCesiumDISMapWarmupSettings::Sanitize()
{
	TargetScreenSpaceError = FMath::Max(TargetScreenSpaceError, 0.1);
	GridDensity = FMath::Clamp(GridDensity, 1, 16);
	MaximumSamples = FMath::Clamp(MaximumSamples, 1, 256);
	SettleSeconds = FMath::Clamp(SettleSeconds, 0.1f, 60.0f);
	TimeoutSeconds = FMath::Clamp(TimeoutSeconds, 10.0f, 600.0f);
	MaxConcurrentLoads = FMath::Clamp(MaxConcurrentLoads, 1, 200);
	OverlayCacheBytes = FMath::Max(OverlayCacheBytes, static_cast<int64>(1024 * 1024));
}

bool FCesiumDISGeoBounds::IsValid(FString& OutError) const
{
	if (West < -180.0 || West > 180.0 || East < -180.0 || East > 180.0)
	{
		OutError = TEXT("经度超出范围：必须在 -180 到 180 之间");
		return false;
	}
	if (South < -90.0 || South > 90.0 || North < -90.0 || North > 90.0)
	{
		OutError = TEXT("纬度超出范围：必须在 -90 到 90 之间");
		return false;
	}
	if (West >= East)
	{
		OutError = TEXT("经度范围无效：西边界必须小于东边界");
		return false;
	}
	if (South >= North)
	{
		OutError = TEXT("纬度范围无效：南边界必须小于北边界");
		return false;
	}
	OutError.Reset();
	return true;
}

bool FCesiumDISMapProfile::Validate(FString& OutError) const
{
	if (DisplayName.TrimStartAndEnd().IsEmpty())
	{
		OutError = TEXT("地图名称不能为空");
		return false;
	}

	if (TerrainLayerJson.TrimStartAndEnd().IsEmpty())
	{
		OutError = TEXT("地形 layer.json 路径不能为空");
		return false;
	}

	if (ImagerySource == ECesiumDISMapImagerySource::Tms)
	{
		if (TmsMetadataPath.TrimStartAndEnd().IsEmpty())
		{
			OutError = TEXT("TMS 元数据文件路径不能为空");
			return false;
		}
	}
	else // Wmts
	{
		if (WmtsBaseUrl.TrimStartAndEnd().IsEmpty())
		{
			OutError = TEXT("WMTS BaseUrl 不能为空");
			return false;
		}
		if (WmtsLayer.TrimStartAndEnd().IsEmpty())
		{
			OutError = TEXT("WMTS 图层标识不能为空");
			return false;
		}
		if (WmtsFormat.TrimStartAndEnd().IsEmpty())
		{
			OutError = TEXT("WMTS 输出格式不能为空");
			return false;
		}
		if (WmtsTileMatrixSetId.TrimStartAndEnd().IsEmpty())
		{
			OutError = TEXT("WMTS 瓦片矩阵集标识不能为空");
			return false;
		}
	}

	if (bUseCoverageOverride)
	{
		if (!Coverage.IsValid(OutError))
		{
			return false;
		}
	}

	OutError.Reset();
	return true;
}

void FCesiumDISMapProfile::Sanitize()
{
	DisplayName.TrimStartAndEndInline();
	TerrainLayerJson.TrimStartAndEndInline();
	TmsMetadataPath.TrimStartAndEndInline();
	WmtsBaseUrl.TrimStartAndEndInline();
	WmtsLayer.TrimStartAndEndInline();
	WmtsStyle.TrimStartAndEndInline();
	WmtsFormat.TrimStartAndEndInline();
	WmtsTileMatrixSetId.TrimStartAndEndInline();

	if (!Id.IsValid())
	{
		Id = FGuid::NewGuid();
	}

	Warmup.Sanitize();
}
