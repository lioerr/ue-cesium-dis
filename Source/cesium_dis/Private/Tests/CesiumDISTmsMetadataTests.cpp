#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "DIS/Maps/CesiumDISTmsMetadata.h"

namespace TmsMetadataTestHelpers
{
	static FString GetFixtureDir()
	{
		FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("Automation") / TEXT("TmsFixtures"));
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISTmsMetadataParseTest,
	"cesium_dis.Maps.TmsMetadata.Parse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISTmsMetadataParseTest::RunTest(const FString& Parameters)
{
	using namespace TmsMetadataTestHelpers;

	const FString ValidXml = TEXT(
		"<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
		"<TileMap>"
		"  <Title>台湾地形图</Title>"
		"  <Abstract>测试用 TMS 地图</Abstract>"
		"  <SRS>EPSG:4326</SRS>"
		"  <BoundingBox minx=\"120.0\" miny=\"22.0\" maxx=\"122.0\" maxy=\"25.5\"/>"
		"  <TileFormat width=\"256\" height=\"256\" mime-type=\"image/png\" extension=\"png\"/>"
		"  <TileSets>"
		"    <TileSet href=\"0\" order=\"0\"/>"
		"    <TileSet href=\"1\" order=\"1\"/>"
		"    <TileSet href=\"2\" order=\"2\"/>"
		"    <TileSet href=\"3\" order=\"3\"/>"
		"  </TileSets>"
		"</TileMap>");

	const FString ValidPath = WriteFixture(TEXT("valid.xml"), ValidXml);

	// 1. 有效 XML 正确解析
	{
		FCesiumDISTmsMetadata Out;
		FString Error;
		const bool bParsed = ParseTmsMetadataFile(ValidPath, Out, Error);
		TestTrue(FString::Printf(TEXT("有效 XML 应解析成功: %s"), *Error), bParsed);
		TestEqual(TEXT("标题应正确"), Out.Title, TEXT("台湾地形图"));
		TestEqual(TEXT("最大级别应为 3"), Out.MaximumLevel, 3);
		TestEqual(TEXT("瓦片宽度应为 256"), Out.TileWidth, 256);
		TestEqual(TEXT("瓦片高度应为 256"), Out.TileHeight, 256);
		TestEqual(TEXT("MIME 类型应为 image/png"), Out.MimeType, TEXT("image/png"));
		TestEqual(TEXT("西边界应为 120.0"), Out.Coverage.West, 120.0);
		TestEqual(TEXT("南边界应为 22.0"), Out.Coverage.South, 22.0);
		TestEqual(TEXT("东边界应为 122.0"), Out.Coverage.East, 122.0);
		TestEqual(TEXT("北边界应为 25.5"), Out.Coverage.North, 25.5);
		TestTrue(TEXT("ServiceBaseUrl 应以 file:/// 开头"), Out.ServiceBaseUrl.StartsWith(TEXT("file:///")));
		TestTrue(TEXT("ServiceBaseUrl 应以 / 结尾"), Out.ServiceBaseUrl.EndsWith(TEXT("/")));
	}

	// 2. 缺少 BoundingBox 失败
	{
		const FString Xml = TEXT(
			"<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
			"<TileMap>"
			"  <Title>无边界</Title>"
			"  <TileSets>"
			"    <TileSet href=\"0\" order=\"0\"/>"
			"  </TileSets>"
			"</TileMap>");
		const FString Path = WriteFixture(TEXT("no_bbox.xml"), Xml);
		FCesiumDISTmsMetadata Out;
		FString Error;
		TestFalse(TEXT("缺少 BoundingBox 应解析失败"), ParseTmsMetadataFile(Path, Out, Error));
		TestTrue(TEXT("应有中文错误信息"), Error.Contains(TEXT("BoundingBox")));
	}

	// 3. 无效 order（负数）失败
	{
		const FString Xml = TEXT(
			"<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
			"<TileMap>"
			"  <Title>无效级别</Title>"
			"  <BoundingBox minx=\"120.0\" miny=\"22.0\" maxx=\"122.0\" maxy=\"25.0\"/>"
			"  <TileSets>"
			"    <TileSet href=\"0\" order=\"-1\"/>"
			"  </TileSets>"
			"</TileMap>");
		const FString Path = WriteFixture(TEXT("bad_order.xml"), Xml);
		FCesiumDISTmsMetadata Out;
		FString Error;
		TestFalse(TEXT("负数 order 应解析失败"), ParseTmsMetadataFile(Path, Out, Error));
		TestTrue(TEXT("应有中文错误信息"), Error.Contains(TEXT("order")));
	}

	// 4. 格式错误的 XML 失败
	{
		const FString Xml = TEXT(
			"<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
			"<TileMap>"
			"  <Title>格式错误</Title"
			"</TileMap>");
		const FString Path = WriteFixture(TEXT("malformed.xml"), Xml);
		FCesiumDISTmsMetadata Out;
		FString Error;
		TestFalse(TEXT("格式错误的 XML 应解析失败"), ParseTmsMetadataFile(Path, Out, Error));
	}

	// 5. 非本地路径（http://）失败
	{
		FCesiumDISTmsMetadata Out;
		FString Error;
		TestFalse(TEXT("HTTP 路径应被拒绝"), ParseTmsMetadataFile(TEXT("http://example.com/tilemapresource.xml"), Out, Error));
		TestTrue(TEXT("应有中文错误信息"), Error.Contains(TEXT("网络")));
	}

	// 6. 不存在的文件失败
	{
		FCesiumDISTmsMetadata Out;
		FString Error;
		TestFalse(TEXT("不存在的文件应解析失败"), ParseTmsMetadataFile(TEXT("Z:/nonexistent/file.xml"), Out, Error));
		TestTrue(TEXT("应有中文错误信息"), Error.Contains(TEXT("不存在")));
	}

	// 7. TileSets 顺序不连续但最大值正确
	{
		const FString Xml = TEXT(
			"<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
			"<TileMap>"
			"  <Title>跳跃级别</Title>"
			"  <BoundingBox minx=\"0.0\" miny=\"0.0\" maxx=\"1.0\" maxy=\"1.0\"/>"
			"  <TileSets>"
			"    <TileSet href=\"0\" order=\"0\"/>"
			"    <TileSet href=\"5\" order=\"5\"/>"
			"    <TileSet href=\"10\" order=\"10\"/>"
			"  </TileSets>"
			"</TileMap>");
		const FString Path = WriteFixture(TEXT("gaps.xml"), Xml);
		FCesiumDISTmsMetadata Out;
		FString Error;
		TestTrue(TEXT("跳跃级别应解析成功"), ParseTmsMetadataFile(Path, Out, Error));
		TestEqual(TEXT("最大级别应为 10"), Out.MaximumLevel, 10);
	}

	CleanupDir();
	return true;
}

#endif
