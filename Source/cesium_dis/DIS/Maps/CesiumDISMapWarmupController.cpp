#include "CesiumDISMapWarmupController.h"

FCesiumDISMapWarmupController::FCesiumDISMapWarmupController()
{
}

FCesiumDISMapWarmupController::~FCesiumDISMapWarmupController()
{
}

bool FCesiumDISMapWarmupController::Start(
	const FCesiumDISMapRuntimeSpec& Spec,
	const FCesiumDISMapWarmupSettings& InSettings,
	const FCesiumDISWarmupCallbacks& InCallbacks)
{
	Status = FCesiumDISMapWarmupStatus();
	Settings = InSettings;
	Settings.Sanitize();
	Callbacks = InCallbacks;
	CurrentSample = 0;
	ElapsedSeconds = 0.0f;
	SettleTimer = 0.0f;
	bWasActivityChanged = false;

	// 验证回调
	if (!Callbacks.GetLoadProgress || !Callbacks.CaptureView || !Callbacks.IsTileActivityChanged)
	{
		Fail(TEXT("缺少必要的回调函数"));
		return false;
	}

	// 计算采样总数
	GenerateSampleGrid();
	if (TotalSamples <= 0)
	{
		Fail(TEXT("采样数量无效"));
		return false;
	}

	// 初始化 → 预热
	TransitionTo(ECesiumDISMapWarmupState::Initializing);
	SetStage(TEXT("初始化中"));
	Status.Progress = 0.0f;

	// 立即进入第一个样本的预热
	TransitionTo(ECesiumDISMapWarmupState::Warming);
	SetStage(TEXT("预热中"));

	return true;
}

void FCesiumDISMapWarmupController::Tick(float DeltaSeconds)
{
	if (Status.IsTerminal())
	{
		return;
	}

	ElapsedSeconds += DeltaSeconds;

	// 超时检查
	if (ElapsedSeconds > Settings.TimeoutSeconds)
	{
		Fail(TEXT("预热超时"));
		return;
	}

	switch (Status.State)
	{
	case ECesiumDISMapWarmupState::Warming:
	{
		const float LoadProgress = Callbacks.GetLoadProgress();
		if (LoadProgress >= 1.0f)
		{
			// 瓦片加载完成，发出捕获
			Callbacks.CaptureView(CurrentSample);
			// 进入稳定阶段
			SettleTimer = 0.0f;
			bWasActivityChanged = false;
			TransitionTo(ECesiumDISMapWarmupState::Settling);
			SetStage(TEXT("稳定中"));
		}
		else
		{
			// 更新进度
			Status.Progress = FMath::Min(
				static_cast<float>(CurrentSample) / static_cast<float>(TotalSamples),
				1.0f);
		}
		break;
	}

	case ECesiumDISMapWarmupState::Settling:
	{
		const bool bChanged = Callbacks.IsTileActivityChanged();
		if (bChanged)
		{
			// 活动变化，重置稳定计时器
			SettleTimer = 0.0f;
			bWasActivityChanged = true;
		}
		else
		{
			// 活动稳定，累加计时器
			SettleTimer += DeltaSeconds;
		}

		if (SettleTimer >= Settings.SettleSeconds)
		{
			// 稳定窗口通过，发出最终捕获
			Callbacks.CaptureView(CurrentSample);

			// 前进到下一个采样
			AdvanceToNextSample();
		}
		else
		{
			// 更新进度（包含稳定阶段的部分进度）
			const float SampleProgress =
				(static_cast<float>(CurrentSample) + SettleTimer / Settings.SettleSeconds)
				/ static_cast<float>(TotalSamples);
			Status.Progress = FMath::Min(SampleProgress, 1.0f);
		}
		break;
	}

	default:
		break;
	}
}

void FCesiumDISMapWarmupController::Cancel()
{
	TransitionTo(ECesiumDISMapWarmupState::Cancelled);
	SetStage(TEXT("已取消"));
}

void FCesiumDISMapWarmupController::TransitionTo(ECesiumDISMapWarmupState NewState)
{
	Status.State = NewState;
}

void FCesiumDISMapWarmupController::SetStage(const FString& Stage)
{
	Status.Stage = Stage;
}

void FCesiumDISMapWarmupController::Fail(const FString& Message)
{
	Status.State = ECesiumDISMapWarmupState::Failed;
	Status.ErrorMessage = Message;
	Status.Stage = TEXT("失败");
}

void FCesiumDISMapWarmupController::AdvanceToNextSample()
{
	CurrentSample++;

	if (CurrentSample >= TotalSamples)
	{
		// 所有采样完成
		TransitionTo(ECesiumDISMapWarmupState::Ready);
		SetStage(TEXT("就绪"));
		Status.Progress = 1.0f;
	}
	else
	{
		// 前进到下一个采样
		TransitionTo(ECesiumDISMapWarmupState::Warming);
		SetStage(TEXT("预热中"));
	}
}

void FCesiumDISMapWarmupController::GenerateSampleGrid()
{
	const int32 GridSize = FMath::Max(1, Settings.GridDensity);
	int32 Count = GridSize * GridSize;

	// 钳制到最大采样数
	Count = FMath::Min(Count, FMath::Max(1, Settings.MaximumSamples));

	TotalSamples = Count;
}
