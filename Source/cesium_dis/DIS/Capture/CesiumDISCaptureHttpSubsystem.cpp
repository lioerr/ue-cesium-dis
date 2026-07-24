#include "CesiumDISCaptureHttpSubsystem.h"

#include "Async/Async.h"
#include "CesiumDISCaptureMath.h"
#include "CesiumDISCaptureService.h"
#include "CesiumDISSettings.h"
#include "CesiumGeoreference.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HttpPath.h"
#include "HttpServerModule.h"
#include "HttpServerRequest.h"
#include "HttpServerResponse.h"
#include "IHttpRouter.h"
#include "IPAddress.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogCesiumDISCaptureHttp, Log, All);

namespace CesiumDISCaptureHttpPrivate
{
	EHttpServerResponseCodes ToResponseCode(int32 HttpStatus)
	{
		return static_cast<EHttpServerResponseCodes>(HttpStatus);
	}

	FString EscapeJsonString(const FString& In)
	{
		FString Out;
		Out.Reserve(In.Len() + 8);
		for (TCHAR Ch : In)
		{
			switch (Ch)
			{
			case TCHAR('\\'):
				Out += TEXT("\\\\");
				break;
			case TCHAR('"'):
				Out += TEXT("\\\"");
				break;
			case TCHAR('\n'):
				Out += TEXT("\\n");
				break;
			case TCHAR('\r'):
				Out += TEXT("\\r");
				break;
			case TCHAR('\t'):
				Out += TEXT("\\t");
				break;
			default:
				Out.AppendChar(Ch);
				break;
			}
		}
		return Out;
	}
}

void UCesiumDISCaptureHttpSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FPlatformAtomics::InterlockedExchange(&bShuttingDown, 0);
	Service = NewObject<UCesiumDISCaptureService>(this);
	PostWorldInitHandle = FWorldDelegates::OnPostWorldInitialization.AddUObject(
		this,
		&UCesiumDISCaptureHttpSubsystem::OnPostWorldInit);
	WorldCleanupHandle = FWorldDelegates::OnWorldCleanup.AddUObject(
		this,
		&UCesiumDISCaptureHttpSubsystem::OnWorldCleanup);
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &UCesiumDISCaptureHttpSubsystem::TickRetryStart),
		0.5f);
	CaptureTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &UCesiumDISCaptureHttpSubsystem::TickPendingCapture),
		0.0f);

	UE_LOG(LogCesiumDISCaptureHttp, Log, TEXT("Capture HTTP subsystem initialized (ticker armed)"));
	UE_LOG(LogTemp, Log, TEXT("CesiumDISCaptureHttpSubsystem::Initialize"));
}

void UCesiumDISCaptureHttpSubsystem::Deinitialize()
{
	CancelPendingCapture(503, TEXT("service shutting down"));

	if (CaptureTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(CaptureTickerHandle);
		CaptureTickerHandle.Reset();
	}
	if (TickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}

	StopHttp(true);

	if (PostWorldInitHandle.IsValid())
	{
		FWorldDelegates::OnPostWorldInitialization.Remove(PostWorldInitHandle);
		PostWorldInitHandle.Reset();
	}
	if (WorldCleanupHandle.IsValid())
	{
		FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle);
		WorldCleanupHandle.Reset();
	}

	Service = nullptr;
	Super::Deinitialize();
}

void UCesiumDISCaptureHttpSubsystem::OnPostWorldInit(UWorld* World, const UWorld::InitializationValues IVS)
{
	(void)IVS;
	// A prior world cleanup may have stopped the listener; allow restart on the new game world.
	FPlatformAtomics::InterlockedExchange(&bShuttingDown, 0);
	TryStartHttp(World);
}

void UCesiumDISCaptureHttpSubsystem::OnWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources)
{
	(void)bSessionEnded;
	(void)bCleanupResources;
	if (World && World->IsGameWorld())
	{
		StopHttp(false);
	}
}

bool UCesiumDISCaptureHttpSubsystem::TickRetryStart(float DeltaTime)
{
	(void)DeltaTime;
	if (IsShuttingDown() || bListening)
	{
		return true;
	}
	if (UWorld* World = ResolveGameWorld())
	{
		TryStartHttp(World);
	}
	else
	{
		static double LastWarnSeconds = 0.0;
		const double Now = FPlatformTime::Seconds();
		if ((Now - LastWarnSeconds) > 5.0)
		{
			LastWarnSeconds = Now;
			UE_LOG(LogTemp, Warning, TEXT("Capture HTTP: no game world with CesiumGeoreference yet"));
		}
	}
	return true;
}

