#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "DIS/Maps/CesiumDISMapConfigRepository.h"
#include "DIS/Maps/CesiumDISUserConfigSaveGame.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISMapConfigRepositoryTest,
	"cesium_dis.Maps.ConfigRepository",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISMapConfigRepositoryTest::RunTest(const FString& Parameters)
{
	// 1. AddMap 添加地图并自动设为默认
	{
		FCesiumDISMapConfigRepository Repo;
		TObjectPtr<UCesiumDISUserConfigSaveGame> SG = NewObject<UCesiumDISUserConfigSaveGame>(GetTransientPackage());
		Repo.SetSaveGame(SG);

		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("地图一");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TEXT("D:/tms/tilemapresource.xml");

		FString Error;
		TestTrue(TEXT("AddMap 应成功"), Repo.AddMap(P, Error));
		TestEqual(TEXT("地图数量应为 1"), Repo.GetMaps().Num(), 1);
		TestTrue(TEXT("应自动设为默认"), Repo.GetDefaultMapId() == P.Id);
	}

	// 2. 重复 ID 添加失败
	{
		FCesiumDISMapConfigRepository Repo;
		TObjectPtr<UCesiumDISUserConfigSaveGame> SG = NewObject<UCesiumDISUserConfigSaveGame>(GetTransientPackage());
		Repo.SetSaveGame(SG);

		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TEXT("D:/tms/tilemapresource.xml");

		FString Error;
		Repo.AddMap(P, Error);

		FCesiumDISMapProfile P2 = P;
		TestFalse(TEXT("重复 ID 应添加失败"), Repo.AddMap(P2, Error));
		TestEqual(TEXT("地图数量应仍为 1"), Repo.GetMaps().Num(), 1);
	}

	// 3. 无效更新保持状态不变
	{
		FCesiumDISMapConfigRepository Repo;
		TObjectPtr<UCesiumDISUserConfigSaveGame> SG = NewObject<UCesiumDISUserConfigSaveGame>(GetTransientPackage());
		Repo.SetSaveGame(SG);

		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TEXT("D:/tms/tilemapresource.xml");

		FString Error;
		Repo.AddMap(P, Error);

		// 尝试更新为无效配置（空名称）
		FCesiumDISMapProfile Bad = P;
		Bad.DisplayName = TEXT("");
		TestFalse(TEXT("空名称更新应失败"), Repo.UpdateMap(Bad, Error));
		TestEqual(TEXT("原名称应保持不变"), Repo.GetMaps()[0].DisplayName, TEXT("地图"));
	}

	// 4. 删除默认地图后选择第一个启用的地图
	{
		FCesiumDISMapConfigRepository Repo;
		TObjectPtr<UCesiumDISUserConfigSaveGame> SG = NewObject<UCesiumDISUserConfigSaveGame>(GetTransientPackage());
		Repo.SetSaveGame(SG);

		FCesiumDISMapProfile P1, P2;
		P1.DisplayName = TEXT("地图一");
		P1.TerrainLayerJson = TEXT("file:///D:/terrain/layer1.json");
		P1.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P1.TmsMetadataPath = TEXT("D:/tms1/tilemapresource.xml");

		P2.DisplayName = TEXT("地图二");
		P2.TerrainLayerJson = TEXT("file:///D:/terrain/layer2.json");
		P2.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P2.TmsMetadataPath = TEXT("D:/tms2/tilemapresource.xml");

		FString Error;
		Repo.AddMap(P1, Error);
		Repo.AddMap(P2, Error);
		Repo.SetDefaultMap(P1.Id, Error);

		TestTrue(TEXT("删除默认地图应成功"), Repo.RemoveMap(P1.Id, Error));
		TestEqual(TEXT("地图数量应为 1"), Repo.GetMaps().Num(), 1);
		TestTrue(TEXT("默认应切换到 P2"), Repo.GetDefaultMapId() == P2.Id);
	}

	// 5. MoveMap 交换位置
	{
		FCesiumDISMapConfigRepository Repo;
		TObjectPtr<UCesiumDISUserConfigSaveGame> SG = NewObject<UCesiumDISUserConfigSaveGame>(GetTransientPackage());
		Repo.SetSaveGame(SG);

		FCesiumDISMapProfile P1, P2;
		P1.DisplayName = TEXT("地图一");
		P1.TerrainLayerJson = TEXT("file:///D:/terrain/layer1.json");
		P1.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P1.TmsMetadataPath = TEXT("D:/tms1/tilemapresource.xml");

		P2.DisplayName = TEXT("地图二");
		P2.TerrainLayerJson = TEXT("file:///D:/terrain/layer2.json");
		P2.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P2.TmsMetadataPath = TEXT("D:/tms2/tilemapresource.xml");

		FString Error;
		Repo.AddMap(P1, Error);
		Repo.AddMap(P2, Error);

		const FGuid FirstId = Repo.GetMaps()[0].Id;
		TestTrue(TEXT("MoveMap 应成功"), Repo.MoveMap(0, 1));
		TestEqual(TEXT("移动后索引 1 应为原第一个"), Repo.GetMaps()[1].Id, FirstId);

		TestFalse(TEXT("越界 MoveMap 应失败"), Repo.MoveMap(-1, 0));
	}

	// 6. SetDefaultMap 拒绝未启用的地图
	{
		FCesiumDISMapConfigRepository Repo;
		TObjectPtr<UCesiumDISUserConfigSaveGame> SG = NewObject<UCesiumDISUserConfigSaveGame>(GetTransientPackage());
		Repo.SetSaveGame(SG);

		FCesiumDISMapProfile P;
		P.DisplayName = TEXT("禁用地图");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TEXT("D:/tms/tilemapresource.xml");
		P.bEnabled = false;

		FString Error;
		Repo.AddMap(P, Error);

		// 添加一个启用的地图
		FCesiumDISMapProfile P2;
		P2.DisplayName = TEXT("启用地图");
		P2.TerrainLayerJson = TEXT("file:///D:/terrain/layer2.json");
		P2.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P2.TmsMetadataPath = TEXT("D:/tms2/tilemapresource.xml");
		Repo.AddMap(P2, Error);

		TestFalse(TEXT("设置禁用地图为默认应失败"), Repo.SetDefaultMap(P.Id, Error));
		TestTrue(TEXT("设置启用地图为默认应成功"), Repo.SetDefaultMap(P2.Id, Error));
	}

	// 7. AddMap 后 Sanitize 补充 GUID
	{
		FCesiumDISMapConfigRepository Repo;
		TObjectPtr<UCesiumDISUserConfigSaveGame> SG = NewObject<UCesiumDISUserConfigSaveGame>(GetTransientPackage());
		Repo.SetSaveGame(SG);

		FCesiumDISMapProfile P;
		P.Id = FGuid();
		P.DisplayName = TEXT("  测试地图  ");
		P.TerrainLayerJson = TEXT("file:///D:/terrain/layer.json");
		P.ImagerySource = ECesiumDISMapImagerySource::Tms;
		P.TmsMetadataPath = TEXT("D:/tms/tilemapresource.xml");

		FString Error;
		TestTrue(TEXT("AddMap 应成功"), Repo.AddMap(P, Error));
		TestTrue(TEXT("应有有效 GUID"), Repo.GetMaps()[0].Id.IsValid());
		TestEqual(TEXT("名称应被去除空白"), Repo.GetMaps()[0].DisplayName, TEXT("测试地图"));
	}

	return true;
}

#endif
