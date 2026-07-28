// 包含对应的头文件
#include "CesiumDISCameraRigComponent.h"

// 包含 DIS 实体 Actor 头文件
#include "CesiumDISEntityActor.h"
// 包含 Pawn 基类头文件
#include "GameFramework/Pawn.h"
// 包含玩家控制器头文件
#include "GameFramework/PlayerController.h"

// 设置视角模式
void UCesiumDISCameraRigComponent::SetViewMode(APlayerController* PlayerController, ACesiumDISEntityActor* EntityActor, ECesiumDISEntityViewMode NewMode)
{
	// 检查参数有效性
	if (!PlayerController || !EntityActor)
	{
		return;
	}

	// 当从自由飞行模式切换到其他模式时，保存当前视角目标（通常是 Pawn），以便后续恢复
	if (ViewMode == ECesiumDISEntityViewMode::FreeFlying && NewMode != ECesiumDISEntityViewMode::FreeFlying)
	{
		PreviousViewTarget = PlayerController->GetViewTarget();
	}

	// 设置跟踪的实体
	TrackedEntity = EntityActor;
	// 更新视角模式
	ViewMode = NewMode;
	// 通知实体 Actor 应用新的相机视角模式
	EntityActor->ApplyCameraViewMode(NewMode);
	// 使用 0.35 秒的混合过渡将视角切换到实体 Actor
	PlayerController->SetViewTargetWithBlend(EntityActor, 0.35f);
}

// 恢复自由视角
void UCesiumDISCameraRigComponent::RestoreFreeView(APlayerController* PlayerController)
{
	// 检查参数有效性
	if (!PlayerController)
	{
		return;
	}

	// 恢复之前跟踪实体的标签可见性
	if (TrackedEntity.IsValid())
	{
		TrackedEntity->ApplyCameraViewMode(ECesiumDISEntityViewMode::FreeFlying);
	}

	// 切换回自由飞行模式
	ViewMode = ECesiumDISEntityViewMode::FreeFlying;
	// 清除跟踪实体
	TrackedEntity.Reset();

	// 优先恢复之前保存的视角目标（如 GlobeAwareDefaultPawn）
	if (PreviousViewTarget.IsValid())
	{
		PlayerController->SetViewTargetWithBlend(PreviousViewTarget.Get(), 0.35f);
		PreviousViewTarget.Reset();
		return;
	}

	// 后备方案：使用玩家当前的 Pawn 作为视角目标
	if (PlayerController->GetPawn())
	{
		PlayerController->SetViewTargetWithBlend(PlayerController->GetPawn(), 0.35f);
	}
}
