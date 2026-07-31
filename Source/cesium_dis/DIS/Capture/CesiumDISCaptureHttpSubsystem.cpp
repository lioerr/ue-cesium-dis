// 包含对应的头文件
#include "CesiumDISCaptureHttpSubsystem.h"

// 包含异步任务头文件
#include "Async/Async.h"
// 包含截图数学工具头文件
#include "CesiumDISCaptureMath.h"
// 包含截图服务头文件
#include "CesiumDISCaptureService.h"
// 包含 DIS 设置头文件
#include "CesiumDISSettings.h"
// 包含 Cesium 地理参考头文件
#include "CesiumGeoreference.h"
// 包含 JSON 对象头文件
#include "Dom/JsonObject.h"
// 包含引擎头文件
#include "Engine/Engine.h"
// 包含世界头文件
#include "Engine/World.h"
// 包含 HTTP 路径头文件
#include "HttpPath.h"
// 包含 HTTP 服务器模块头文件
#include "HttpServerModule.h"
// 包含 HTTP 服务器请求头文件
#include "HttpServerRequest.h"
// 包含 HTTP 服务器响应头文件
#include "HttpServerResponse.h"
// 包含 HTTP 路由器接口头文件
#include "IHttpRouter.h"
// 包含 IP 地址头文件
#include "IPAddress.h"
// 包含文件辅助头文件
#include "Misc/FileHelper.h"
// 包含 JSON 读取器头文件
#include "Serialization/JsonReader.h"
// 包含 JSON 序列化器头文件
#include "Serialization/JsonSerializer.h"

// 定义日志分类
DEFINE_LOG_CATEGORY_STATIC(LogCesiumDISCaptureHttp, Log, All);

// 匿名命名空间：截图 HTTP 私有辅助函数
namespace CesiumDISCaptureHttpPrivate
{
	// 将 HTTP 状态码转换为 UE HTTP 响应码枚举
	EHttpServerResponseCodes ToResponseCode(int32 HttpStatus)
	{
		return static_cast<EHttpServerResponseCodes>(HttpStatus);
	}

	// 转义 JSON 字符串中的特殊字符
	FString EscapeJsonString(const FString& In)
	{
		FString Out;
		Out.Reserve(In.Len() + 8);  // 预留空间
		for (TCHAR Ch : In)
		{
			switch (Ch)
			{
			case TCHAR('\\'):  Out += TEXT("\\\\"); break;  // 反斜杠转义
			case TCHAR('"'):   Out += TEXT("\\\""); break;  // 双引号转义
			case TCHAR('\n'):  Out += TEXT("\\n");  break;  // 换行转义
			case TCHAR('\r'):  Out += TEXT("\\r");  break;  // 回车转义
			case TCHAR('\t'):  Out += TEXT("\\t");  break;  // 制表符转义
			default:           Out.AppendChar(Ch);  break;  // 其他字符直接追加
			}
		}
		return Out;
	}
}

// 子系统初始化
void UCesiumDISCaptureHttpSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 重置关闭状态
	FPlatformAtomics::InterlockedExchange(&bShuttingDown, 0);
	// 创建截图服务对象
	Service = NewObject<UCesiumDISCaptureService>(this);
	// 绑定世界初始化委托
	PostWorldInitHandle = FWorldDelegates::OnPostWorldInitialization.AddUObject(
		this, &UCesiumDISCaptureHttpSubsystem::OnPostWorldInit);
	// 绑定世界清理委托
	WorldCleanupHandle = FWorldDelegates::OnWorldCleanup.AddUObject(
		this, &UCesiumDISCaptureHttpSubsystem::OnWorldCleanup);
	// 添加 HTTP 重试 Ticker（每0.5秒检查一次）
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &UCesiumDISCaptureHttpSubsystem::TickRetryStart), 0.5f);
	// 添加截图等待 Ticker（每帧检查）
	CaptureTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &UCesiumDISCaptureHttpSubsystem::TickPendingCapture), 0.0f);

	UE_LOG(LogCesiumDISCaptureHttp, Log, TEXT("Capture HTTP subsystem initialized (ticker armed)"));
	UE_LOG(LogTemp, Log, TEXT("CesiumDISCaptureHttpSubsystem::Initialize"));
}

