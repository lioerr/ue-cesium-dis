// 包含对应的头文件
#include "CesiumDISCaptureCameraActor.h"
// 包含 Cesium 地球锚点组件头文件
#include "CesiumGlobeAnchorComponent.h"
// 包含场景捕获组件 2D 头文件
#include "Components/SceneCaptureComponent2D.h"
// 包含纹理渲染目标头文件
#include "Engine/TextureRenderTarget2D.h"

// 构造函数
ACesiumDISCaptureCameraActor::ACesiumDISCaptureCameraActor()
{
	// 禁用 Tick（不需要每帧更新）
	PrimaryActorTick.bCanEverTick = false;
	// 在游戏中隐藏此 Actor
	SetActorHiddenInGame(true);
	// 禁用碰撞
	SetActorEnableCollision(false);

	// 创建场景捕获组件并设为根组件
	SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCapture"));
	SetRootComponent(SceneCapture);
	SceneCapture->bCaptureEveryFrame = false;           // 不每帧自动捕获
	SceneCapture->bCaptureOnMovement = false;            // 不在移动时自动捕获
	SceneCapture->bAlwaysPersistRenderingState = true;   // 始终保持渲染状态
	SceneCapture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;  // 渲染场景图元
	SceneCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;  // 捕获最终 LDR 颜色
	SceneCapture->ShowFlags.SetTemporalAA(false);       // 禁用 TAA（避免捕获时模糊）
	SceneCapture->MaxViewDistanceOverride = 1.0e8f;     // 最大视距覆盖（极远）

	// 创建 Cesium 地球锚点组件
	GlobeAnchor = CreateDefaultSubobject<UCesiumGlobeAnchorComponent>(TEXT("CesiumGlobeAnchor"));
	GlobeAnchor->SetAdjustOrientationForGlobeWhenMoving(false);  // 移动时不自动调整地球朝向
	GlobeAnchor->SetTeleportWhenUpdatingTransform(true);          // 更新变换时使用传送模式
}

// 确保渲染目标存在且尺寸正确
void ACesiumDISCaptureCameraActor::EnsureRenderTarget(int32 Width, int32 Height)
{
	// 如果渲染目标不存在或尺寸不匹配
	if (!RenderTarget || RenderTarget->SizeX != Width || RenderTarget->SizeY != Height)
	{
		// 创建新的渲染目标
		RenderTarget = NewObject<UTextureRenderTarget2D>(this);
		// 初始化为指定尺寸和格式（BGRA8）
		RenderTarget->InitCustomFormat(Width, Height, PF_B8G8R8A8, false);
		// 立即更新资源
		RenderTarget->UpdateResourceImmediate(true);
	}
	// 设置场景捕获的目标纹理
	SceneCapture->TextureTarget = RenderTarget;
}

// 设置捕获姿态
void ACesiumDISCaptureCameraActor::SetCapturePose(const FVector& WorldLocation, const FRotator& WorldRotation, float HorizontalFovDegrees)
{
	// 不在此处覆盖 Actor 变换 — GlobeAnchor 管理 LLH/ESU 位姿
	(void)WorldLocation;    // 未使用：位置由 GlobeAnchor 管理
	(void)WorldRotation;    // 未使用：旋转由 GlobeAnchor 管理
	// 仅设置水平视场角
	SceneCapture->FOVAngle = HorizontalFovDegrees;
}

// 启用/禁用流式捕获
void ACesiumDISCaptureCameraActor::SetStreamingCaptureEnabled(bool bEnabled)
{
	if (SceneCapture)
	{
		// 设置是否每帧自动捕获
		SceneCapture->bCaptureEveryFrame = bEnabled;
	}
}

// 立即捕获一帧
void ACesiumDISCaptureCameraActor::CaptureNow()
{
	if (SceneCapture)
	{
		// 执行场景捕获
		SceneCapture->CaptureScene();
	}
}
