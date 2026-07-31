#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "DIS/Maps/CesiumDISMapWarmupController.h"

namespace WarmupTestHelpers
{
	struct FFakeCallbacks
	{
		float LoadProgress = 0.0f;
		bool bActivityChanged = false;
		int32 CaptureCount = 0;

		FCesiumDISWarmupCallbacks MakeCallbacks()
		{
			return FCesiumDISWarmupCallbacks{
				[this]() { return LoadProgress; },
				[this](int32) { CaptureCount++; },
				[this]() { return bActivityChanged; }
			};
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISMapWarmupTest,
	"cesium_dis.Maps.Warmup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISMapWarmupTest::RunTest(const FString& Parameters)
{
	using namespace WarmupTestHelpers;

	// 1. 正常流程：Warming → Settling → Ready
	{
		FCesiumDISMapWarmupController Ctrl;
		FFakeCallbacks Fake;
		Fake.LoadProgress = 1.0f; // 立即加载完成
		Fake.bActivityChanged = false; // 无活动变化

		FCesiumDISMapRuntimeSpec Spec;
		FCesiumDISMapWarmupSettings Settings;
		Settings.GridDensity = 2;      // 4 个采样
		Settings.MaximumSamples = 64;
		Settings.SettleSeconds = 0.5f;  // 0.5 秒稳定窗口
		Settings.TimeoutSeconds = 60.0f;

		TestTrue(TEXT("Start 应成功"), Ctrl.Start(Spec, Settings, Fake.MakeCallbacks()));
		TestEqual(TEXT("采样数应为 4"), Ctrl.GetTotalSamples(), 4);

		// 第一帧：Warming → Settling（加载完成）
		Ctrl.Tick(0.1f);
		TestEqual(TEXT("应为 Settling 状态"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Settling);
		TestEqual(TEXT("捕获次数应为 1"), Fake.CaptureCount, 1);

		// 稳定窗口内：活动无变化
		Ctrl.Tick(0.2f);
		TestEqual(TEXT("应仍为 Settling"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Settling);

		// 超过稳定窗口：前进到下一个采样
		Ctrl.Tick(0.4f); // 总计 0.7s > 0.5s
		TestEqual(TEXT("应为 Warming（第二个采样）"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Warming);
		TestEqual(TEXT("捕获次数应为 2"), Fake.CaptureCount, 2);
	}

	// 2. 完整流程到 Ready
	{
		FCesiumDISMapWarmupController Ctrl;
		FFakeCallbacks Fake;
		Fake.LoadProgress = 1.0f;
		Fake.bActivityChanged = false;

		FCesiumDISMapRuntimeSpec Spec;
		FCesiumDISMapWarmupSettings Settings;
		Settings.GridDensity = 1;      // 1 个采样
		Settings.MaximumSamples = 64;
		Settings.SettleSeconds = 0.3f;
		Settings.TimeoutSeconds = 60.0f;

		Ctrl.Start(Spec, Settings, Fake.MakeCallbacks());

		// Warming → Settling
		Ctrl.Tick(0.1f);
		TestEqual(TEXT("应为 Settling"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Settling);

		// Settling → Ready（超过稳定窗口）
		Ctrl.Tick(0.4f);
		TestEqual(TEXT("应为 Ready"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Ready);
		TestEqual(TEXT("进度应为 1.0"), Ctrl.GetStatus().Progress, 1.0f);
		TestEqual(TEXT("阶段应为就绪"), Ctrl.GetStatus().Stage, TEXT("就绪"));
	}

	// 3. 活动变化重置稳定计时器
	{
		FCesiumDISMapWarmupController Ctrl;
		FFakeCallbacks Fake;
		Fake.LoadProgress = 1.0f;
		Fake.bActivityChanged = false;

		FCesiumDISMapRuntimeSpec Spec;
		FCesiumDISMapWarmupSettings Settings;
		Settings.GridDensity = 1;
		Settings.SettleSeconds = 0.5f;
		Settings.TimeoutSeconds = 60.0f;

		Ctrl.Start(Spec, Settings, Fake.MakeCallbacks());

		// Warming → Settling
		Ctrl.Tick(0.1f);

		// 累积 0.3s 稳定
		Ctrl.Tick(0.3f);

		// 活动变化 → 重置
		Fake.bActivityChanged = true;
		Ctrl.Tick(0.1f);

		// 活动恢复无变化
		Fake.bActivityChanged = false;

		// 再累积 0.3s（不够，因为被重置了）
		Ctrl.Tick(0.3f);
		TestEqual(TEXT("活动变化后应仍为 Settling"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Settling);

		// 再累积到超过稳定窗口
		Ctrl.Tick(0.3f); // 总计 0.6s > 0.5s
		TestEqual(TEXT("应前进到 Ready"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Ready);
	}

	// 4. 取消
	{
		FCesiumDISMapWarmupController Ctrl;
		FFakeCallbacks Fake;
		Fake.LoadProgress = 0.0f; // 未加载完成

		FCesiumDISMapRuntimeSpec Spec;
		FCesiumDISMapWarmupSettings Settings;
		Settings.GridDensity = 2;
		Settings.SettleSeconds = 1.0f;
		Settings.TimeoutSeconds = 60.0f;

		Ctrl.Start(Spec, Settings, Fake.MakeCallbacks());

		// 在 Warming 中取消
		Ctrl.Tick(0.1f);
		Ctrl.Cancel();
		TestEqual(TEXT("应为 Cancelled"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Cancelled);
		TestEqual(TEXT("阶段应为已取消"), Ctrl.GetStatus().Stage, TEXT("已取消"));

		// 取消后 Tick 不再有效果
		Ctrl.Tick(1.0f);
		TestEqual(TEXT("应仍为 Cancelled"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Cancelled);
	}

	// 5. 超时失败
	{
		FCesiumDISMapWarmupController Ctrl;
		FFakeCallbacks Fake;
		Fake.LoadProgress = 0.0f; // 永不完成

		FCesiumDISMapRuntimeSpec Spec;
		FCesiumDISMapWarmupSettings Settings;
		Settings.GridDensity = 2;
		Settings.SettleSeconds = 1.0f;
		Settings.TimeoutSeconds = 10.0f;

		Ctrl.Start(Spec, Settings, Fake.MakeCallbacks());

		// 累积时间但未超时
		Ctrl.Tick(9.0f);
		TestEqual(TEXT("超时前应为 Warming"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Warming);

		// 超过超时
		Ctrl.Tick(2.0f);
		TestEqual(TEXT("应为 Failed"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Failed);
		TestTrue(TEXT("应有中文错误信息"), Ctrl.GetStatus().ErrorMessage.Contains(TEXT("超时")));
	}

	// 6. 进度单调递增
	{
		FCesiumDISMapWarmupController Ctrl;
		FFakeCallbacks Fake;
		Fake.LoadProgress = 1.0f;
		Fake.bActivityChanged = false;

		FCesiumDISMapRuntimeSpec Spec;
		FCesiumDISMapWarmupSettings Settings;
		Settings.GridDensity = 3; // 9 个采样
		Settings.SettleSeconds = 0.2f;
		Settings.TimeoutSeconds = 60.0f;

		Ctrl.Start(Spec, Settings, Fake.MakeCallbacks());

		float LastProgress = -1.0f;
		bool bMonotonic = true;
		for (int32 i = 0; i < 200; ++i)
		{
			Ctrl.Tick(0.1f);
			if (Ctrl.GetStatus().Progress < LastProgress)
			{
				bMonotonic = false;
			}
			LastProgress = Ctrl.GetStatus().Progress;
			if (Ctrl.GetStatus().IsTerminal())
			{
				break;
			}
		}

		TestTrue(TEXT("进度应单调递增"), bMonotonic);
		TestEqual(TEXT("最终应为 Ready"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Ready);
		TestEqual(TEXT("最终进度应为 1.0"), Ctrl.GetStatus().Progress, 1.0f);
	}

	// 7. 缺少回调失败
	{
		FCesiumDISMapWarmupController Ctrl;
		FCesiumDISWarmupCallbacks EmptyCallbacks; // 全部为空

		FCesiumDISMapRuntimeSpec Spec;
		FCesiumDISMapWarmupSettings Settings;
		Settings.GridDensity = 2;

		TestFalse(TEXT("缺少回调应 Start 失败"), Ctrl.Start(Spec, Settings, EmptyCallbacks));
		TestEqual(TEXT("应为 Failed"), (int32)Ctrl.GetStatus().State, (int32)ECesiumDISMapWarmupState::Failed);
		TestTrue(TEXT("应有中文错误信息"), Ctrl.GetStatus().ErrorMessage.Contains(TEXT("回调")));
	}

	return true;
}

#endif
