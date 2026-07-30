// 包含对应的头文件
#include "DIS/AircraftCamera/CesiumDISAircraftVideoStreamer.h"

// 包含异步任务执行相关头文件，用于 AsyncTask 在游戏线程上执行回调
#include "Async/Async.h"
// 包含纹理渲染目标 2D 头文件，作为 Pixel Streaming 的视频输入源
#include "Engine/TextureRenderTarget2D.h"
// 包含 Pixel Streaming 模块接口头文件，用于创建和管理流媒体实例
#include "IPixelStreamingModule.h"
// 包含 Pixel Streaming 流媒体接口头文件，用于控制单个流媒体的参数与生命周期
#include "IPixelStreamingStreamer.h"
// 包含模块管理器头文件，用于按名称加载引擎模块
#include "Modules/ModuleManager.h"
// 包含 Pixel Streaming 委托头文件，用于监听播放器连接/断开事件
#include "PixelStreamingDelegates.h"
#include "PixelStreamingVideoInputRHI.h"
#include "PixelCaptureInputFrameRHI.h"
#include "RenderingThread.h"
#include "TextureResource.h"

// Pixel Streaming / Windows 头文件中定义了 OPAQUE 宏（来自 wingdi.h）。
// 当 Pixel Streaming 和 Cesium Gltf 在同一个 unity 编译单元中一起编译时，
// 该宏会破坏 CesiumGltf::Material::AlphaMode::OPAQUE 枚举值的编译。
// 因此在这里取消 OPAQUE 宏的定义，避免冲突。
#ifdef OPAQUE
#undef OPAQUE
#endif

// 定义静态日志分类，用于在输出日志中标记本文件产生的日志消息
DEFINE_LOG_CATEGORY_STATIC(LogCesiumDISAircraftVideoStreamer, Log, All);

namespace
{
/**
 * UE 5.7 内置的 FPixelStreamingVideoInputRenderTarget 只检查 Target 指针，
 * 却会无条件解引用 Target->GetResource()。RenderTarget 在相机关闭、重建或
 * GC 期间可能暂时没有资源，导致渲染线程访问地址 0x28。
 */
class FCesiumDISSafeRenderTargetVideoInput final
	: public FPixelStreamingVideoInputRHI
{
public:
	static TSharedPtr<FCesiumDISSafeRenderTargetVideoInput> Create(
		UTextureRenderTarget2D* InTarget)
	{
		return MakeShared<FCesiumDISSafeRenderTargetVideoInput>(InTarget);
	}

	explicit FCesiumDISSafeRenderTargetVideoInput(UTextureRenderTarget2D* InTarget)
		: Target(InTarget)
		, DelegateHandle(FCoreDelegates::OnEndFrameRT.AddRaw(
			this,
			&FCesiumDISSafeRenderTargetVideoInput::OnEndFrameRenderThread))
	{
	}

	virtual ~FCesiumDISSafeRenderTargetVideoInput() override
	{
		FCoreDelegates::OnEndFrameRT.Remove(DelegateHandle);
	}

	virtual FString ToString() override
	{
		return TEXT("a safe Render Target");
	}

private:
	void OnEndFrameRenderThread()
	{
		if (!Target)
		{
			return;
		}

		FTextureResource* Resource = Target->GetResource();
		if (!Resource)
		{
			return;
		}

		if (FTextureRHIRef Texture = Resource->GetTexture2DRHI())
		{
			OnFrame(FPixelCaptureInputFrameRHI(Texture));
		}
	}

	// 生命周期由相机组件的 UPROPERTY 保证；Stop() 会在释放资源前刷新渲染命令。
	UTextureRenderTarget2D* Target = nullptr;
	FDelegateHandle DelegateHandle;
};
}

// ============================ PImpl 实现结构体 ============================
// 使用 PImpl（Pointer to Implementation）模式，将实现细节隐藏在 .cpp 文件中，
// 头文件只需前置声明 FImpl，减少头文件依赖并加快编译速度。
struct FCesiumDISAircraftVideoStreamer::FImpl
{
	// 构造函数，初始化流媒体唯一标识 ID
	// @param InStreamerId - 流媒体标识符，通常格式为 "aircraft-<实体ID>"
	explicit FImpl(FString InStreamerId)
		: StreamerId(MoveTemp(InStreamerId))  // 使用移动语义避免字符串拷贝
	{
	}

