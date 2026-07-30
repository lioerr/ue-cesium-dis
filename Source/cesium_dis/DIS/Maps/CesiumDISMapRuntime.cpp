#include "CesiumDISMapRuntime.h"
#include "Cesium3DTileset.h"
#include "CesiumRasterOverlay.h"
#include "CesiumTileMapServiceRasterOverlay.h"
#include "CesiumWebMapTileServiceRasterOverlay.h"

bool MakeRuntimeSpec(const FCesiumDISMapProfile& Profile, FCesiumDISMapRuntimeSpec& OutSpec, FString& Error)
{
	Error.Reset();
	OutSpec = FCesiumDISMapRuntimeSpec();

	// 验证配置
	FCesiumDISMapProfile Sanitized = Profile;
	Sanitized.Sanitize();
	if (!Sanitized.Validate(Error))
	{
		return false;
	}

	// 地形 URL
	OutSpec.TerrainUrl = Sanitized.TerrainLayerJson;

	if (Sanitized.ImagerySource == ECesiumDISMapImagerySource::Tms)
	{
		// 解析 TMS 元数据
		FCesiumDISTmsMetadata Tms;
		if (!ParseTmsMetadataFile(Sanitized.TmsMetadataPath, Tms, Error))
		{
			return false;
		}

		OutSpec.Tms = Tms;

		// 设置覆盖范围（TMS 派生的，除非有手动覆盖）
		if (Sanitized.bUseCoverageOverride)
		{
			OutSpec.Coverage = Sanitized.Coverage;
		}
		else
		{
			OutSpec.Coverage = Tms.Coverage;
		}
	}
	else // Wmts
	{
		FCesiumDISWmtsSpec Wmts;
		Wmts.BaseUrl = Sanitized.WmtsBaseUrl;
		Wmts.Layer = Sanitized.WmtsLayer;
		Wmts.Style = Sanitized.WmtsStyle;
		Wmts.Format = Sanitized.WmtsFormat;
		Wmts.TileMatrixSetId = Sanitized.WmtsTileMatrixSetId;

		OutSpec.Wmts = Wmts;

		// WMTS 需要手动输入覆盖范围
		if (Sanitized.bUseCoverageOverride)
		{
			OutSpec.Coverage = Sanitized.Coverage;
		}
		else
		{
			Error = TEXT("WMTS 地图必须配置手动覆盖范围");
			return false;
		}
	}

	return true;
}

ACesiumDISMapRuntime::ACesiumDISMapRuntime()
{
	PrimaryActorTick.bCanEverTick = false;
}

bool ACesiumDISMapRuntime::InitializeFromProfile(const FCesiumDISMapProfile& Profile, FString& Error)
{
	Error.Reset();

	// 先关闭已有资源
	Shutdown();

	// 构建运行时参数
	FCesiumDISMapRuntimeSpec Spec;
	if (!MakeRuntimeSpec(Profile, Spec, Error))
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		Error = TEXT("无法获取 World");
		return false;
	}

	// 创建 Cesium 瓦片集
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	Tileset = World->SpawnActor<ACesium3DTileset>(ACesium3DTileset::StaticClass(), GetActorLocation(), GetActorRotation(), SpawnParams);
	if (!Tileset)
	{
		Error = TEXT("无法创建 Cesium 瓦片集");
		return false;
	}

	// 设置地形 URL
	Tileset->SetUrl(Spec.TerrainUrl);

	// 创建影像叠加层
	if (Spec.Tms.IsSet())
	{
		const FCesiumDISTmsMetadata& Tms = Spec.Tms.GetValue();

		UCesiumTileMapServiceRasterOverlay* TmsOverlay = NewObject<UCesiumTileMapServiceRasterOverlay>(Tileset);
		if (TmsOverlay)
		{
			TmsOverlay->Url = Tms.ServiceBaseUrl;
			TmsOverlay->bSpecifyZoomLevels = false; // 自动检测缩放级别
			TmsOverlay->RegisterComponent();
			TmsOverlay->AddToTileset();
			Overlay = TmsOverlay;
		}
	}
	else if (Spec.Wmts.IsSet())
	{
		const FCesiumDISWmtsSpec& Wmts = Spec.Wmts.GetValue();

		UCesiumWebMapTileServiceRasterOverlay* WmtsOverlay = NewObject<UCesiumWebMapTileServiceRasterOverlay>(Tileset);
		if (WmtsOverlay)
		{
			WmtsOverlay->BaseUrl = Wmts.BaseUrl;
			WmtsOverlay->Layer = Wmts.Layer;
			WmtsOverlay->Style = Wmts.Style;
			WmtsOverlay->Format = Wmts.Format;
			WmtsOverlay->TileMatrixSetID = Wmts.TileMatrixSetId;
			if (!Wmts.LabelPrefix.IsEmpty())
			{
				WmtsOverlay->TileMatrixSetLabelPrefix = Wmts.LabelPrefix;
			}
			WmtsOverlay->RegisterComponent();
			WmtsOverlay->AddToTileset();
			Overlay = WmtsOverlay;
		}
	}

	// 刷新瓦片集
	Tileset->RefreshTileset();

	return true;
}

void ACesiumDISMapRuntime::Shutdown()
{
	// 先移除叠加层
	if (IsValid(Overlay))
	{
		Overlay->RemoveFromTileset();
		Overlay->Deactivate();
		Overlay->DestroyComponent();
		Overlay = nullptr;
	}

	// 再销毁瓦片集
	if (IsValid(Tileset))
	{
		Tileset->Destroy();
		Tileset = nullptr;
	}
}