bool UCesiumDISCaptureHttpSubsystem::IsShuttingDown()
{
	return FPlatformAtomics::AtomicRead(&bShuttingDown) != 0;
}

void UCesiumDISCaptureHttpSubsystem::ReleaseCaptureBusy()
{
	FPlatformAtomics::InterlockedExchange(&bBusy, 0);
}

void UCesiumDISCaptureHttpSubsystem::TryStartHttp(UWorld* World)
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	if (!Settings || !Settings->CaptureHttp.bEnableCaptureHttp)
	{
		return;
	}

	if (!World || !World->IsGameWorld() || IsShuttingDown())
	{
		return;
	}

	if (!ACesiumGeoreference::GetDefaultGeoreference(World))
	{
		UE_LOG(LogCesiumDISCaptureHttp, Log, TEXT("Capture HTTP waiting for CesiumGeoreference in world %s"), *GetNameSafe(World));
		return;
	}

	if (bListening && ListeningPort == Settings->CaptureHttp.Port)
	{
		return;
	}

	// Restart listener on a different port if needed; clear prior route first.
	if (bListening)
	{
		if (HttpRouter.IsValid() && RouteHandle.IsValid())
		{
			HttpRouter->UnbindRoute(RouteHandle);
		}
		RouteHandle.Reset();
		HttpRouter.Reset();
		bListening = false;
		ListeningPort = 0;
	}

	const int32 Port = Settings->CaptureHttp.Port;
	FHttpServerModule& HttpModule = FHttpServerModule::Get();
	HttpRouter = HttpModule.GetHttpRouter(static_cast<uint32>(Port));
	if (!HttpRouter.IsValid())
	{
		UE_LOG(LogCesiumDISCaptureHttp, Error, TEXT("Failed to get HTTP router on port %d"), Port);
		return;
	}

	RouteHandle = HttpRouter->BindRoute(
		FHttpPath(TEXT("/capture")),
		EHttpServerRequestVerbs::VERB_POST,
		FHttpRequestHandler::CreateUObject(this, &UCesiumDISCaptureHttpSubsystem::HandleCaptureRequest));

	if (!RouteHandle.IsValid())
	{
		UE_LOG(LogCesiumDISCaptureHttp, Error, TEXT("Failed to bind POST /capture on port %d"), Port);
		HttpRouter.Reset();
		return;
	}

	HttpModule.StartAllListeners();
	ListeningPort = Port;
	bListening = true;
	UE_LOG(
		LogCesiumDISCaptureHttp,
		Log,
		TEXT("Capture HTTP listening on localhost:%d (POST /capture, peer filter=%s)"),
		Port,
		Settings->CaptureHttp.bBindLocalhostOnly ? TEXT("on") : TEXT("off"));
}

void UCesiumDISCaptureHttpSubsystem::StopHttp(bool bPermanent)
{
	CancelPendingCapture(503, TEXT("service shutting down"));

	if (bPermanent)
	{
		FPlatformAtomics::InterlockedExchange(&bShuttingDown, 1);
	}

	if (HttpRouter.IsValid() && RouteHandle.IsValid())
	{
		HttpRouter->UnbindRoute(RouteHandle);
	}
	RouteHandle.Reset();
	HttpRouter.Reset();
	ListeningPort = 0;
	bListening = false;

	if (bPermanent)
	{
		const double StartSeconds = FPlatformTime::Seconds();
		while (FPlatformAtomics::AtomicRead(&bBusy) != 0 && (FPlatformTime::Seconds() - StartSeconds) < 35.0)
		{
			FPlatformProcess::Sleep(0.05f);
		}
	}
}

bool UCesiumDISCaptureHttpSubsystem::IsLoopbackPeer(const FHttpServerRequest& Request)
{
	if (!Request.PeerAddress.IsValid())
	{
		// If peer is unavailable, fail closed when localhost-only is required.
		return false;
	}

	const FString Peer = Request.PeerAddress->ToString(false);
	return Peer.StartsWith(TEXT("127.0.0.1"))
		|| Peer.StartsWith(TEXT("::1"))
		|| Peer.Equals(TEXT("localhost"), ESearchCase::IgnoreCase);
}