	// 绑定 Pixel Streaming 播放器连接/断开事件的委托
	void BindPlayerDelegates()
	{
		// 获取 Pixel Streaming 全局委托单例
		UPixelStreamingDelegates* Delegates =
			UPixelStreamingDelegates::GetPixelStreamingDelegates();
		// 如果委托单例不可用（模块未正确加载），直接返回
		if (!Delegates)
		{
			return;
		}

		// 注册"新播放器连接"事件回调，当有新客户端连接时触发 OnPlayerConnected
		NewConnectionHandle = Delegates->OnNewConnectionNative.AddRaw(
			this,
			&FImpl::OnPlayerConnected);
		// 注册"播放器断开连接"事件回调，当客户端断开时触发 OnPlayerDisconnected
		ClosedConnectionHandle = Delegates->OnClosedConnectionNative.AddRaw(
			this,
			&FImpl::OnPlayerDisconnected);
		// 注册"所有连接都已关闭"事件回调，当最后一个客户端断开时触发 OnAllPlayersDisconnected
		AllConnectionsClosedHandle =
			Delegates->OnAllConnectionsClosedNative.AddRaw(
				this,
				&FImpl::OnAllPlayersDisconnected);
	}

	// 解绑之前注册的 Pixel Streaming 播放器事件委托
	void UnbindPlayerDelegates()
	{
		// 获取 Pixel Streaming 全局委托单例
		UPixelStreamingDelegates* Delegates =
			UPixelStreamingDelegates::GetPixelStreamingDelegates();
		// 如果委托单例可用，则逐一移除之前注册的回调
		if (Delegates)
		{
			// 移除"新连接"回调
			Delegates->OnNewConnectionNative.Remove(NewConnectionHandle);
			// 移除"连接关闭"回调
			Delegates->OnClosedConnectionNative.Remove(ClosedConnectionHandle);
			// 移除"全部连接关闭"回调
			Delegates->OnAllConnectionsClosedNative.Remove(
				AllConnectionsClosedHandle);
		}

		// 重置委托句柄，使其变为无效状态
		NewConnectionHandle.Reset();
		ClosedConnectionHandle.Reset();
		AllConnectionsClosedHandle.Reset();
	}

	// 播放器连接事件回调
	// @param ConnectedStreamerId - 发生连接的流媒体 ID
	// @param PlayerId - 连接的播放器唯一标识
	// @param bQualityController - 是否为质量控制者（未使用）
	void OnPlayerConnected(
		FString ConnectedStreamerId,
		FPixelStreamingPlayerId PlayerId,
		bool /*bQualityController*/)
	{
		// 如果连接的流媒体 ID 与本流媒体不匹配，或者该播放器已在已连接列表中，则忽略
		if (ConnectedStreamerId != StreamerId ||
			ConnectedPlayers.Contains(PlayerId))
		{
			return;
		}

		// 检查是否已达到最大订阅者数量限制
		if (ConnectedPlayers.Num() >= MaxSubscribers)
		{
			// 从流媒体 ID 中提取实体 ID（去掉 "aircraft-" 前缀）
			const FString EntityId = StreamerId.StartsWith(TEXT("aircraft-"))
				? StreamerId.Mid(9)  // "aircraft-" 长度为 9，从第 10 个字符开始截取
				: StreamerId;        // 如果没有前缀，直接使用完整 ID
			// 输出警告日志，记录拒绝连接的原因
			UE_LOG(
				LogCesiumDISAircraftVideoStreamer,
				Warning,
				TEXT("Rejecting Pixel Streaming player '%s': entityId='%s', streamerId='%s' reached MaxStreamSubscribers=%d."),
				*PlayerId,
				*EntityId,
				*StreamerId,
				MaxSubscribers);
			// 如果流媒体实例存在，则踢掉该播放器
			if (Streamer)
			{
				Streamer->KickPlayer(PlayerId);
			}
			return;  // 拒绝连接，直接返回
		}

		// 将新连接的播放器添加到已连接集合中
		ConnectedPlayers.Add(PlayerId);
		// 通知外部订阅者数量已变化
		NotifySubscriberCountChanged();
	}

	// 播放器断开连接事件回调
	// @param DisconnectedStreamerId - 发生断开的流媒体 ID
	// @param PlayerId - 断开的播放器唯一标识
	// @param bWasQualityController - 该播放器之前是否为质量控制者（未使用）
	void OnPlayerDisconnected(
		FString DisconnectedStreamerId,
		FPixelStreamingPlayerId PlayerId,
		bool /*bWasQualityController*/)
	{
		// 如果断开的流媒体 ID 匹配本流媒体，且成功从已连接列表中移除了该播放器
		if (DisconnectedStreamerId == StreamerId &&
			ConnectedPlayers.Remove(PlayerId) > 0)
		{
			// 通知外部订阅者数量已变化
			NotifySubscriberCountChanged();
		}
	}