// 子系统反初始化
void UCesiumDISCaptureHttpSubsystem::Deinitialize()
{
	// 取消待处理的截图
	CancelPendingCapture(503, TEXT("service shutting down"));

	// 移除截图等待 Ticker
	if (CaptureTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(CaptureTickerHandle);
		CaptureTickerHandle.Reset();
	}
	// 移除 HTTP 重试 Ticker
	if (TickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}

	// 永久停止 HTTP 服务
	StopHttp(true);

	// 移除世界初始化委托
	if (PostWorldInitHandle.IsValid())
	{
		FWorldDelegates::OnPostWorldInitialization.Remove(PostWorldInitHandle);
		PostWorldInitHandle.Reset();
	}
	// 移除世界清理委托
	if (WorldCleanupHandle.IsValid())
	{
		FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle);
		WorldCleanupHandle.Reset();
	}

	Service = nullptr;  // 清空服务对象
	Super::Deinitialize();
}

// 世界初始化回调
void UCesiumDISCaptureHttpSubsystem::OnPostWorldInit(UWorld* World, const UWorld::InitializationValues IVS)
{
	(void)IVS;  // 未使用
	// 重置关闭状态，允许在新的游戏世界上重启
	FPlatformAtomics::InterlockedExchange(&bShuttingDown, 0);
	TryStartHttp(World);  // 尝试启动 HTTP 服务
}

// 世界清理回调
void UCesiumDISCaptureHttpSubsystem::OnWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources)
{
	(void)bSessionEnded;       // 未使用
	(void)bCleanupResources;   // 未使用
	// 如果是游戏世界，停止 HTTP 服务（非永久，允许重启）
	if (World && World->IsGameWorld())
	{
		StopHttp(false);
	}
}

// HTTP 重试启动 Ticker 回调
bool UCesiumDISCaptureHttpSubsystem::TickRetryStart(float DeltaTime)
{
	(void)DeltaTime;  // 未使用
	// 如果正在关闭或已监听，跳过
	if (IsShuttingDown() || bListening)
	{
		return true;
	}
	// 尝试解析游戏世界
	if (UWorld* World = ResolveGameWorld())
	{
		TryStartHttp(World);  // 尝试启动 HTTP
	}
	else
	{
		// 每5秒输出一次警告
		static double LastWarnSeconds = 0.0;
		const double Now = FPlatformTime::Seconds();
		if ((Now - LastWarnSeconds) > 5.0)
		{
			LastWarnSeconds = Now;
			UE_LOG(LogTemp, Warning, TEXT("Capture HTTP: no game world with CesiumGeoreference yet"));
		}
	}
	return true;  // 继续 Ticker
}

// 检查是否正在关闭
bool UCesiumDISCaptureHttpSubsystem::IsShuttingDown()
{
	return FPlatformAtomics::AtomicRead(&bShuttingDown) != 0;
}

// 释放截图忙状态
void UCesiumDISCaptureHttpSubsystem::ReleaseCaptureBusy()
{
	FPlatformAtomics::InterlockedExchange(&bBusy, 0);
}

