// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含相机类型定义头文件（视角模式枚举等）
#include "CesiumDISCameraTypes.h"
// 包含 Actor 组件基类头文件
#include "Components/ActorComponent.h"
// 包含生成的反射代码头文件
#include "CesiumDISCameraRigComponent.generated.h"

// 前置声明：DIS 实体 Actor 类
class ACesiumDISEntityActor;

/**
 * Cesium DIS 相机控制组件
 * 继承自 UActorComponent，挂载在 DemoManager 上
 * 负责管理相机的视角模式切换（自由飞行 / 聚焦实体）
 * 在切换模式时保存和恢复之前的视角目标
 */
UCLASS(ClassGroup = (CesiumDIS), meta = (BlueprintSpawnableComponent))
class CESIUM_DIS_API UCesiumDISCameraRigComponent : public UActorComponent
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	/**
	 * 设置视角模式
	 * @param PlayerController - 玩家控制器
	 * @param EntityActor - 要聚焦的实体 Actor
	 * @param NewMode - 新的视角模式
	 */
	void SetViewMode(APlayerController* PlayerController, ACesiumDISEntityActor* EntityActor, ECesiumDISEntityViewMode NewMode);

	/**
	 * 恢复自由视角
	 * @param PlayerController - 玩家控制器
	 */
	void RestoreFreeView(APlayerController* PlayerController);

	/**
	 * 获取当前视角模式
	 * @return 返回当前视角模式
	 */
	ECesiumDISEntityViewMode GetViewMode() const { return ViewMode; }

	/** 返回当前跟踪的实体，如果是自由飞行模式则返回 nullptr */
	ACesiumDISEntityActor* GetTrackedEntity() const { return TrackedEntity.Get(); }

#if WITH_DEV_AUTOMATION_TESTS
	/** 测试用：直接设置视角模式 */
	void SetViewModeForTest(ECesiumDISEntityViewMode NewMode) { ViewMode = NewMode; }
	/** 测试用：清除跟踪的实体并重置为自由飞行模式 */
	void ClearTrackedEntityForTest() { TrackedEntity.Reset(); ViewMode = ECesiumDISEntityViewMode::FreeFlying; }
#endif

private:
	// 当前视角模式，默认为自由飞行
	ECesiumDISEntityViewMode ViewMode = ECesiumDISEntityViewMode::FreeFlying;
	// 当前跟踪的实体 Actor（弱引用，避免阻止实体被销毁）
	TWeakObjectPtr<ACesiumDISEntityActor> TrackedEntity;
	// 进入聚焦模式前的视角目标（通常是玩家的 Pawn），用于恢复自由视角
	TWeakObjectPtr<AActor> PreviousViewTarget;
};