	// 所有播放器都已断开连接事件回调
	// @param DisconnectedStreamerId - 发生全部断开的流媒体 ID
	void OnAllPlayersDisconnected(FString DisconnectedStreamerId)
	{
		// 如果断开的流媒体 ID 匹配本流媒体，且已连接列表非空
		if (DisconnectedStreamerId == StreamerId &&
			!ConnectedPlayers.IsEmpty())
		{
			// 清空已连接播放器列表
			ConnectedPlayers.Reset();
			// 通知外部订阅者数量已变化（变为 0）
			NotifySubscriberCountChanged();
		}
	}

	// 通知外部订阅者数量已发生变化
	void NotifySubscriberCountChanged() const
	{
		// 如果没有设置订阅者数量变化回调函数，则直接返回
		if (!SubscriberCountChanged)
		{
			return;
		}

		// 获取当前已连接的订阅者数量
		const int32 SubscriberCount = ConnectedPlayers.Num();
		// 如果当前在游戏线程中，直接调用回调
		if (IsInGameThread())
		{
			SubscriberCountChanged(SubscriberCount);
			return;
		}

		// 如果不在游戏线程中，则将回调投递到游戏线程异步执行
		// 复制回调函数对象以确保在异步上下文中安全使用
		const TFunction<void(int32)> Callback = SubscriberCountChanged;
		// 在游戏线程上异步执行回调
		AsyncTask(
			ENamedThreads::GameThread,
			[Callback, SubscriberCount]()
			{
				Callback(SubscriberCount);
			});
	}

	// ===== 成员变量 =====

	// 流媒体唯一标识 ID，用于区分不同的飞机视频流
	FString StreamerId;
	// 最大允许的订阅者（观看者）数量，默认为 1
	int32 MaxSubscribers = 1;
	// 订阅者数量变化回调函数，由外部设置
	TFunction<void(int32)> SubscriberCountChanged;
	// 已连接播放器 ID 集合，使用 TSet 去重
	TSet<FPixelStreamingPlayerId> ConnectedPlayers;
	// Pixel Streaming 流媒体实例的共享指针
	TSharedPtr<IPixelStreamingStreamer> Streamer;
	// 渲染目标视频输入的共享指针，将 RenderTarget 包装为 Pixel Streaming 可用的视频源
	TSharedPtr<FPixelStreamingVideoInput> VideoInput;
	// "新连接"事件委托句柄，用于后续解绑
	FDelegateHandle NewConnectionHandle;
	// "连接关闭"事件委托句柄，用于后续解绑
	FDelegateHandle ClosedConnectionHandle;
	// "全部连接关闭"事件委托句柄，用于后续解绑
	FDelegateHandle AllConnectionsClosedHandle;
};

// ============================ 公共接口实现 ============================

// 构造函数：初始化 PImpl 实现结构体
// @param InStreamerId - 流媒体唯一标识 ID
FCesiumDISAircraftVideoStreamer::FCesiumDISAircraftVideoStreamer(
	FString InStreamerId)
	: Impl(MakeUnique<FImpl>(MoveTemp(InStreamerId)))  // 创建实现结构体并移交所有权
{
}

// 析构函数：确保在对象销毁时停止流媒体推送
FCesiumDISAircraftVideoStreamer::~FCesiumDISAircraftVideoStreamer()
{
	Stop();  // 停止流媒体并释放所有资源
}

// 检查是否具备启动流媒体的条件
// @param RenderTarget - 渲染目标纹理，作为视频画面来源
// @return 如果渲染目标有效则返回 true
bool FCesiumDISAircraftVideoStreamer::CanStart(
	UTextureRenderTarget2D* RenderTarget)
{
	// Pixel Streaming 会在渲染线程访问 RenderTarget 的 GPU 资源。仅检查 UObject
	// 有效并不足够：刚创建或已释放资源的 RenderTarget 仍可能导致空 RHI 访问。
	return IsValid(RenderTarget) && RenderTarget->GetResource() != nullptr;
}

