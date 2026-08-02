#include "CesiumDISMapRuntime.h"
#include "Cesium3DTileset.h"
#include "CesiumRasterOverlay.h"
#include "CesiumTileMapServiceRasterOverlay.h"
#include "CesiumWebMapTileServiceRasterOverlay.h"
#include "CesiumGeoreference.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"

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

	// 设置瓦片集来源为 URL（默认为 CesiumIon）
	Tileset->SetTilesetSource(ETilesetSource::FromUrl);

	// 设置地形 URL
	UE_LOG(LogTemp, Log, TEXT("[CesiumDIS] 地形 URL: %s"), *Spec.TerrainUrl);
	Tileset->SetUrl(Spec.TerrainUrl);

	// 创建影像叠加层
	if (Spec.Tms.IsSet())
	{
		const FCesiumDISTmsMetadata& Tms = Spec.Tms.GetValue();

		UCesiumTileMapServiceRasterOverlay* TmsOverlay = NewObject<UCesiumTileMapServiceRasterOverlay>(Tileset);
		if (TmsOverlay)
		{
			TmsOverlay->Url = Tms.ServiceBaseUrl;
			UE_LOG(LogTemp, Log, TEXT("[CesiumDIS] TMS 叠加层 URL: %s, MaxLevel=%d"), *Tms.ServiceBaseUrl, Tms.MaximumLevel);
			// 显式指定缩放级别，避免自动检测读取 tilemapresource.xml 失败
			TmsOverlay->bSpecifyZoomLevels = true;
			TmsOverlay->MinimumLevel = 0;
			TmsOverlay->MaximumLevel = Tms.MaximumLevel;
			TmsOverlay->RegisterComponent();
			TmsOverlay->Activate(true);
			Overlay = TmsOverlay;
			UE_LOG(LogTemp, Log, TEXT("[CesiumDIS] TMS 叠加层已创建并激活"));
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
			WmtsOverlay->Activate(true);
			Overlay = WmtsOverlay;
		}
	}

	// SetUrl 已触发加载，不再额外调用 RefreshTileset 避免竞态

	return true;
}

FVector2D ACesiumDISMapRuntime::GetWarmupSampleLongitudeLatitude(
	const FCesiumDISGeoBounds& Bounds,
	int32 SampleIndex,
	int32 TotalSamples)
{
	const int32 GridSize = FMath::Max(1, FMath::CeilToInt(FMath::Sqrt(static_cast<float>(TotalSamples))));
	const int32 ClampedIndex = FMath::Clamp(SampleIndex, 0, FMath::Max(0, TotalSamples - 1));
	const int32 Column = ClampedIndex % GridSize;
	const int32 Row = ClampedIndex / GridSize;
	const double FractionX = GridSize > 1 ? static_cast<double>(Column) / (GridSize - 1) : 0.5;
	const double FractionY = GridSize > 1 ? static_cast<double>(Row) / (GridSize - 1) : 0.5;
	return FVector2D(
		FMath::Lerp(Bounds.West, Bounds.East, FractionX),
		FMath::Lerp(Bounds.South, Bounds.North, FractionY));
}

FVector ACesiumDISMapRuntime::GetInitialViewLongitudeLatitudeHeight(const FCesiumDISGeoBounds& Bounds)
{
	return FVector(
		(Bounds.West + Bounds.East) * 0.5,
		(Bounds.South + Bounds.North) * 0.5,
		10000.0);
}

bool ACesiumDISMapRuntime::ConfigureWarmup(
	const FCesiumDISMapRuntimeSpec& Spec,
	const FCesiumDISMapWarmupSettings& Settings,
	FString& Error)
{
	if (!Tileset)
	{
		Error = TEXT("Cesium tileset is not initialized");
		return false;
	}

	WarmupCoverage = Spec.Coverage;
	Tileset->SetMaximumScreenSpaceError(Settings.TargetScreenSpaceError);
	Tileset->PreloadAncestors = true;
	Tileset->PreloadSiblings = true;
	Tileset->MaximumSimultaneousTileLoads = Settings.MaxConcurrentLoads;
	if (Overlay)
	{
		Overlay->SetMaximumSimultaneousTileLoads(Settings.MaxConcurrentLoads);
		Overlay->SetSubTileCacheBytes(Settings.OverlayCacheBytes);
		Overlay->Activate(true);
	}

	if (!WarmupRenderTarget)
	{
		WarmupRenderTarget = NewObject<UTextureRenderTarget2D>(this);
		WarmupRenderTarget->InitAutoFormat(64, 64);
		WarmupRenderTarget->UpdateResourceImmediate(true);
	}
	if (!WarmupCapture)
	{
		WarmupCapture = NewObject<USceneCaptureComponent2D>(this);
		WarmupCapture->TextureTarget = WarmupRenderTarget;
		WarmupCapture->bCaptureEveryFrame = false;
		WarmupCapture->bCaptureOnMovement = false;
		WarmupCapture->RegisterComponent();
	}
	LastWarmupLoadProgress = Tileset->GetLoadProgress();
	return true;
}

void ACesiumDISMapRuntime::CaptureWarmupSample(int32 SampleIndex, int32 TotalSamples)
{
	if (!WarmupCapture || !GetWorld())
	{
		return;
	}

	ACesiumGeoreference* Georeference = ACesiumGeoreference::GetDefaultGeoreference(GetWorld());
	if (!Georeference)
	{
		return;
	}
	const FVector2D LongitudeLatitude = GetWarmupSampleLongitudeLatitude(WarmupCoverage, SampleIndex, TotalSamples);
	const FVector Target = Georeference->TransformLongitudeLatitudeHeightPositionToUnreal(FVector(LongitudeLatitude.X, LongitudeLatitude.Y, 0.0));
	const FVector Camera = Georeference->TransformLongitudeLatitudeHeightPositionToUnreal(FVector(LongitudeLatitude.X, LongitudeLatitude.Y, 10000.0));
	WarmupCapture->SetWorldLocation(Camera);
	WarmupCapture->SetWorldRotation((Target - Camera).Rotation());
	WarmupCapture->CaptureScene();
}

bool ACesiumDISMapRuntime::ConsumeWarmupActivity()
{
	const float Progress = Tileset ? Tileset->GetLoadProgress() : 0.0f;
	const bool bChanged = !FMath::IsNearlyEqual(Progress, LastWarmupLoadProgress);
	LastWarmupLoadProgress = Progress;
	return bChanged;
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
	if (IsValid(WarmupCapture))
	{
		WarmupCapture->DestroyComponent();
		WarmupCapture = nullptr;
	}
	WarmupRenderTarget = nullptr;

	if (IsValid(Tileset))
	{
		Tileset->Destroy();
		Tileset = nullptr;
	}
}
