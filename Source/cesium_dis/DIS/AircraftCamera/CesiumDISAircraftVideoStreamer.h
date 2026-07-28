// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"

// 前置声明：纹理渲染目标
class UTextureRenderTarget2D;

/**
 * 机载视频流媒体类
 * 负责将相机捕获的画面通过 Pixel Streaming 推送到信令服务器
 * 使用 WebRTC 协议进行实时视频传输
 * 该类是非 UObject 的普通 C++ 类，通过 PImpl 模式隐藏实现细节
 */
class CESIUM_DIS_API FCesiumDISAircraftVideoStreamer
{
public:
	/**
	 * 构造函数
	 * @param InStreamerId - 流媒体唯一标识 ID
	 */
	explicit FCesiumDISAircraftVideoStreamer(FString InStreamerId);
	// 析构函数
	~FCesiumDISAircraftVideoStreamer();

	/**
	 * 检查是否可以启动流媒体
	 * @param RenderTarget - 渲染目标纹理
	 * @return 可以启动返回 true
	 */
	static bool CanStart(UTextureRenderTarget2D* RenderTarget);

	/**
	 * 启动视频流推送
	 * @param RenderTarget - 渲染目标纹理（画面来源）
	 * @param FrameRate - 帧率（FPS）
	 * @param BitrateKbps - 码率（Kbps）
	 * @param SignallingServerURL - 信令服务器 WebSocket URL
	 * @param OutError - 输出错误信息
	 * @return 启动成功返回 true
	 */
	bool Start(
		UTextureRenderTarget2D* RenderTarget,
		int32 FrameRate,
		int32 BitrateKbps,
		const FString& SignallingServerURL,
		FString& OutError);

	// 停止视频流推送
	void Stop();

	// 查询是否正在推送流
	bool IsStreaming() const;

	/**
	 * 设置最大订阅者数量
	 * @param MaxSubscribers - 最大订阅者数
	 */
	void SetMaxSubscribers(int32 MaxSubscribers);

	/**
	 * 设置订阅者数量变化回调
	 * @param InCallback - 回调函数
	 */
	void SetSubscriberCountChanged(TFunction<void(int32)> InCallback);

private:
	// PImpl 模式：前置声明实现结构体
	struct FImpl;
	// 实现结构体的独占指针
	TUniquePtr<FImpl> Impl;
};
