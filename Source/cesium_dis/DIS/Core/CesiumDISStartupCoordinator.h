#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DIS/Maps/CesiumDISMapWarmupController.h"
#include "CesiumDISStartupCoordinator.generated.h"

class ACesiumDISMapRuntime;
class UCesiumDISMapSessionSubsystem;
class FCesiumDISMapConfigRepository;
class UCesiumDISCaptureHttpSubsystem;

/**
 * 启动协调器。
 * 放置在每个关卡中，根据关卡名称执行不同的启动逻辑。
 * - MapSelection 关卡：显示地图选择 UI
 * - Main 关卡：游戏模式，初始化地图运行时和 DIS
 * - CameraMode 关卡：相机模式，初始化地图运行时和预热
 */
UCLASS()
class CESIUM_DIS_API ACesiumDISStartupCoordinator : public AActor
{
	GENERATED_BODY()

public:
	ACesiumDISStartupCoordinator();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** 处理选择关卡 */
	void HandleSelectionLevel();

	/** 处理游戏模式 */
	void HandleGameMode();

	/** 处理相机模式 */
	void HandleCameraMode();

	/** 返回地图选择关卡 */
	void ReturnToSelection();

	/** 预热回调 */
	void OnWarmupTick(float DeltaSeconds);
	void OnWarmupCancel();

	/** 当前关卡名称 */
	FString GetCurrentLevelName() const;

	/** 运行时地图 Actor */
	UPROPERTY(Transient)
	TObjectPtr<ACesiumDISMapRuntime> MapRuntime;

	/** 预热控制器 */
	TSharedPtr<FCesiumDISMapWarmupController> WarmupController;

	/** 配置仓库 */
	TSharedPtr<FCesiumDISMapConfigRepository> Repository;

	/** 是否已初始化 */
	bool bInitialized = false;
};
