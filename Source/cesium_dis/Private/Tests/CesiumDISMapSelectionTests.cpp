#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "DIS/UI/SCesiumDISMapSelection.h"
#include "DIS/Maps/CesiumDISMapConfigRepository.h"
#include "DIS/Maps/CesiumDISUserConfigSaveGame.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISMapSelectionTest,
	"cesium_dis.UI.MapSelection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISMapSelectionTest::RunTest(const FString& Parameters)
{
	// 创建仓库和 SaveGame
	TSharedRef<FCesiumDISMapConfigRepository> Repo = MakeShared<FCesiumDISMapConfigRepository>();
	TObjectPtr<UCesiumDISUserConfigSaveGame> SG = NewObject<UCesiumDISUserConfigSaveGame>(GetTransientPackage());
	Repo->SetSaveGame(SG);

	// 添加两个地图：一个启用，一个禁用
	FCesiumDISMapProfile Enabled, Disabled;
	Enabled.DisplayName = TEXT("启用地图");
	Enabled.TerrainLayerJson = TEXT("file:///D:/terrain/layer1.json");
	Enabled.ImagerySource = ECesiumDISMapImagerySource::Tms;
	Enabled.TmsMetadataPath = TEXT("D:/tms1/tilemapresource.xml");
	Enabled.bEnabled = true;

	Disabled.DisplayName = TEXT("禁用地图");
	Disabled.TerrainLayerJson = TEXT("file:///D:/terrain/layer2.json");
	Disabled.ImagerySource = ECesiumDISMapImagerySource::Tms;
	Disabled.TmsMetadataPath = TEXT("D:/tms2/tilemapresource.xml");
	Disabled.bEnabled = false;

	FString Error;
	Repo->AddMap(Enabled, Error);
	Repo->AddMap(Disabled, Error);

	// 1. 刷新后应只有启用的地图
	{
		TSharedPtr<SCesiumDISMapSelection> Widget = SNew(SCesiumDISMapSelection).Repository(Repo);
		Widget->RefreshMapList();

		// 通过空状态可见性检查是否有地图
		TestFalse(TEXT("不应显示空状态"), Widget->IsEmptyStateVisible() == EVisibility::Visible);
		TestTrue(TEXT("模式按钮应可见"), Widget->IsModeButtonVisible() == EVisibility::Visible);
	}

	// 2. 选中地图名称正确
	{
		TSharedPtr<SCesiumDISMapSelection> Widget = SNew(SCesiumDISMapSelection).Repository(Repo);
		Widget->RefreshMapList();
		TestEqual(TEXT("选中地图名应为启用地图"), Widget->GetSelectedMapName().ToString(), TEXT("启用地图"));
	}

	// 3. 无地图时显示空状态
	{
		TSharedRef<FCesiumDISMapConfigRepository> EmptyRepo = MakeShared<FCesiumDISMapConfigRepository>();
		TObjectPtr<UCesiumDISUserConfigSaveGame> EmptySG = NewObject<UCesiumDISUserConfigSaveGame>(GetTransientPackage());
		EmptyRepo->SetSaveGame(EmptySG);

		TSharedPtr<SCesiumDISMapSelection> Widget = SNew(SCesiumDISMapSelection).Repository(EmptyRepo);
		Widget->RefreshMapList();
		TestTrue(TEXT("应显示空状态"), Widget->IsEmptyStateVisible() == EVisibility::Visible);
		TestFalse(TEXT("模式按钮应不可见"), Widget->IsModeButtonVisible() == EVisibility::Visible);
		TestTrue(TEXT("空状态文本应包含中文"), Widget->GetEmptyStateText().ToString().Contains(TEXT("设置")));
	}

	// 4. 禁用地图不出现在列表中
	{
		TSharedPtr<SCesiumDISMapSelection> Widget = SNew(SCesiumDISMapSelection).Repository(Repo);
		Widget->RefreshMapList();
		// 选中地图不应该是禁用地图
		TestNotEqual(TEXT("选中地图不应为禁用地图"), Widget->GetSelectedMapName().ToString(), TEXT("禁用地图"));
	}

	return true;
}

#endif