// 尝试启动 HTTP 服务
void UCesiumDISCaptureHttpSubsystem::TryStartHttp(UWorld* World)
{
	// 获取设置，检查是否启用截图 HTTP
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	if (!Settings || !Settings->CaptureHttp.bEnableCaptureHttp)
	{
		return;
	}

	// 检查世界和关闭状态
	if (!World || !World->IsGameWorld() || IsShuttingDown())
	{
		return;
	}

	// 等待 Cesium 地理参考可用
	if (!ACesiumGeoreference::GetDefaultGeoreference(World))
	{
		UE_LOG(LogCesiumDISCaptureHttp, Log, TEXT("Capture HTTP waiting for CesiumGeoreference in world %s"), *GetNameSafe(World));
		return;
	}

	// 如果已在监听且端口相同，跳过
	if (bListening && ListeningPort == Settings->CaptureHttp.Port)
	{
		return;
	}

	// 如果已在监听但端口不同，先停止
	if (bListening)
	{
if (HttpRouter.IsValid() && RouteHandle.IsValid())
{
HttpRouter->UnbindRoute(RouteHandle);
}
RouteHandle.Reset();
if (HttpRouter.IsValid() && StatusRouteHandle.IsValid())
{
HttpRouter->UnbindRoute(StatusRouteHandle);
}
StatusRouteHandle.Reset();
HttpRouter.Reset();
		bListening = false;
		ListeningPort = 0;
	}

	// 获取端口号
	const int32 Port = Settings->CaptureHttp.Port;
	// 获取 HTTP 服务器模块和路由器
	FHttpServerModule& HttpModule = FHttpServerModule::Get();
	HttpRouter = HttpModule.GetHttpRouter(static_cast<uint32>(Port));
	if (!HttpRouter.IsValid())
	{
		UE_LOG(LogCesiumDISCaptureHttp, Error, TEXT("Failed to get HTTP router on port %d"), Port);
		return;
	}

	// 绑定 POST /capture 路由
	RouteHandle = HttpRouter->BindRoute(
		FHttpPath(TEXT("/capture")),                           // 路由路径
		EHttpServerRequestVerbs::VERB_POST,                     // POST 方法
FHttpRequestHandler::CreateUObject(this, &UCesiumDISCaptureHttpSubsystem::HandleCaptureRequest));  // 处理器

// 绑定 GET /camera/status 路由
StatusRouteHandle = HttpRouter->BindRoute(
FHttpPath(TEXT("/camera/status")),                       // 路由路径
EHttpServerRequestVerbs::VERB_GET,                       // GET 方法
FHttpRequestHandler::CreateUObject(this, &UCesiumDISCaptureHttpSubsystem::HandleCameraStatusRequest));  // 处理器

if (!RouteHandle.IsValid())
	{
		UE_LOG(LogCesiumDISCaptureHttp, Error, TEXT("Failed to bind POST /capture on port %d"), Port);
		HttpRouter.Reset();
		return;
	}

	// 启动所有监听器
	HttpModule.StartAllListeners();
	ListeningPort = Port;   // 记录监听端口
	bListening = true;      // 标记为已监听
	UE_LOG(LogCesiumDISCaptureHttp, Log,
		TEXT("Capture HTTP listening on localhost:%d (POST /capture, peer filter=%s)"),
		Port, Settings->CaptureHttp.bBindLocalhostOnly ? TEXT("on") : TEXT("off"));
}

// 停止 HTTP 服务
void UCesiumDISCaptureHttpSubsystem::StopHttp(bool bPermanent)
{
	// 取消待处理的截图
	CancelPendingCapture(503, TEXT("service shutting down"));

	// 如果是永久停止，设置关闭状态
	if (bPermanent)
	{
		FPlatformAtomics::InterlockedExchange(&bShuttingDown, 1);
	}

	// 解绑路由
if (HttpRouter.IsValid() && RouteHandle.IsValid())
{
HttpRouter->UnbindRoute(RouteHandle);
}
RouteHandle.Reset();
if (HttpRouter.IsValid() && StatusRouteHandle.IsValid())
{
HttpRouter->UnbindRoute(StatusRouteHandle);
}
StatusRouteHandle.Reset();
HttpRouter.Reset();
	ListeningPort = 0;
	bListening = false;

	// 如果是永久停止，等待忙状态清除（最多35秒）
	if (bPermanent)
	{
		const double StartSeconds = FPlatformTime::Seconds();
		while (FPlatformAtomics::AtomicRead(&bBusy) != 0 && (FPlatformTime::Seconds() - StartSeconds) < 35.0)
		{
			FPlatformProcess::Sleep(0.05f);  // 休眠50ms
		}
	}
}

