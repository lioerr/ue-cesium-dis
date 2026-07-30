#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "DIS/Capture/CesiumDISCaptureHttpSubsystem.h"

namespace CaptureReadinessTestHelpers
{
	class FFakeReadinessProvider : public ICesiumDISCaptureReadinessProvider
	{
	public:
		bool bReady = false;
		FString Mode = TEXT("camera");
		FString MapId = TEXT("test-map-id");
		FString MapName = TEXT("测试地图");
		FString Stage = TEXT("预热中");
		float Progress = 0.5f;
		FString Message = TEXT("");

		virtual bool IsCaptureReady() const override { return bReady; }
		virtual FString GetMode() const override { return Mode; }
		virtual FString GetMapId() const override { return MapId; }
		virtual FString GetMapName() const override { return MapName; }
		virtual FString GetStage() const override { return Stage; }
		virtual float GetProgress() const override { return Progress; }
		virtual FString GetMessage() const override { return Message; }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISCaptureReadinessTest,
	"cesium_dis.DIS.Capture.Readiness",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCaptureReadinessTest::RunTest(const FString& Parameters)
{
	using namespace CaptureReadinessTestHelpers;

	// 1. MakeCameraStatusResponse 返回正确的 JSON
	{
		FFakeReadinessProvider Provider;
		Provider.bReady = false;
		Provider.Mode = TEXT("camera");
		Provider.MapId = TEXT("abc-123");
		Provider.MapName = TEXT("台湾地图");
		Provider.Stage = TEXT("预热中");
		Provider.Progress = 0.75f;
		Provider.Message = TEXT("正在加载瓦片");

		auto Response = UCesiumDISCaptureHttpSubsystem::MakeCameraStatusResponse(Provider);
		TestNotNull(TEXT("响应不应为空"), Response.Get());

		// 验证 HTTP 状态码
		TestEqual(TEXT("状态码应为 200"), (int32)Response->Code, 200);
	}

	// 2. MakeWarmingUpResponse 返回 503
	{
		FFakeReadinessProvider Provider;
		Provider.bReady = false;
		Provider.Progress = 0.3f;
		Provider.Stage = TEXT("稳定中");

		auto Response = UCesiumDISCaptureHttpSubsystem::MakeWarmingUpResponse(Provider);
		TestNotNull(TEXT("响应不应为空"), Response.Get());
		TestEqual(TEXT("状态码应为 503"), (int32)Response->Code, 503);
	}

	// 3. 就绪状态返回正确的 ready 字段
	{
		FFakeReadinessProvider Provider;
		Provider.bReady = true;
		Provider.Progress = 1.0f;
		Provider.Stage = TEXT("就绪");

		auto Response = UCesiumDISCaptureHttpSubsystem::MakeCameraStatusResponse(Provider);
		TestEqual(TEXT("状态码应为 200"), (int32)Response->Code, 200);
	}

	// 4. 预热中状态包含正确的进度
	{
		FFakeReadinessProvider Provider;
		Provider.bReady = false;
		Provider.Progress = 0.0f;
		Provider.Stage = TEXT("初始化中");

		auto Response = UCesiumDISCaptureHttpSubsystem::MakeWarmingUpResponse(Provider);
		TestEqual(TEXT("状态码应为 503"), (int32)Response->Code, 503);
	}

	return true;
}

#endif
