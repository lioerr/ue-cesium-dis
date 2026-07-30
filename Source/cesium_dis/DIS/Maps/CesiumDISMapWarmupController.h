#pragma once

#include "CoreMinimal.h"
#include "DIS/Maps/CesiumDISMapTypes.h"
#include "DIS/Maps/CesiumDISMapRuntime.h"

/** 预热状态 */
enum class ECesiumDISMapWarmupState : uint8
{
	Idle,
	Initializing,
	Warming,
	Settling,
	Ready,
	Failed,
	Cancelled
};

/** 预热状态信息 */
struct CESIUM_DIS_API FCesiumDISMapWarmupStatus
{
	ECesiumDISMapWarmupState State = ECesiumDISMapWarmupState::Idle;
	float Progress = 0.0f;       // 0.0 ~ 1.0
	FString Stage;                // 中文阶段名称
	FString ErrorMessage;         // 中文错误信息（失败时）

	bool IsReady() const { return State == ECesiumDISMapWarmupState::Ready; }
	bool IsTerminal() const { return State == ECesiumDISMapWarmupState::Ready
		|| State == ECesiumDISMapWarmupState::Failed
		|| State == ECesiumDISMapWarmupState::Cancelled; }
};

/** Cesium 交互回调（由协调器注入，测试时可伪造） */
struct CESIUM_DIS_API FCesiumDISWarmupCallbacks
{
	/** 获取当前瓦片集加载进度（0.0 ~ 1.0） */
	TFunction<float()> GetLoadProgress;

	/** 在指定位置和旋转渲染一帧捕获 */
	TFunction<void(int32 SampleIndex)> CaptureView;

	/** 自上次检查以来瓦片活动是否变化 */
	TFunction<bool()> IsTileActivityChanged;
};

/**
 * 相机预热控制器。
 * 通过有限采样视图预热 Cesium 地图，确保捕获前瓦片已加载。
 * 使用回调与 Cesium 交互，便于测试。
 */
class CESIUM_DIS_API FCesiumDISMapWarmupController
{
public:
	FCesiumDISMapWarmupController();
	~FCesiumDISMapWarmupController();

	/**
	 * 启动预热。
	 * @param Spec 运行时参数
	 * @param Settings 预热设置
	 * @param Callbacks Cesium 交互回调
	 * @return 成功返回 true（参数无效返回 false）
	 */
	bool Start(const FCesiumDISMapRuntimeSpec& Spec, const FCesiumDISMapWarmupSettings& Settings, const FCesiumDISWarmupCallbacks& Callbacks);

	/** 每帧推进状态机 */
	void Tick(float DeltaSeconds);

	/** 取消预热 */
	void Cancel();

	/** 获取当前状态 */
	FCesiumDISMapWarmupStatus GetStatus() const { return Status; }

	/** 获取采样视图总数 */
	int32 GetTotalSamples() const { return TotalSamples; }

private:
	void TransitionTo(ECesiumDISMapWarmupState NewState);
	void SetStage(const FString& Stage);
	void Fail(const FString& Message);
	void AdvanceToNextSample();
	void GenerateSampleGrid();

	FCesiumDISMapWarmupStatus Status;
	FCesiumDISWarmupCallbacks Callbacks;
	FCesiumDISMapWarmupSettings Settings;

	int32 TotalSamples = 0;
	int32 CurrentSample = 0;

	float ElapsedSeconds = 0.0f;
	float SettleTimer = 0.0f;
	bool bWasActivityChanged = false;
};