UWorld* UCesiumDISCaptureHttpSubsystem::ResolveGameWorld()
{
	if (!GEngine)
	{
		return nullptr;
	}

	UWorld* Fallback = nullptr;
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		UWorld* World = Context.World();
		if (!World || !World->IsGameWorld())
		{
			continue;
		}
		if (!ACesiumGeoreference::GetDefaultGeoreference(World))
		{
			continue;
		}
		if (Context.WorldType == EWorldType::PIE)
		{
			return World;
		}
		if (!Fallback)
		{
			Fallback = World;
		}
	}
	return Fallback;
}

bool UCesiumDISCaptureHttpSubsystem::ParseCaptureRequest(
	const FHttpServerRequest& Request,
	FCesiumDISCaptureRequest& OutRequest,
	FString& OutError)
{
	FString JsonText;
	if (Request.Body.Num() > 0)
	{
		FFileHelper::BufferToString(JsonText, Request.Body.GetData(), Request.Body.Num());
	}

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = TEXT("invalid json");
		return false;
	}

	OutRequest = FCesiumDISCaptureRequest{};

	if (Root->HasField(TEXT("lat")))
	{
		OutRequest.bHasLat = true;
		OutRequest.Lat = Root->GetNumberField(TEXT("lat"));
	}
	if (Root->HasField(TEXT("lon")))
	{
		OutRequest.bHasLon = true;
		OutRequest.Lon = Root->GetNumberField(TEXT("lon"));
	}
	if (Root->HasField(TEXT("alt")))
	{
		OutRequest.bHasAlt = true;
		OutRequest.Alt = Root->GetNumberField(TEXT("alt"));
	}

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

	if (Root->HasField(TEXT("width")))
	{
		OutRequest.bHasWidth = true;
		OutRequest.Width = static_cast<int32>(Root->GetNumberField(TEXT("width")));
	}
	if (Root->HasField(TEXT("height")))
	{
		OutRequest.bHasHeight = true;
		OutRequest.Height = static_cast<int32>(Root->GetNumberField(TEXT("height")));
	}
	if (Root->HasField(TEXT("fx")))
	{
		OutRequest.bHasFx = true;
		OutRequest.Fx = Root->GetNumberField(TEXT("fx"));
	}
	if (Root->HasField(TEXT("fy")))
	{
		OutRequest.bHasFy = true;
		OutRequest.Fy = Root->GetNumberField(TEXT("fy"));
	}
	if (Root->HasField(TEXT("cx")))
	{
		OutRequest.bHasCx = true;
		OutRequest.Cx = Root->GetNumberField(TEXT("cx"));
	}
	if (Root->HasField(TEXT("cy")))
	{
		OutRequest.bHasCy = true;
		OutRequest.Cy = Root->GetNumberField(TEXT("cy"));
	}
	if (Root->HasField(TEXT("jpegQuality")))
	{
		OutRequest.bHasJpegQuality = true;
		OutRequest.JpegQuality = static_cast<int32>(Root->GetNumberField(TEXT("jpegQuality")));
	}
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

TUniquePtr<FHttpServerResponse> UCesiumDISCaptureHttpSubsystem::MakeJsonError(int32 HttpStatus, const FString& Message)
{
	const FString Body = FString::Printf(
		TEXT("{\"error\":\"%s\"}"),
		*CesiumDISCaptureHttpPrivate::EscapeJsonString(Message));
	TUniquePtr<FHttpServerResponse> Response = FHttpServerResponse::Create(Body, TEXT("application/json"));
	Response->Code = CesiumDISCaptureHttpPrivate::ToResponseCode(HttpStatus);
	return Response;
}

TUniquePtr<FHttpServerResponse> UCesiumDISCaptureHttpSubsystem::MakeCaptureResponse(const FCesiumDISCaptureResult& Result)
{
	if (!Result.bSuccess)
	{
		return MakeJsonError(Result.HttpStatus, Result.Error.IsEmpty() ? TEXT("capture failed") : Result.Error);
	}

	TArray<uint8> Bytes = Result.ImageBytes;
	TUniquePtr<FHttpServerResponse> Response =
		FHttpServerResponse::Create(MoveTemp(Bytes), Result.ContentType);
	Response->Code = static_cast<EHttpServerResponseCodes>(200);
	return Response;
}