// 启动视频流推送
// @param RenderTarget - 渲染目标纹理（画面来源）
// @param FrameRate - 推流帧率（FPS）
// @param BitrateKbps - 目标码率（Kbps）
// @param SignallingServerURL - 信令服务器 WebSocket URL
// @param OutError - 输出错误信息字符串
// @return 启动成功返回 true，失败返回 false 并填充 OutError
bool FCesiumDISAircraftVideoStreamer::Start(
	UTextureRenderTarget2D* RenderTarget,
	int32 FrameRate,
	int32 BitrateKbps,
	const FString& SignallingServerURL,
	FString& OutError)
{
	// 清空之前的错误信息
	OutError.Reset();
	// 检查渲染目标是否有效
	if (!CanStart(RenderTarget))
	{
		// 渲染目标无效，设置错误信息
		OutError = TEXT("Cannot start aircraft video streaming without a valid render target.");
		// 输出警告日志，包含流媒体 ID
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			Warning,
			TEXT("%s StreamerId='%s'."),
			*OutError,
			*Impl->StreamerId);
		return false;  // 启动失败
	}

	// 先停止之前的流媒体（如果有），确保干净的状态
	Stop();

	// 获取模块管理器单例
	FModuleManager& ModuleManager = FModuleManager::Get();
	// 检查 PixelStreaming 模块是否已加载
	if (!ModuleManager.IsModuleLoaded(TEXT("PixelStreaming")))
	{
		// 尝试动态加载 PixelStreaming 模块
		ModuleManager.LoadModulePtr<IPixelStreamingModule>(
			TEXT("PixelStreaming"));
	}
	// 再次检查模块是否成功加载
	if (!ModuleManager.IsModuleLoaded(TEXT("PixelStreaming")))
	{
		// 模块不可用，设置错误信息
		OutError = TEXT("PixelStreaming module is unavailable.");
		// 输出警告日志，提示 SceneCapture 预览仍然可用
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			Warning,
			TEXT("%s StreamerId='%s'; SceneCapture preview remains available."),
			*OutError,
			*Impl->StreamerId);
		return false;  // 启动失败
	}

	// 获取 Pixel Streaming 模块引用
	IPixelStreamingModule& Module = IPixelStreamingModule::Get();
	// 创建以本流媒体 ID 命名的流媒体实例
	Impl->Streamer = Module.CreateStreamer(Impl->StreamerId);
	// 检查流媒体实例是否创建成功
	if (!Impl->Streamer)
	{
		// 创建失败，设置错误信息
		OutError = TEXT("PixelStreaming failed to create the named streamer.");
		// 输出错误日志
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			Error,
			TEXT("%s StreamerId='%s'; SceneCapture preview remains available."),
			*OutError,
			*Impl->StreamerId);
		return false;  // 启动失败
	}

	// 从渲染目标创建 Pixel Streaming 视频输入
	Impl->VideoInput = FCesiumDISSafeRenderTargetVideoInput::Create(RenderTarget);
	// 检查视频输入是否创建成功
	if (!Impl->VideoInput)
	{
		// 创建失败，设置错误信息
		OutError = TEXT("PixelStreaming failed to create a render-target video input.");
		// 输出错误日志
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			Error,
			TEXT("%s StreamerId='%s'; SceneCapture preview remains available."),
			*OutError,
			*Impl->StreamerId);
		// 清理已创建的资源
		Stop();
		return false;  // 启动失败
	}

	// 设置推流帧率，确保至少为 1 FPS
	Impl->Streamer->SetStreamFPS(FMath::Max(1, FrameRate));
	// 设置视频输入源（来自渲染目标）
	Impl->Streamer->SetVideoInput(Impl->VideoInput);

	// ===== 解析信令服务器 URL =====
	// 设置面板提供的 URL 作为默认值；命令行参数 -PixelStreamingURL= 可以覆盖它，方便运维使用
	FString ResolvedSignallingUrl = SignallingServerURL;
	// 用于存储从命令行解析出的信令 URL
	FString CommandLineSignallingUrl;
	// 尝试从命令行参数中解析 PixelStreamingURL
	if (FParse::Value(
			FCommandLine::Get(),
			TEXT("PixelStreamingURL="),
			CommandLineSignallingUrl) &&
		!CommandLineSignallingUrl.IsEmpty())
	{
		// 命令行参数存在且非空，使用命令行 URL 覆盖
		ResolvedSignallingUrl = CommandLineSignallingUrl;
	}

	// 去除 URL 前后空白字符
	ResolvedSignallingUrl.TrimStartAndEndInline();
	// 检查 URL 是否为空
	if (ResolvedSignallingUrl.IsEmpty())
	{
		// URL 为空，设置错误信息，提示用户配置信令地址或使用命令行参数
		OutError =
			TEXT("PixelStreaming signalling URL is empty; set 机载相机 signalling address/port or pass -PixelStreamingURL.");
		// 输出警告日志
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			Warning,
			TEXT("%s StreamerId='%s'; SceneCapture preview remains available."),
			*OutError,
			*Impl->StreamerId);
		// 清理已创建的资源
		Stop();
		return false;  // 启动失败
	}

	// 设置信令服务器 URL
	Impl->Streamer->SetSignallingServerURL(ResolvedSignallingUrl);

	// 绑定播放器连接/断开事件委托
	Impl->BindPlayerDelegates();
	// 启动流媒体推送
	if (!Impl->Streamer.IsValid())
	{
		OutError = TEXT("PixelStreaming streamer became invalid before StartStreaming.");
		UE_LOG(LogCesiumDISAircraftVideoStreamer, Error,
			TEXT("%s StreamerId='%s'."), *OutError, *Impl->StreamerId);
		Stop();
		return false;
	}
	Impl->Streamer->StartStreaming();
	// 验证流媒体是否真正启动成功
	if (!Impl->Streamer->IsStreaming())
	{
		// 启动失败，设置错误信息
		OutError = FString::Printf(
			TEXT("PixelStreaming did not start for signalling URL '%s'."),
			*ResolvedSignallingUrl);
		// 输出日志
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			Log,
			TEXT("%s StreamerId='%s'; SceneCapture preview remains available."),
			*OutError,
			*Impl->StreamerId);
		// 清理已创建的资源
		Stop();
		return false;  // 启动失败
	}

	// 如果指定了码率参数，输出日志说明
	// 注意：UE 5.7 中码率是进程级设置，无法为每个飞机单独配置
	if (BitrateKbps > 0)
	{
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			VeryVerbose,
			TEXT("StreamerId='%s' requested %d Kbps; UE 5.7 exposes bitrate as a process-wide setting, so the per-aircraft adapter leaves it unchanged."),
			*Impl->StreamerId,
			BitrateKbps);
	}
	return true;  // 启动成功
}

