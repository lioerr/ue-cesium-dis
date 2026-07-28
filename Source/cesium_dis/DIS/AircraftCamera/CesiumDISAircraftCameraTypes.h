// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含生成的反射代码头文件
#include "CesiumDISAircraftCameraTypes.generated.h"

/**
 * 机载相机全局设置结构体
 * 定义飞机上安装的相机的默认配置参数
 * 包括相对位置、旋转、分辨率、帧率、视场角、码率等
 */
USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISAircraftCameraSettings
{
	// 生成反射代码宏
	GENERATED_BODY()

	// 相机相对于飞机的安装位置（米），默认在飞机下方2米
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FVector RelativeLocationMeters = FVector(0.0, 0.0, -2.0);

	// 相机相对于飞机的旋转角度，默认俯视（Pitch=90度）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FRotator RelativeRotation = FRotator(90.0, 0.0, 0.0);

	// 相机局部坐标系轴修正旋转（用于对齐不同坐标系的轴向）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FRotator CameraLocalAxisCorrection = FRotator::ZeroRotator;

	// 画面宽度（像素），默认1280
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 Width = 1280;

	// 画面高度（像素），默认720
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 Height = 720;

	// 帧率（FPS），默认30
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 FrameRate = 30;

	// 水平视场角（度），默认70
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	float HorizontalFovDegrees = 70.0f;

	// 视频编码码率（Kbps），默认4000
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 BitrateKbps = 4000;

	// 最大同时启用的相机数量，默认4
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 MaxActiveCameras = 4;

	// 最大流订阅者数量，默认8
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 MaxStreamSubscribers = 8;

	/** Pixel Streaming 信令服务器地址（不含协议前缀） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera|WebRTC")
	FString SignallingAddress = TEXT("127.0.0.1");

	/** Pixel Streaming 信令服务器 WebSocket 端口 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera|WebRTC")
	int32 SignallingPort = 8888;

	// 数据清理和校验
	void Sanitize();
	// 生成信令服务器 WebSocket URL
	FString MakeSignallingServerURL() const;
};

/**
 * 机载相机参数覆盖结构体
 * 用于为特定实体单独覆盖全局设置中的某些参数
 * 每个参数都有一个对应的 bOverride 标志
 */
USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISAircraftCameraOverrides
{
	// 生成反射代码宏
	GENERATED_BODY()

	// ===== 相对位置覆盖 =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideRelativeLocationMeters = false;       // 是否覆盖相对位置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FVector RelativeLocationMeters = FVector(0.0, 0.0, -2.0);  // 覆盖值

	// ===== 相对旋转覆盖 =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideRelativeRotation = false;              // 是否覆盖相对旋转
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FRotator RelativeRotation = FRotator(90.0, 0.0, 0.0);  // 覆盖值

	// ===== 轴修正覆盖 =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideCameraLocalAxisCorrection = false;     // 是否覆盖轴修正
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	FRotator CameraLocalAxisCorrection = FRotator::ZeroRotator;  // 覆盖值

	// ===== 画面宽度覆盖 =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideWidth = false;                         // 是否覆盖宽度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 Width = 1280;                                  // 覆盖值

	// ===== 画面高度覆盖 =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideHeight = false;                        // 是否覆盖高度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 Height = 720;                                  // 覆盖值

	// ===== 帧率覆盖 =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideFrameRate = false;                     // 是否覆盖帧率
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 FrameRate = 30;                                // 覆盖值

	// ===== 视场角覆盖 =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideHorizontalFovDegrees = false;          // 是否覆盖视场角
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	float HorizontalFovDegrees = 70.0f;                  // 覆盖值

	// ===== 码率覆盖 =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideBitrateKbps = false;                   // 是否覆盖码率
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 BitrateKbps = 4000;                            // 覆盖值

	// ===== 最大相机数覆盖 =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideMaxActiveCameras = false;              // 是否覆盖最大相机数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 MaxActiveCameras = 4;                          // 覆盖值

	// ===== 最大订阅数覆盖 =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	bool bOverrideMaxStreamSubscribers = false;          // 是否覆盖最大订阅数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft Camera")
	int32 MaxStreamSubscribers = 8;                      // 覆盖值
};

/**
 * 机载相机最终配置结构体
 * 继承自 FCesiumDISAircraftCameraSettings，表示合并后的最终配置
 */
USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISAircraftCameraConfig : public FCesiumDISAircraftCameraSettings
{
	// 生成反射代码宏
	GENERATED_BODY()

	/**
	 * 将全局默认设置与实体级覆盖合并为最终配置
	 * @param Defaults - 全局默认设置
	 * @param Overrides - 实体级覆盖
	 * @return 返回合并后的最终配置
	 */
	static FCesiumDISAircraftCameraConfig Merge(
		const FCesiumDISAircraftCameraSettings& Defaults,
		const FCesiumDISAircraftCameraOverrides& Overrides);

	/**
	 * 根据飞机变换和相机配置计算相机的挂载变换
	 * @param AircraftTransform - 飞机的世界变换
	 * @param Config - 相机配置
	 * @return 返回相机的世界变换
	 */
	static FTransform MakeMountedTransform(
		const FTransform& AircraftTransform,
		const FCesiumDISAircraftCameraConfig& Config);
};

/**
 * 机载相机需求状态结构体
 * 跟踪某个实体的相机是否被请求预览或有流订阅者
 */
USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISAircraftCameraDemand
{
	// 生成反射代码宏
	GENERATED_BODY()

	// 是否请求了预览（在 UI 面板中显示相机画面）
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aircraft Camera")
	bool bPreviewRequested = false;

	// 当前流订阅者数量
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aircraft Camera")
	int32 StreamSubscriberCount = 0;

	// 设置预览请求状态
	void SetPreviewRequested(bool bRequested) { bPreviewRequested = bRequested; }
	// 设置流订阅者数量
	void SetStreamSubscriberCount(int32 Count) { StreamSubscriberCount = FMath::Max(0, Count); }
	// 相机是否处于活跃状态（有预览请求或订阅者）
	bool IsActive() const { return bPreviewRequested || StreamSubscriberCount > 0; }
};