// 检查请求是否来自本机回环
bool UCesiumDISCaptureHttpSubsystem::IsLoopbackPeer(const FHttpServerRequest& Request)
{
	if (!Request.PeerAddress.IsValid())
	{
		// 如果对端地址不可用，在仅本地模式下拒绝
		return false;
	}
	// 检查是否为本地回环地址
	const FString Peer = Request.PeerAddress->ToString(false);
	return Peer.StartsWith(TEXT("127.0.0.1"))       // IPv4 回环
		|| Peer.StartsWith(TEXT("::1"))               // IPv6 回环
		|| Peer.Equals(TEXT("localhost"), ESearchCase::IgnoreCase);  // localhost
}

// 解析游戏世界
UWorld* UCesiumDISCaptureHttpSubsystem::ResolveGameWorld()
{
	if (!GEngine)
	{
		return nullptr;
	}

	UWorld* Fallback = nullptr;
	// 遍历所有世界上下文
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		UWorld* World = Context.World();
		// 跳过非游戏世界
		if (!World || !World->IsGameWorld())
		{
			continue;
		}
		// 跳过没有 Cesium 地理参考的世界
		if (!ACesiumGeoreference::GetDefaultGeoreference(World))
		{
			continue;
		}
		// 优先返回 PIE 世界
		if (Context.WorldType == EWorldType::PIE)
		{
			return World;
		}
		// 记录第一个可用世界作为后备
		if (!Fallback)
		{
			Fallback = World;
		}
	}
	return Fallback;
}

// 解析截图请求（从 HTTP 请求体中解析 JSON）
bool UCesiumDISCaptureHttpSubsystem::ParseCaptureRequest(
	const FHttpServerRequest& Request,
	FCesiumDISCaptureRequest& OutRequest,
	FString& OutError)
{
	// 将请求体转换为字符串
	FString JsonText;
	if (Request.Body.Num() > 0)
	{
		FFileHelper::BufferToString(JsonText, Request.Body.GetData(), Request.Body.Num());
	}

	// 解析 JSON
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = TEXT("invalid json");
		return false;
	}

	// 重置请求对象
	OutRequest = FCesiumDISCaptureRequest{};

	// 解析纬度
	if (Root->HasField(TEXT("lat"))) { OutRequest.bHasLat = true; OutRequest.Lat = Root->GetNumberField(TEXT("lat")); }
	// 解析经度
	if (Root->HasField(TEXT("lon"))) { OutRequest.bHasLon = true; OutRequest.Lon = Root->GetNumberField(TEXT("lon")); }
	// 解析高度
	if (Root->HasField(TEXT("alt"))) { OutRequest.bHasAlt = true; OutRequest.Alt = Root->GetNumberField(TEXT("alt")); }

	// 解析姿态四元数（JSON 中顺序为 w,x,y,z；FQuat 构造为 X,Y,Z,W）
	const TSharedPtr<FJsonObject>* QuatObj = nullptr;
	if (Root->TryGetObjectField(TEXT("quat"), QuatObj) && QuatObj && QuatObj->IsValid())
	{
		OutRequest.bHasQuat = true;
		const double X = (*QuatObj)->GetNumberField(TEXT("x"));
		const double Y = (*QuatObj)->GetNumberField(TEXT("y"));
		const double Z = (*QuatObj)->GetNumberField(TEXT("z"));
		const double W = (*QuatObj)->GetNumberField(TEXT("w"));
		OutRequest.Quat = FQuat(X, Y, Z, W);
	}

	// 解析画面宽度/高度
	if (Root->HasField(TEXT("width")))  { OutRequest.bHasWidth = true;  OutRequest.Width = static_cast<int32>(Root->GetNumberField(TEXT("width"))); }
	if (Root->HasField(TEXT("height"))) { OutRequest.bHasHeight = true; OutRequest.Height = static_cast<int32>(Root->GetNumberField(TEXT("height"))); }
	// 解析相机内参
	if (Root->HasField(TEXT("fx"))) { OutRequest.bHasFx = true; OutRequest.Fx = Root->GetNumberField(TEXT("fx")); }
	if (Root->HasField(TEXT("fy"))) { OutRequest.bHasFy = true; OutRequest.Fy = Root->GetNumberField(TEXT("fy")); }
	if (Root->HasField(TEXT("cx"))) { OutRequest.bHasCx = true; OutRequest.Cx = Root->GetNumberField(TEXT("cx")); }
	if (Root->HasField(TEXT("cy"))) { OutRequest.bHasCy = true; OutRequest.Cy = Root->GetNumberField(TEXT("cy")); }
	// 解析 JPEG 质量
	if (Root->HasField(TEXT("jpegQuality"))) { OutRequest.bHasJpegQuality = true; OutRequest.JpegQuality = static_cast<int32>(Root->GetNumberField(TEXT("jpegQuality"))); }
	// 解析图像格式
	if (Root->HasField(TEXT("format")))
	{
		ECesiumDISCaptureImageFormat Format;
		if (!FCesiumDISCaptureMath::ParseFormat(Root->GetStringField(TEXT("format")), Format))
		{
			OutError = TEXT("invalid format");
			return false;
		}
		OutRequest.bHasFormat = true;
		OutRequest.Format = Format;
	}

	OutError.Reset();
	return true;
}

