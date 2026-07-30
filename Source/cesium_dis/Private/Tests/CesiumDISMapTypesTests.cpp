#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "DIS/Maps/CesiumDISMapTypes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMapProfileValidationTest,
	"cesium_dis.Maps.Profile.Validation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMapProfileValidationTest::RunTest(const FString& Parameters)
{
	FString Error;

	// 1. 空名称失败
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TEXT("D:/tms/tilemapresource.xml");
		TestFalse(TEXT("空地图名称应验证失败"), P.Validate(Error));
		TestTrue(TEXT("应有中文错误信息"), Error.Contains(TEXT("名称")));
	}

	// 2. 空地形路径失败
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("测试地图");
		P.TerrainLayerJson = TEXT("");
		TestFalse(TEXT("空地形路径应验证失败"), P.Validate(Error));
		TestTrue(TEXT("应有中文错误信息"), Error.Contains(TEXT("layer.json")));
	}

	// 3. TMS 空元数据路径失败
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("测试地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TEXT("");
		TestFalse(TEXT("TMS 空元数据路径应验证失败"), P.Validate(Error));
		TestTrue(TEXT("应有中文错误信息"), Error.Contains(TEXT("TMS")));
	}

	// 4. WMTS 缺少 BaseUrl 失败
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("测试地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Wmts;
		P.WmtsLayer = TEXT("layer");
		P.WmtsFormat = TEXT("image/jpeg");
		P.WmtsTileMatrixSetId = TEXT("GoogleMapsCompatible");
		TestFalse(TEXT("WMTS 缺少 BaseUrl 应验证失败"), P.Validate(Error));
	}

	// 5. WMTS 缺少 Layer 失败
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("测试地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Wmts;
		P.WmtsBaseUrl = TEXT("http://example.com/wmts");
		P.WmtsFormat = TEXT("image/jpeg");
		P.WmtsTileMatrixSetId = TEXT("GoogleMapsCompatible");
		TestFalse(TEXT("WMTS 缺少 Layer 应验证失败"), P.Validate(Error));
	}

	// 6. WMTS 缺少 Format 失败
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("测试地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Wmts;
		P.WmtsBaseUrl = TEXT("http://example.com/wmts");
		P.WmtsLayer = TEXT("layer");
		P.WmtsTileMatrixSetId = TEXT("GoogleMapsCompatible");
		TestFalse(TEXT("WMTS 缺少 Format 应验证失败"), P.Validate(Error));
	}

	// 7. WMTS 缺少 TileMatrixSetId 失败
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("测试地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Wmts;
		P.WmtsBaseUrl = TEXT("http://example.com/wmts");
		P.WmtsLayer = TEXT("layer");
		P.WmtsFormat = TEXT("image/jpeg");
		TestFalse(TEXT("WMTS 缺少 TileMatrixSetId 应验证失败"), P.Validate(Error));
	}

	// 8. 无效经度边界（西 >= 东）失败
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("测试地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TEXT("D:/tms/tilemapresource.xml");
		P.bUseCoverageOverride = true;
		P.Coverage.West = 120.0;
		P.Coverage.East = 120.0;
		P.Coverage.South = 20.0;
		P.Coverage.North = 25.0;
		TestFalse(TEXT("西边界等于东边界应验证失败"), P.Validate(Error));
		TestTrue(TEXT("应有中文错误信息"), Error.Contains(TEXT("经度")));
	}

	// 9. 无效纬度边界（南 >= 北）失败
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("测试地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TEXT("D:/tms/tilemapresource.xml");
		P.bUseCoverageOverride = true;
		P.Coverage.West = 120.0;
		P.Coverage.East = 122.0;
		P.Coverage.South = 25.0;
		P.Coverage.North = 25.0;
		TestFalse(TEXT("南边界等于北边界应验证失败"), P.Validate(Error));
		TestTrue(TEXT("应有中文错误信息"), Error.Contains(TEXT("纬度")));
	}

	// 10. 经度超出范围失败
	{
		FCesiumDISGeoBounds B;
		B.West = -200.0;
		B.East = 200.0;
		B.South = 20.0;
		B.North = 25.0;
		TestFalse(TEXT("经度超出范围应验证失败"), B.IsValid(Error));
	}

	// 11. 纬度超出范围失败
	{
		FCesiumDISGeoBounds B;
		B.West = 120.0;
		B.East = 122.0;
		B.South = -100.0;
		B.North = 100.0;
		TestFalse(TEXT("纬度超出范围应验证失败"), B.IsValid(Error));
	}

	// 12. 有效 TMS 配置通过
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("台湾地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TEXT("D:/tms/tilemapresource.xml");
		TestTrue(TEXT("有效 TMS 配置应验证通过"), P.Validate(Error));
	}

	// 13. 有效 WMTS 配置通过
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("WMTS 地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Wmts;
		P.WmtsBaseUrl = TEXT("http://example.com/wmts");
		P.WmtsLayer = TEXT("layer");
		P.WmtsFormat = TEXT("image/jpeg");
		P.WmtsTileMatrixSetId = TEXT("GoogleMapsCompatible");
		TestTrue(TEXT("有效 WMTS 配置应验证通过"), P.Validate(Error));
	}

	// 14. Sanitize 为缺失的 Id 生成 GUID
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("  测试  ");
		TestFalse(TEXT("初始 Id 应为空"), P.Id.IsValid());
		P.Sanitize();
		TestTrue(TEXT("Sanitize 后应有有效 GUID"), P.Id.IsValid());
		TestEqual(TEXT("名称应被去除空白"), P.DisplayName, TEXT("测试"));
	}

	// 15. Sanitize 钳制预热参数
	{
		FCesiumDISMapProfile P;
		P.Warmup.GridDensity = 0;
		P.Warmup.SettleSeconds = 0.0f;
		P.Warmup.TimeoutSeconds = 1.0f;
		P.Warmup.OverlayCacheBytes = 0;
		P.Sanitize();
		TestEqual(TEXT("GridDensity 应被钳制为最小值 1"), P.Warmup.GridDensity, 1);
		TestTrue(TEXT("SettleSeconds 应被钳制"), P.Warmup.SettleSeconds >= 0.1f);
		TestTrue(TEXT("TimeoutSeconds 应被钳制"), P.Warmup.TimeoutSeconds >= 10.0f);
		TestTrue(TEXT("OverlayCacheBytes 应被钳制"), P.Warmup.OverlayCacheBytes >= 1024 * 1024);
	}

	return true;
}

#endif
