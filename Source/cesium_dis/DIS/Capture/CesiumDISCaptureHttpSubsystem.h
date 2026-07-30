// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含截图类型定义头文件
#include "CesiumDISCaptureTypes.h"
// 包含 Ticker 头文件，用于定时器回调
#include "Containers/Ticker.h"
// 包含世界头文件
#include "Engine/World.h"
// 包含 HTTP 请求处理器头文件
#include "HttpRequestHandler.h"
// 包含 HTTP 路由句柄头文件
#include "HttpRouteHandle.h"
// 包含游戏实例子系统基类头文件
#include "Subsystems/GameInstanceSubsystem.h"
// 包含生成的反射代码头文件
#include "CesiumDISCaptureHttpSubsystem.generated.h"

// 前置声明：HTTP 路由器接口
class IHttpRouter;
// 前置声明：截图服务类
class UCesiumDISCaptureService;
// 前置声明：HTTP 服务器请求结构体
struct FHttpServerRequest;
// 前置声明：HTTP 服务器响应结构体
struct FHttpServerResponse;

/** 相机就绪状态提供者接口（由相机模式协调器实现） */
class CESIUM_DIS_API ICesiumDISCaptureReadinessProvider
{
public:
	virtual ~ICesiumDISCaptureReadinessProvider() = default;
	virtual bool IsCaptureReady() const = 0;
	virtual FString GetMode() const = 0;
	virtual FString GetMapId() const = 0;
	virtual FString GetMapName() const = 0;
	virtual FString GetStage() const = 0;
	virtual float GetProgress() const = 0;
	virtual FString GetMessage() const = 0;
};

/**
 * Cesium DIS 截图 HTTP 子系统
 * 继承自 UGameInstanceSubsystem，提供 HTTP 接口接收截图请求
 * 通过内嵌 HTTP 服务器监听请求，将截图请求转发给截图服务执行
 * 支持等待 Cesium 瓦片加载完成后再截图（Settle 机制）
 */
UCLASS()
class CESIUM_DIS_API UCesiumDISCaptureHttpSubsystem : public UGameInstanceSubsystem
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	// 子系统初始化
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	// 子系统反初始化
	virtual void Deinitialize() override;

	// 是否正在关闭
	bool IsShuttingDown();
	// 释放截图忙状态
	void ReleaseCaptureBusy();

	/**
	 * 创建 JSON 错误响应
	 * @param HttpStatus - HTTP 状态码
	 * @param Message - 错误信息
	 * @return 返回 HTTP 响应
	 */
	static TUniquePtr<FHttpServerResponse> MakeJsonError(int32 HttpStatus, const FString& Message);

	/**
	 * 创建截图成功响应
	 * @param Result - 截图结果
	 * @return 返回包含图像数据的 HTTP 响应
	 */
	static TUniquePtr<FHttpServerResponse> MakeCaptureResponse(const FCesiumDISCaptureResult& Result);

	/** 设置就绪提供者（相机模式启动时调用） */
	void SetReadinessProvider(TSharedPtr<ICesiumDISCaptureReadinessProvider> Provider) { ReadinessProvider = Provider; }
	/** 清除就绪提供者 */
	void ClearReadinessProvider() { ReadinessProvider = nullptr; }

	/** 构建 /camera/status JSON 响应 */
	static TUniquePtr<FHttpServerResponse> MakeCameraStatusResponse(const ICesiumDISCaptureReadinessProvider& Provider);
	/** 构建预热中 503 响应 */
	static TUniquePtr<FHttpServerResponse> MakeWarmingUpResponse(const ICesiumDISCaptureReadinessProvider& Provider);

private:
	/**
	 * 待处理的截图请求结构体
	 */
	struct FPendingCapture
	{
		FHttpResultCallback OnComplete;        // HTTP 完成回调
		FCesiumDISCaptureRequest Request;      // 截图请求参数
		TWeakObjectPtr<UWorld> World;          // 目标世界（弱引用）
		float SettleSeconds = 0.0f;            // 等待瓦片加载的停留时间（秒）
		float ElapsedSeconds = 0.0f;           // 已等待的时间（秒）
		bool bPrepared = false;                // 是否已准备好视图
	};

	// 世界初始化回调
	void OnPostWorldInit(UWorld* World, const UWorld::InitializationValues IVS);
	// 世界清理回调
	void OnWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);
	// 重试启动 HTTP 服务器的 Tick 回调
	bool TickRetryStart(float DeltaTime);
	// 待处理截图的 Tick 回调（等待 Settle 时间后执行截图）
	bool TickPendingCapture(float DeltaTime);
	// 取消待处理的截图
	void CancelPendingCapture(int32 HttpStatus, const FString& Message);

	// 尝试启动 HTTP 服务器
	void TryStartHttp(UWorld* World);
	/** 停止 HTTP 服务器
	 * @param bPermanent - 为 true（Deinitialize）时拒绝新请求；世界清理时为 false 允许重启
	 */
	void StopHttp(bool bPermanent);

	// 处理截图 HTTP 请求
	bool HandleCaptureRequest(const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete);
	// 处理 /camera/status 请求
	bool HandleCameraStatusRequest(const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete);
	// 开始延迟截图（等待 Settle 时间）
	void BeginDeferredCapture(const FCesiumDISCaptureRequest& Request, UWorld* World, float SettleSeconds, const FHttpResultCallback& OnComplete);

	/** 解析截图请求 */
	static bool ParseCaptureRequest(const FHttpServerRequest& Request, FCesiumDISCaptureRequest& OutRequest, FString& OutError);
	/** 检查请求是否来自本机回环 */
	static bool IsLoopbackPeer(const FHttpServerRequest& Request);
	/** 解析游戏世界 */
	static UWorld* ResolveGameWorld();

	// 截图服务对象
	UPROPERTY(Transient)
	TObjectPtr<UCesiumDISCaptureService> Service = nullptr;

	// 相机就绪状态提供者（相机模式启动时设置）
	TSharedPtr<ICesiumDISCaptureReadinessProvider> ReadinessProvider;

	// HTTP 路由器
	TSharedPtr<IHttpRouter> HttpRouter;
	// HTTP 路由句柄
	FHttpRouteHandle RouteHandle;
	// /camera/status 路由句柄
	FHttpRouteHandle StatusRouteHandle;
	// 监听端口
	int32 ListeningPort = 0;
	// 是否正在监听
	bool bListening = false;
	// 忙状态计数器（原子操作）
	int32 bBusy = 0;
	// 关闭状态计数器（原子操作）
	int32 bShuttingDown = 0;

	// 待处理的截图请求
	TUniquePtr<FPendingCapture> PendingCapture;

	// 世界初始化委托句柄
	FDelegateHandle PostWorldInitHandle;
	// 世界清理委托句柄
	FDelegateHandle WorldCleanupHandle;
	// HTTP 重试 Ticker 句柄
	FTSTicker::FDelegateHandle TickerHandle;
	// 截图等待 Ticker 句柄
	FTSTicker::FDelegateHandle CaptureTickerHandle;
};