// 创建 JSON 错误响应
TUniquePtr<FHttpServerResponse> UCesiumDISCaptureHttpSubsystem::MakeJsonError(int32 HttpStatus, const FString& Message)
{
	// 构建 JSON 错误体
	const FString Body = FString::Printf(TEXT("{\"error\":\"%s\"}"), *CesiumDISCaptureHttpPrivate::EscapeJsonString(Message));
	TUniquePtr<FHttpServerResponse> Response = FHttpServerResponse::Create(Body, TEXT("application/json"));
	Response->Code = CesiumDISCaptureHttpPrivate::ToResponseCode(HttpStatus);
	return Response;
}

// 创建截图成功响应
TUniquePtr<FHttpServerResponse> UCesiumDISCaptureHttpSubsystem::MakeCaptureResponse(const FCesiumDISCaptureResult& Result)
{
	// 如果截图失败，返回错误响应
	if (!Result.bSuccess)
	{
		return MakeJsonError(Result.HttpStatus, Result.Error.IsEmpty() ? TEXT("capture failed") : Result.Error);
	}
	// 成功则返回图像数据
	TArray<uint8> Bytes = Result.ImageBytes;
	TUniquePtr<FHttpServerResponse> Response = FHttpServerResponse::Create(MoveTemp(Bytes), Result.ContentType);
	Response->Code = static_cast<EHttpServerResponseCodes>(200);
	return Response;
}

// 处理截图 HTTP 请求
bool UCesiumDISCaptureHttpSubsystem::HandleCaptureRequest(
	const FHttpServerRequest& Request,
	const FHttpResultCallback& OnComplete)
{
	// 检查关闭状态
	if (IsShuttingDown())
	{
		OnComplete(MakeJsonError(503, TEXT("service shutting down")));
		return true;
	}

	// 相机模式就绪检查：如果提供了就绪提供者且尚未就绪，返回 503
	if (ReadinessProvider.IsValid() && !ReadinessProvider->IsCaptureReady())
	{
		OnComplete(MakeWarmingUpResponse(*ReadinessProvider));
		return true;
	}

	// 检查本机回环限制
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	if (Settings && Settings->CaptureHttp.bBindLocalhostOnly && !IsLoopbackPeer(Request))
	{
		OnComplete(MakeJsonError(403, TEXT("localhost only")));
		return true;
	}

	// 原子操作检查忙状态（如果忙则返回429）
	if (FPlatformAtomics::InterlockedCompareExchange(&bBusy, 1, 0) != 0)
	{
		OnComplete(MakeJsonError(429, TEXT("capture busy")));
		return true;
	}

	// 解析请求
	FCesiumDISCaptureRequest ParsedRequest;
	FString ParseError;
	if (!ParseCaptureRequest(Request, ParsedRequest, ParseError))
	{
		ReleaseCaptureBusy();
		OnComplete(MakeJsonError(400, ParseError));
		return true;
	}

	// 解析游戏世界
	UWorld* World = ResolveGameWorld();
	if (!World)
	{
		ReleaseCaptureBusy();
		OnComplete(MakeJsonError(503, TEXT("georeference unavailable")));
		return true;
	}

	// 获取瓦片停留时间
	const float SettleSeconds = (Settings && Settings->CaptureHttp.TileSettleSeconds > 0.0f)
		? Settings->CaptureHttp.TileSettleSeconds : 0.0f;

	// 开始延迟截图（通过游戏线程 Ticker 执行，避免阻塞）
	BeginDeferredCapture(ParsedRequest, World, SettleSeconds, OnComplete);
	return true;
}