bool UCesiumDISCaptureHttpSubsystem::HandleCaptureRequest(
	const FHttpServerRequest& Request,
	const FHttpResultCallback& OnComplete)
{
	if (IsShuttingDown())
	{
		OnComplete(MakeJsonError(503, TEXT("service shutting down")));
		return true;
	}

	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	if (Settings && Settings->CaptureHttp.bBindLocalhostOnly && !IsLoopbackPeer(Request))
	{
		OnComplete(MakeJsonError(403, TEXT("localhost only")));
		return true;
	}

	if (FPlatformAtomics::InterlockedCompareExchange(&bBusy, 1, 0) != 0)
	{
		OnComplete(MakeJsonError(429, TEXT("capture busy")));
		return true;
	}

	FCesiumDISCaptureRequest ParsedRequest;
	FString ParseError;
	if (!ParseCaptureRequest(Request, ParsedRequest, ParseError))
	{
		ReleaseCaptureBusy();
		OnComplete(MakeJsonError(400, ParseError));
		return true;
	}

	UWorld* World = ResolveGameWorld();
	if (!World)
	{
		ReleaseCaptureBusy();
		OnComplete(MakeJsonError(503, TEXT("georeference unavailable")));
		return true;
	}

	const float SettleSeconds = (Settings && Settings->CaptureHttp.TileSettleSeconds > 0.0f)
		? Settings->CaptureHttp.TileSettleSeconds
		: 0.0f;

	// Defer OnComplete via game-thread ticker. Calling OnComplete from a worker thread
	// crashes UE HttpServer; blocking the game thread prevents Cesium tile loads.
	BeginDeferredCapture(ParsedRequest, World, SettleSeconds, OnComplete);
	return true;
}

void UCesiumDISCaptureHttpSubsystem::BeginDeferredCapture(
	const FCesiumDISCaptureRequest& Request,
	UWorld* World,
	float SettleSeconds,
	const FHttpResultCallback& OnComplete)
{
	TUniquePtr<FPendingCapture> Pending = MakeUnique<FPendingCapture>();
	Pending->OnComplete = OnComplete;
	Pending->Request = Request;
	Pending->World = World;
	Pending->SettleSeconds = SettleSeconds;
	Pending->ElapsedSeconds = 0.0f;
	Pending->bPrepared = false;

	auto StartPrepare = [this, Pending = MoveTemp(Pending)]() mutable
	{
		if (IsShuttingDown() || !Service)
		{
			if (Pending)
			{
				Pending->OnComplete(MakeJsonError(503, TEXT("service shutting down")));
			}
			ReleaseCaptureBusy();
			return;
		}

		UWorld* WorldPtr = Pending->World.Get();
		FString Error;
		if (!WorldPtr || !Service->PrepareView(WorldPtr, Pending->Request, Error))
		{
			const FString Message = Error.IsEmpty() ? TEXT("prepare failed") : Error;
			const int32 Status = Message.Contains(TEXT("georeference")) || Message.Contains(TEXT("unavailable"))
				? 503
				: (Message.Contains(TEXT("lat")) || Message.Contains(TEXT("lon"))
					|| Message.Contains(TEXT("quat")) || Message.Contains(TEXT("width")))
					? 400
					: 500;
			Pending->OnComplete(MakeJsonError(Status, Message));
			ReleaseCaptureBusy();
			return;
		}

		Pending->bPrepared = true;
		UE_LOG(
			LogCesiumDISCaptureHttp,
			Log,
			TEXT("Capture HTTP: settling %.1fs for Cesium tiles"),
			Pending->SettleSeconds);
		PendingCapture = MoveTemp(Pending);
	};

	if (IsInGameThread())
	{
		StartPrepare();
	}
	else
	{
		AsyncTask(ENamedThreads::GameThread, MoveTemp(StartPrepare));
	}
}

bool UCesiumDISCaptureHttpSubsystem::TickPendingCapture(float DeltaTime)
{
	if (!PendingCapture.IsValid() || !PendingCapture->bPrepared)
	{
		return true;
	}

	if (IsShuttingDown())
	{
		CancelPendingCapture(503, TEXT("service shutting down"));
		return true;
	}

	PendingCapture->ElapsedSeconds += DeltaTime;
	if (PendingCapture->ElapsedSeconds < PendingCapture->SettleSeconds)
	{
		return true;
	}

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
		Result = Service->CaptureFrame(WorldPtr, Ready->Request);
	}

	ReleaseCaptureBusy();
	Ready->OnComplete(MakeCaptureResponse(Result));
	return true;
}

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