// 停止视频流推送并释放所有资源
void FCesiumDISAircraftVideoStreamer::Stop()
{
	// 解绑播放器连接/断开事件委托
	Impl->UnbindPlayerDelegates();

	// 如果流媒体实例存在，则停止并清理
	if (Impl->Streamer)
	{
		// 停止流媒体推送
		Impl->Streamer->StopStreaming();
		// 清除视频输入引用
		Impl->Streamer->SetVideoInput(nullptr);

		// 如果 PixelStreaming 模块仍已加载，则从模块中删除该流媒体实例
		if (FModuleManager::Get().IsModuleLoaded(TEXT("PixelStreaming")))
		{
			IPixelStreamingModule::Get().DeleteStreamer(Impl->Streamer);
		}
	}

	// 等待渲染线程执行完已排队的 OnEndFrameRT 回调，再释放其所引用的输入和纹理资源。
	FlushRenderingCommands();

	// 释放视频输入资源
	Impl->VideoInput.Reset();
	// 释放流媒体实例
	Impl->Streamer.Reset();
	// 如果仍有已连接的播放器，清空列表并通知
	if (!Impl->ConnectedPlayers.IsEmpty())
	{
		Impl->ConnectedPlayers.Reset();
		Impl->NotifySubscriberCountChanged();
	}
}

// 查询当前是否正在推送视频流
// @return 如果流媒体实例存在且正在推送则返回 true
bool FCesiumDISAircraftVideoStreamer::IsStreaming() const
{
	return Impl->Streamer && Impl->Streamer->IsStreaming();
}

// 设置最大订阅者（观看者）数量
// @param MaxSubscribers - 最大订阅者数，最小为 1
void FCesiumDISAircraftVideoStreamer::SetMaxSubscribers(int32 MaxSubscribers)
{
	// 确保最大订阅者数至少为 1
	Impl->MaxSubscribers = FMath::Max(1, MaxSubscribers);
}

// 设置订阅者数量变化回调函数
// @param InCallback - 回调函数，参数为当前订阅者数量
void FCesiumDISAircraftVideoStreamer::SetSubscriberCountChanged(
	TFunction<void(int32)> InCallback)
{
	// 使用移动语义存储回调函数
	Impl->SubscriberCountChanged = MoveTemp(InCallback);
}