// 开始延迟截图
void UCesiumDISCaptureHttpSubsystem::BeginDeferredCapture(
	const FCesiumDISCaptureRequest& Request,
	UWorld* World,
	float SettleSeconds,
	const FHttpResultCallback& OnComplete)
{
	// 创建待处理截图对象
	TUniquePtr<FPendingCapture> Pending = MakeUnique<FPendingCapture>();
	Pending->OnComplete = OnComplete;           // HTTP 完成回调
	Pending->Request = Request;                 // 截图请求参数
	Pending->World = World;                     // 目标世界
	Pending->SettleSeconds = SettleSeconds;     // 停留时间
	Pending->ElapsedSeconds = 0.0f;             // 已等待时间
	Pending->bPrepared = false;                 // 未准备

	// 准备视图的 Lambda
	auto StartPrepare = [this, Pending = MoveTemp(Pending)]() mutable
	{
		// 检查关闭状态和服务
		if (IsShuttingDown() || !Service)
		{
			if (Pending) { Pending->OnComplete(MakeJsonError(503, TEXT("service shutting down"))); }
			ReleaseCaptureBusy();
			return;
		}

		// 准备视图（定位相机、设置 LOD）
		UWorld* WorldPtr = Pending->World.Get();
		FString Error;
		if (!WorldPtr || !Service->PrepareView(WorldPtr, Pending->Request, Error))
		{
			// 根据错误信息确定 HTTP 状态码
			const FString Message = Error.IsEmpty() ? TEXT("prepare failed") : Error;
			const int32 Status = Message.Contains(TEXT("georeference")) || Message.Contains(TEXT("unavailable")) ? 503
				: (Message.Contains(TEXT("lat")) || Message.Contains(TEXT("lon"))
					|| Message.Contains(TEXT("quat")) || Message.Contains(TEXT("width"))) ? 400 : 500;
			Pending->OnComplete(MakeJsonError(Status, Message));
			ReleaseCaptureBusy();
			return;
		}

		// 准备成功，开始等待瓦片加载
		Pending->bPrepared = true;
		UE_LOG(LogCesiumDISCaptureHttp, Log, TEXT("Capture HTTP: settling %.1fs for Cesium tiles"), Pending->SettleSeconds);
		PendingCapture = MoveTemp(Pending);  // 保存到成员变量供 Ticker 使用
	};

	// 在游戏线程执行准备
	if (IsInGameThread())
	{
		StartPrepare();
	}
	else
	{
		AsyncTask(ENamedThreads::GameThread, MoveTemp(StartPrepare));
	}
}

// 待处理截图的 Ticker 回调
bool UCesiumDISCaptureHttpSubsystem::TickPendingCapture(float DeltaTime)
{
	// 如果没有待处理截图或未准备好，跳过
	if (!PendingCapture.IsValid() || !PendingCapture->bPrepared)
	{
		return true;
	}

	// 检查关闭状态
	if (IsShuttingDown())
	{
		CancelPendingCapture(503, TEXT("service shutting down"));
		return true;
	}

	// 累加等待时间
	PendingCapture->ElapsedSeconds += DeltaTime;
	// 如果未达到停留时间，继续等待
	if (PendingCapture->ElapsedSeconds < PendingCapture->SettleSeconds)
	{
		return true;
	}

	// 等待完成，执行截图
	TUniquePtr<FPendingCapture> Ready = MoveTemp(PendingCapture);
	PendingCapture.Reset();

	UWorld* WorldPtr = Ready->World.Get();
	FCesiumDISCaptureResult Result;
	if (!WorldPtr || !Service)
	{
		Result.bSuccess = false;
		Result.HttpStatus = 503;
		Result.Error = TEXT("service unavailable");
	}
	else
	{
		// 执行截图
		Result = Service->CaptureFrame(WorldPtr, Ready->Request);
	}

	// 释放忙状态
	ReleaseCaptureBusy();
	// 返回截图结果
	Ready->OnComplete(MakeCaptureResponse(Result));
	return true;
}

