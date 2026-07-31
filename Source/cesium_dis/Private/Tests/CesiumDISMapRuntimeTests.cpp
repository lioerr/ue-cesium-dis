#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "DIS/Maps/CesiumDISMapRuntime.h"

namespace MapRuntimeTestHelpers
{
	static FString GetFixtureDir()
	{
		FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("Automation") / TEXT("MapRuntimeFixtures"));
		IFileManager::Get().MakeDirectory(*Dir, true);
		return Dir;
	}

	static FString WriteFixture(const FString& Name, const FString& Content)
	{
		const FString Path = GetFixtureDir() / Name;
		FFileHelper::SaveStringToFile(Content, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		return Path;
	}

	static void CleanupDir()
	{
		const FString Dir = GetFixtureDir();
		IFileManager::Get().DeleteDirectory(*Dir, false, true);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISMapRuntimeSpecTest,
	"cesium_dis.Maps.Runtime.Spec",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISMapRuntimeSpecTest::RunTest(const FString& Parameters)
{
	using namespace MapRuntimeTestHelpers;

	// 1. TMS 配置生成正确的 spec
	{
		const FString TmsXml = TEXT(
			"<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
			"<TileMap>"
			"  <Title>台湾地形图</Title>"
			"  <BoundingBox minx=\"120.0\" miny=\"22.0\" maxx=\"122.0\" maxy=\"25.5\"/>"
			"  <TileFormat width=\"256\" height=\"256\" mime-type=\"image/png\" extension=\"png\"/>"
			"  <TileSets>"
			"    <TileSet href=\"0\" order=\"0\"/>"
			"    <TileSet href=\"1\" order=\"1\"/>"
			"    <TileSet href=\"2\" order=\"2\"/>"
			"    <TileSet href=\"3\" order=\"3\"/>"
			"  </TileSets>"
			"</TileMap>");
		const FString TmsPath = WriteFixture(TEXT("tms.xml"), TmsXml);

		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("TMS 测试地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TmsPath;

		FCesiumDISMapRuntimeSpec Spec;
		FString Error;
		TestTrue(TEXT("TMS spec 应构建成功"), MakeRuntimeSpec(P, Spec, Error));
		TestEqual(TEXT("地形 URL 应匹配"), Spec.TerrainUrl, TEXT("file:///D:/terrain/layer.json"));
		TestTrue(TEXT("应有 TMS 元数据"), Spec.Tms.IsSet());
		if (Spec.Tms.IsSet())
		{
			TestEqual(TEXT("TMS 标题应正确"), Spec.Tms->Title, TEXT("台湾地形图"));
			TestEqual(TEXT("最大级别应为 3"), Spec.Tms->MaximumLevel, 3);
			TestTrue(TEXT("ServiceBaseUrl 应以 file:/// 开头"), Spec.Tms->ServiceBaseUrl.StartsWith(TEXT("file:///")));
		}
		TestEqual(TEXT("西边界应从 TMS 派生"), Spec.Coverage.West, 120.0);
		TestEqual(TEXT("北边界应从 TMS 派生"), Spec.Coverage.North, 25.5);
		TestFalse(TEXT("不应有 WMTS"), Spec.Wmts.IsSet());
	}

	// 2. WMTS 配置生成正确的 spec
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("WMTS 测试地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Wmts;
		P.WmtsBaseUrl = TEXT("http://example.com/wmts");
		P.WmtsLayer = TEXT("test_layer");
		P.WmtsStyle = TEXT("default");
		P.WmtsFormat = TEXT("image/jpeg");
		P.WmtsTileMatrixSetId = TEXT("GoogleMapsCompatible");
		P.bUseCoverageOverride = true;
		P.Coverage.West = 118.0;
		P.Coverage.South = 21.0;
		P.Coverage.East = 123.0;
		P.Coverage.North = 26.5;

		FCesiumDISMapRuntimeSpec Spec;
		FString Error;
		TestTrue(TEXT("WMTS spec 应构建成功"), MakeRuntimeSpec(P, Spec, Error));
		TestEqual(TEXT("地形 URL 应匹配"), Spec.TerrainUrl, TEXT("file:///D:/terrain/layer.json"));
		TestTrue(TEXT("应有 WMTS"), Spec.Wmts.IsSet());
		TestEqual(TEXT("BaseUrl 应匹配"), Spec.Wmts->BaseUrl, TEXT("http://example.com/wmts"));
		TestEqual(TEXT("Layer 应匹配"), Spec.Wmts->Layer, TEXT("test_layer"));
		TestEqual(TEXT("Style 应匹配"), Spec.Wmts->Style, TEXT("default"));
		TestEqual(TEXT("Format 应匹配"), Spec.Wmts->Format, TEXT("image/jpeg"));
		TestEqual(TEXT("TileMatrixSetId 应匹配"), Spec.Wmts->TileMatrixSetId, TEXT("GoogleMapsCompatible"));
		TestFalse(TEXT("不应有 TMS"), Spec.Tms.IsSet());
		TestEqual(TEXT("覆盖范围西边界应匹配"), Spec.Coverage.West, 118.0);
	}

	// 3. 无效配置产生中文错误且不产生部分 spec
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TEXT("D:/tms/tilemapresource.xml");

		FCesiumDISMapRuntimeSpec Spec;
		FString Error;
		TestFalse(TEXT("空名称应构建失败"), MakeRuntimeSpec(P, Spec, Error));
		TestTrue(TEXT("应有中文错误信息"), !Error.IsEmpty());
		TestFalse(TEXT("不应有 TMS"), Spec.Tms.IsSet());
		TestFalse(TEXT("不应有 WMTS"), Spec.Wmts.IsSet());
		TestTrue(TEXT("TerrainUrl 应为空"), Spec.TerrainUrl.IsEmpty());
	}

	// 4. WMTS 无覆盖范围覆盖应失败
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("WMTS 无覆盖");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Wmts;
		P.WmtsBaseUrl = TEXT("http://example.com/wmts");
		P.WmtsLayer = TEXT("layer");
		P.WmtsFormat = TEXT("image/jpeg");
		P.WmtsTileMatrixSetId = TEXT("set");
		// bUseCoverageOverride 默认为 false

		FCesiumDISMapRuntimeSpec Spec;
		FString Error;
		TestFalse(TEXT("WMTS 无覆盖范围应失败"), MakeRuntimeSpec(P, Spec, Error));
		TestTrue(TEXT("应有中文错误信息"), Error.Contains(TEXT("覆盖范围")));
	}

	// 5. TMS 元数据文件不存在应失败
	{
		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("TMS 无文件");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TEXT("Z:/nonexistent/tilemapresource.xml");

		FCesiumDISMapRuntimeSpec Spec;
		FString Error;
		TestFalse(TEXT("TMS 文件不存在应失败"), MakeRuntimeSpec(P, Spec, Error));
	}

	// 6. TMS 使用覆盖范围覆盖
	{
		const FString TmsXml = TEXT(
			"<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
			"<TileMap>"
			"  <Title>TMS</Title>"
			"  <BoundingBox minx=\"0.0\" miny=\"0.0\" maxx=\"1.0\" maxy=\"1.0\"/>"
			"  <TileSets>"
			"    <TileSet href=\"0\" order=\"0\"/>"
			"  </TileSets>"
			"</TileMap>");
		const FString TmsPath = WriteFixture(TEXT("tms_override.xml"), TmsXml);

		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("TMS 覆盖范围");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TmsPath;
		P.bUseCoverageOverride = true;
		P.Coverage.West = 100.0;
		P.Coverage.South = 20.0;
		P.Coverage.East = 110.0;
		P.Coverage.North = 25.0;

		FCesiumDISMapRuntimeSpec Spec;
		FString Error;
		TestTrue(TEXT("TMS 带覆盖范围应成功"), MakeRuntimeSpec(P, Spec, Error));
		TestEqual(TEXT("应使用覆盖范围西边界"), Spec.Coverage.West, 100.0);
		TestEqual(TEXT("应使用覆盖范围北边界"), Spec.Coverage.North, 25.0);
	}

	CleanupDir();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISMapWarmupSampleTest,
	"cesium_dis.Maps.Runtime.WarmupSamples",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISMapWarmupSampleTest::RunTest(const FString& Parameters)
{
	FCesiumDISGeoBounds Bounds;
	Bounds.West = 100.0;
	Bounds.South = 20.0;
	Bounds.East = 104.0;
	Bounds.North = 24.0;

	const FVector2D First = ACesiumDISMapRuntime::GetWarmupSampleLongitudeLatitude(Bounds, 0, 4);
	const FVector2D Last = ACesiumDISMapRuntime::GetWarmupSampleLongitudeLatitude(Bounds, 3, 4);
	TestEqual(TEXT("First sample longitude"), First.X, 100.0);
	TestEqual(TEXT("First sample latitude"), First.Y, 20.0);
	TestEqual(TEXT("Last sample longitude"), Last.X, 104.0);
	TestEqual(TEXT("Last sample latitude"), Last.Y, 24.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISMapInitialViewTest,
	"cesium_dis.Maps.Runtime.InitialView",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISMapInitialViewTest::RunTest(const FString& Parameters)
{
	FCesiumDISGeoBounds Bounds;
	Bounds.West = 100.0;
	Bounds.South = 20.0;
	Bounds.East = 104.0;
	Bounds.North = 24.0;

	const FVector InitialView = ACesiumDISMapRuntime::GetInitialViewLongitudeLatitudeHeight(Bounds);
	TestEqual(TEXT("Initial view longitude is map center"), InitialView.X, 102.0);
	TestEqual(TEXT("Initial view latitude is map center"), InitialView.Y, 22.0);
	TestEqual(TEXT("Initial view is above terrain"), InitialView.Z, 10000.0);
	return true;
}

#endif
