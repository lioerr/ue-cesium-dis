// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含 Actor 组件基类头文件
#include "Components/ActorComponent.h"
// 包含机载相机类型定义头文件
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"
// 包含机载视频流媒体头文件
#include "DIS/AircraftCamera/CesiumDISAircraftVideoStreamer.h"
// 包含生成的反射代码头文件
#include "CesiumDISAircraftCameraComponent.generated.h"

// 前置声明：场景捕获组件 2D
class USceneCaptureComponent2D;
// 前置声明：纹理渲染目标
class UTextureRenderTarget2D;
// 前置声明：场景捕获 2D Actor
class ASceneCapture2D;
// 前置声明：Cesium 相机管理器
class ACesiumCameraManager;

/**
 * 机载相机组件
 * 继承自 UActorComponent，挂载在 DIS 实体 Actor 上
 * 负责管理单个飞机上的相机，包括：
 * - 场景捕获（渲染画面到渲染目标）
 * - 视频流推送（通过 Pixel Streaming 将画面推送到信令服务器）
 * - Cesium LOD 相机注册（确保高精度瓦片加载）
 * - 按需启用/禁用（仅在有预览或订阅者时才捕获）
 */
UCLASS(ClassGroup = (CesiumDIS), meta = (BlueprintSpawnableComponent))
class CESIUM_DIS_API UCesiumDISAircraftCameraComponent : public UActorComponent
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	// 构造函数
	UCesiumDISAircraftCameraComponent();

	// 应用相机配置
	void ApplyConfiguration(const FCesiumDISAircraftCameraSlotDefinition& InConfiguration);
	// 设置相机是否启用
	void SetCameraEnabled(bool bEnabled);
	// 设置预览请求状态
	void SetPreviewRequested(bool bRequested);
	// 设置流订阅者数量
	void SetStreamSubscriberCount(int32 Count);
	// 设置流媒体 ID
	void SetStreamerId(const FString& InStreamerId);

	// 查询相机是否已启用
	bool IsCameraEnabled() const { return bCameraEnabled; }
	// 查询捕获是否处于活跃状态
	bool IsCaptureActive() const;
	// 获取当前配置
	const FCesiumDISAircraftCameraSlotDefinition& GetConfiguration() const { return Configuration; }
	// 获取渲染目标
	UTextureRenderTarget2D* GetRenderTarget() const { return RenderTarget; }
	// 获取场景捕获组件
	USceneCaptureComponent2D* GetSceneCaptureComponent() const { return SceneCapture; }
	// 获取捕获代理 Actor
	ASceneCapture2D* GetCaptureProxyActor() const { return CaptureProxyActor; }
	// 获取流媒体 ID
	const FString& GetStreamerId() const { return StreamerId; }

	// 游戏结束回调
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// 组件销毁回调
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

private:
	// 更新捕获状态（根据需求决定是否捕获）
	void UpdateCaptureState();
	// 确保捕获资源已创建
	void EnsureCaptureResources();
	// 确保渲染目标已创建
	bool EnsureRenderTarget();
	// 确保视频流媒体已创建
	bool EnsureVideoStreamer();
	// 停止视频流媒体
	void StopVideoStreamer();
	// 处理订阅者数量变化
	void HandleSubscriberCountChanged(int32 Count);
	// 应用捕获设置
	void ApplyCaptureSettings();
	// 释放捕获资源
	void ReleaseCaptureResources(bool bReleaseRenderTarget = true);
	// 释放渲染目标
	void ReleaseRenderTarget();
	// 注册 Cesium LOD 捕获相机
	void RegisterCesiumLodCapture();
	// 注销 Cesium LOD 捕获相机
	void UnregisterCesiumLodCapture();

	// 当前相机配置
	FCesiumDISAircraftCameraSlotDefinition Configuration;
	// 当前需求状态
	FCesiumDISAircraftCameraDemand Demand;
	// 流媒体 ID（唯一标识）
	FString StreamerId;
	// 相机是否已启用
	bool bCameraEnabled = false;
	// 是否已报告缺少附件（避免重复日志）
	bool bReportedMissingAttachment = false;
	// 是否已报告缺少相机管理器
	bool bReportedMissingCameraManager = false;
	// 是否正在停止视频流媒体
	bool bStoppingVideoStreamer = false;
	// 视频流媒体启动是否失败
	bool bVideoStreamerStartFailed = false;
	// 视频流媒体对象（独占指针）
	TUniquePtr<FCesiumDISAircraftVideoStreamer> VideoStreamer;

	// 场景捕获组件
	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> SceneCapture;

	// 渲染目标纹理
	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;

	// 捕获代理 Actor（用于场景捕获）
	UPROPERTY(Transient)
	TObjectPtr<ASceneCapture2D> CaptureProxyActor;

	// 已注册的 Cesium 相机管理器列表
	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<ACesiumCameraManager>> RegisteredCameraManagers;
};