// 取消待处理的截图
void UCesiumDISCaptureHttpSubsystem::CancelPendingCapture(int32 HttpStatus, const FString& Message)
{
	if (!PendingCapture.IsValid())
	{
		return;
	}

	TUniquePtr<FPendingCapture> Cancelled = MoveTemp(PendingCapture);
	PendingCapture.Reset();
	ReleaseCaptureBusy();
	if (Cancelled->OnComplete)
	{
		Cancelled->OnComplete(MakeJsonError(HttpStatus, Message));
	}
}

// 处理 /camera/status 请求
bool UCesiumDISCaptureHttpSubsystem::HandleCameraStatusRequest(
	const FHttpServerRequest& Request,
	const FHttpResultCallback& OnComplete)
{
	// 检查本机回环限制
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	if (Settings && Settings->CaptureHttp.bBindLocalhostOnly && !IsLoopbackPeer(Request))
	{
		OnComplete(MakeJsonError(403, TEXT("localhost only")));
		return true;
	}

	// 如果没有就绪提供者，返回默认游戏模式状态
	if (!ReadinessProvider.IsValid())
	{
		const FString Body = TEXT("{\"mode\":\"game\",\"ready\":true}");
		OnComplete(FHttpServerResponse::Create(Body, TEXT("application/json")));
		return true;
	}

	OnComplete(MakeCameraStatusResponse(*ReadinessProvider));
	return true;
}

// 构建 /camera/status JSON 响应
TUniquePtr<FHttpServerResponse> UCesiumDISCaptureHttpSubsystem::MakeCameraStatusResponse(
	const ICesiumDISCaptureReadinessProvider& Provider)
{
	const FString Mode = CesiumDISCaptureHttpPrivate::EscapeJsonString(Provider.GetMode());
	const FString MapId = CesiumDISCaptureHttpPrivate::EscapeJsonString(Provider.GetMapId());
	const FString MapName = CesiumDISCaptureHttpPrivate::EscapeJsonString(Provider.GetMapName());
	const FString Stage = CesiumDISCaptureHttpPrivate::EscapeJsonString(Provider.GetStage());
	const FString Message = CesiumDISCaptureHttpPrivate::EscapeJsonString(Provider.GetMessage());

	const FString Body = FString::Printf(TEXT(
		"{"
		"\"mode\":\"%s\","
		"\"map_id\":\"%s\","
		"\"map_name\":\"%s\","
		"\"stage\":\"%s\","
		"\"progress\":%.4f,"
		"\"ready\":%s,"
		"\"message\":\"%s\""
		"}"),
		*Mode, *MapId, *MapName, *Stage,
		Provider.GetProgress(),
		Provider.IsCaptureReady() ? TEXT("true") : TEXT("false"),
		*Message);

	auto Response = FHttpServerResponse::Create(Body, TEXT("application/json"));
	Response->Code = CesiumDISCaptureHttpPrivate::ToResponseCode(200);
	return Response;
}

// 构建预热中 503 响应
TUniquePtr<FHttpServerResponse> UCesiumDISCaptureHttpSubsystem::MakeWarmingUpResponse(
	const ICesiumDISCaptureReadinessProvider& Provider)
{
	const FString Stage = CesiumDISCaptureHttpPrivate::EscapeJsonString(Provider.GetStage());

	const FString Body = FString::Printf(TEXT(
		"{"
		"\"status\":\"warming_up\","
		"\"progress\":%.4f,"
		"\"stage\":\"%s\""
		"}"),
		Provider.GetProgress(),
		*Stage);

	auto Response = FHttpServerResponse::Create(Body, TEXT("application/json"));
	Response->Code = CesiumDISCaptureHttpPrivate::ToResponseCode(503);
	return Response;
}
