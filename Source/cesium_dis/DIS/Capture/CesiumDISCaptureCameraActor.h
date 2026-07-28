// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含 Actor 基类头文件
#include "GameFramework/Actor.h"
// 包含生成的反射代码头文件
#include "CesiumDISCaptureCameraActor.generated.h"

// 前置声明：Cesium 地球锚点组件
class UCesiumGlobeAnchorComponent;
// 前置声明：场景捕获组件 2D
class USceneCaptureComponent2D;
// 前置声明：纹理渲染目标
class UTextureRenderTarget2D;

/**
 * 截图相机 Actor
 * 用于在指定地理位置和姿态下捕获场景画面
 * 包含 Cesium 地球锚点组件（用于地理坐标定位）和场景捕获组件（用于渲染画面）
 */
UCLASS()
class CESIUM_DIS_API ACesiumDISCaptureCameraActor : public AActor
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	// 构造函数
	ACesiumDISCaptureCameraActor();

	/**
	 * 确保渲染目标存在且尺寸正确
	 * @param Width - 图像宽度（像素）
	 * @param Height - 图像高度（像素）
	 */
	void EnsureRenderTarget(int32 Width, int32 Height);

	/**
	 * 设置捕获姿态（位置、旋转和 FOV）
	 * 注意：位置和旋转由 GlobeAnchor 管理，此函数仅设置 FOV
	 * @param WorldLocation - 世界位置（未使用，由 GlobeAnchor 管理）
	 * @param WorldRotation - 世界旋转（未使用，由 GlobeAnchor 管理）
	 * @param HorizontalFovDegrees - 水平视场角（度）
	 */
	void SetCapturePose(const FVector& WorldLocation, const FRotator& WorldRotation, float HorizontalFovDegrees);

	/**
	 * 启用/禁用流式捕获（每帧捕获）
	 * @param bEnabled - true 启用每帧捕获，false 禁用
	 */
	void SetStreamingCaptureEnabled(bool bEnabled);

	/**
	 * 立即捕获一帧场景
	 */
	void CaptureNow();

	/**
	 * 获取渲染目标
	 * @return 返回渲染目标纹理
	 */
	UTextureRenderTarget2D* GetRenderTarget() const { return RenderTarget; }

	/**
	 * 获取地球锚点组件
	 * @return 返回 Cesium 地球锚点组件
	 */
	UCesiumGlobeAnchorComponent* GetGlobeAnchor() const { return GlobeAnchor; }

protected:
	// Cesium 地球锚点组件（用于经纬高坐标定位）
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCesiumGlobeAnchorComponent> GlobeAnchor;

	// 场景捕获组件 2D（用于渲染场景到渲染目标）
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneCaptureComponent2D> SceneCapture;

	// 渲染目标纹理（存储捕获的画面）
	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;
};
