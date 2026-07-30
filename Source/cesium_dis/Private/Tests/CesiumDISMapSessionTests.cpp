#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "DIS/Maps/CesiumDISMapSessionSubsystem.h"
#include "DIS/Maps/CesiumDISMapConfigRepository.h"
#include "DIS/Maps/CesiumDISUserConfigSaveGame.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISMapSessionTest,
	"cesium_dis.Maps.Session",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISMapSessionTest::RunTest(const FString& Parameters)
{
	// 创建子系统和仓库
	TObjectPtr<UCesiumDISMapSessionSubsystem> Subsystem = NewObject<UCesiumDISMapSessionSubsystem>(GetTransientPackage());
	TSharedRef<FCesiumDISMapConfigRepository> Repo = MakeShared<FCesiumDISMapConfigRepository>();
	TObjectPtr<UCesiumDISUserConfigSaveGame> SG = NewObject<UCesiumDISUserConfigSaveGame>(GetTransientPackage());
	Repo->SetSaveGame(SG);
	Subsystem->SetRepository(Repo);

	// 准备两个地图：一个启用、一个禁用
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

	// 1. 未知地图 ID 被拒绝
	{
		TestFalse(TEXT("未知地图 ID 应被拒绝"), Subsystem->BeginLaunch(FGuid::NewGuid(), ECesiumDISLaunchMode::Game, Error));
		TestTrue(TEXT("应有中文错误信息"), Error.Contains(TEXT("未找到")));
		TestFalse(TEXT("不应有待处理请求"), Subsystem->HasLaunchRequest());
	}

	// 2. 禁用地图被拒绝
	{
		TestFalse(TEXT("禁用地图应被拒绝"), Subsystem->BeginLaunch(Disabled.Id, ECesiumDISLaunchMode::Game, Error));
		TestTrue(TEXT("应有中文错误信息"), Error.Contains(TEXT("禁用")));
		TestFalse(TEXT("不应有待处理请求"), Subsystem->HasLaunchRequest());
	}

	// 3. 有效请求成功
	{
		TestTrue(TEXT("有效请求应成功"), Subsystem->BeginLaunch(Enabled.Id, ECesiumDISLaunchMode::Camera, Error));
		TestTrue(TEXT("应有待处理请求"), Subsystem->HasLaunchRequest());
	}

	// 4. 最新请求替换之前的请求
	{
		Subsystem->BeginLaunch(Enabled.Id, ECesiumDISLaunchMode::Game, Error);
		FCesiumDISMapLaunchRequest Out;
		TestTrue(TEXT("Consume 应成功"), Subsystem->ConsumeLaunchRequest(Out));
		TestEqual(TEXT("MapId 应匹配"), Out.MapId, Enabled.Id);
		TestEqual(TEXT("Mode 应为 Game"), Out.Mode, ECesiumDISLaunchMode::Game);
		TestFalse(TEXT("Consume 后应无待处理请求"), Subsystem->HasLaunchRequest());
	}

	// 5. Consume 清除请求
	{
		Subsystem->BeginLaunch(Enabled.Id, ECesiumDISLaunchMode::Camera, Error);
		FCesiumDISMapLaunchRequest Out;
		Subsystem->ConsumeLaunchRequest(Out);
		TestFalse(TEXT("第二次 Consume 应返回 false"), Subsystem->ConsumeLaunchRequest(Out));
	}

	// 6. ClearLaunchRequest 清除
	{
		Subsystem->BeginLaunch(Enabled.Id, ECesiumDISLaunchMode::Game, Error);
		Subsystem->ClearLaunchRequest();
		TestFalse(TEXT("清除后应无待处理请求"), Subsystem->HasLaunchRequest());
	}

	// 7. 无仓库时直接存储（不验证）
	{
		TObjectPtr<UCesiumDISMapSessionSubsystem> NoRepoSubsystem = NewObject<UCesiumDISMapSessionSubsystem>(GetTransientPackage());
		TestTrue(TEXT("无仓库时应直接存储"), NoRepoSubsystem->BeginLaunch(FGuid::NewGuid(), ECesiumDISLaunchMode::Game, Error));
		TestTrue(TEXT("应有待处理请求"), NoRepoSubsystem->HasLaunchRequest());
	}

	return true;
}

#endif
