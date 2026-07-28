// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含截图类型定义头文件
#include "CesiumDISCaptureTypes.h"
// 包含 Object 基类头文件
#include "UObject/Object.h"
// 包含生成的反射代码头文件
#include "CesiumDISCaptureService.generated.h"

// 前置声明：截图相机 Actor
class ACesiumDISCaptureCameraActor;
// 前置声明：Cesium 地理参考 Actor
class ACesiumGeoreference;
// 前置声明：纹理渲染目标
class UTextureRenderTarget2D;

/**
 * Cesium DIS 截图服务类
 * 负责执行实际的场景截图操作
 * 包括：定位截图相机、设置 Cesium LOD 相机、捕获场景、编码图像
 */
UCLASS()
class CESIUM_DIS_API UCesiumDISCaptureService : public UObject
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	/** 必须在游戏线程执行。设置位姿 + Cesium LOD 相机 + 立即截图（无等待） */
	FCesiumDISCaptureResult Capture(UWorld* World, const FCesiumDISCaptureRequest& Request);

	/** 必须在游戏线程执行。设置 Actor 位姿并注册/更新 Cesium 附加相机用于瓦片 LOD */
	bool PrepareView(UWorld* World, const FCesiumDISCaptureRequest& Request, FString& OutError);

	/** 必须在游戏线程执行。CaptureScene + 使用上次 PrepareView 的位姿/尺寸编码图像 */
	FCesiumDISCaptureResult CaptureFrame(UWorld* World, const FCesiumDISCaptureRequest& Request);

private:
	// 截图相机 Actor
	UPROPERTY(Transient)
	TObjectPtr<ACesiumDISCaptureCameraActor> CaptureActor;

	// Cesium 附加相机 ID（用于瓦片 LOD）
	int32 CesiumCameraId = INDEX_NONE;
	// 上次合并后的请求参数
	FCesiumDISCaptureRequest LastMerged;

	// 解析地理参考 Actor
	ACesiumGeoreference* ResolveGeoreference(UWorld* World) const;
	// 确保截图相机 Actor 已创建
	bool EnsureCaptureActor(UWorld* World, FString& OutError);
	// 更新 Cesium LOD 相机
	void UpdateCesiumLodCamera(UWorld* World, float HorizontalFovDegrees);
	/**
	 * 将渲染目标编码为图像字节
	 * @param RT - 渲染目标纹理
	 * @param Format - 图像格式
	 * @param JpegQuality - JPEG 质量
	 * @param OutBytes - 输出图像字节数组
	 * @param OutContentType - 输出内容类型
	 * @param OutError - 输出错误信息
	 * @return 编码成功返回 true
	 */
	bool EncodeRenderTarget(
		UTextureRenderTarget2D* RT,
		ECesiumDISCaptureImageFormat Format,
		int32 JpegQuality,
		TArray<uint8>& OutBytes,
		FString& OutContentType,
		FString& OutError) const;
};
