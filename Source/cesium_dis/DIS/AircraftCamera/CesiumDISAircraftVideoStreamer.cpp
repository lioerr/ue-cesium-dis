#include "DIS/AircraftCamera/CesiumDISAircraftVideoStreamer.h"

#include "Async/Async.h"
#include "Engine/TextureRenderTarget2D.h"
#include "IPixelStreamingModule.h"
#include "IPixelStreamingStreamer.h"
#include "Modules/ModuleManager.h"
#include "PixelStreamingDelegates.h"
#include "PixelStreamingVideoInputRenderTarget.h"

// Pixel Streaming / Windows headers define OPAQUE as a macro (wingdi.h).
 // That breaks CesiumGltf::Material::AlphaMode::OPAQUE when both are compiled
 // into the same unity translation unit.
#ifdef OPAQUE
#undef OPAQUE
#endif

DEFINE_LOG_CATEGORY_STATIC(LogCesiumDISAircraftVideoStreamer, Log, All);

struct FCesiumDISAircraftVideoStreamer::FImpl
{
	explicit FImpl(FString InStreamerId)
		: StreamerId(MoveTemp(InStreamerId))
	{
	}

	void BindPlayerDelegates()
	{
		UPixelStreamingDelegates* Delegates =
			UPixelStreamingDelegates::GetPixelStreamingDelegates();
		if (!Delegates)
		{
			return;
		}

		NewConnectionHandle = Delegates->OnNewConnectionNative.AddRaw(
			this,
			&FImpl::OnPlayerConnected);
		ClosedConnectionHandle = Delegates->OnClosedConnectionNative.AddRaw(
			this,
			&FImpl::OnPlayerDisconnected);
		AllConnectionsClosedHandle =
			Delegates->OnAllConnectionsClosedNative.AddRaw(
				this,
				&FImpl::OnAllPlayersDisconnected);
	}

	void UnbindPlayerDelegates()
	{
		UPixelStreamingDelegates* Delegates =
			UPixelStreamingDelegates::GetPixelStreamingDelegates();
		if (Delegates)
		{
			Delegates->OnNewConnectionNative.Remove(NewConnectionHandle);
			Delegates->OnClosedConnectionNative.Remove(ClosedConnectionHandle);
			Delegates->OnAllConnectionsClosedNative.Remove(
				AllConnectionsClosedHandle);
		}

		NewConnectionHandle.Reset();
		ClosedConnectionHandle.Reset();
		AllConnectionsClosedHandle.Reset();
	}

	void OnPlayerConnected(
		FString ConnectedStreamerId,
		FPixelStreamingPlayerId PlayerId,
		bool /*bQualityController*/)
	{
		if (ConnectedStreamerId != StreamerId ||
			ConnectedPlayers.Contains(PlayerId))
		{
			return;
		}

		if (ConnectedPlayers.Num() >= MaxSubscribers)
		{
			const FString EntityId = StreamerId.StartsWith(TEXT("aircraft-"))
				? StreamerId.Mid(9)
				: StreamerId;
			UE_LOG(
				LogCesiumDISAircraftVideoStreamer,
				Warning,
				TEXT("Rejecting Pixel Streaming player '%s': entityId='%s', streamerId='%s' reached MaxStreamSubscribers=%d."),
				*PlayerId,
				*EntityId,
				*StreamerId,
				MaxSubscribers);
			if (Streamer)
			{
				Streamer->KickPlayer(PlayerId);
			}
			return;
		}

		ConnectedPlayers.Add(PlayerId);
		NotifySubscriberCountChanged();
	}

	void OnPlayerDisconnected(
		FString DisconnectedStreamerId,
		FPixelStreamingPlayerId PlayerId,
		bool /*bWasQualityController*/)
	{
		if (DisconnectedStreamerId == StreamerId &&
			ConnectedPlayers.Remove(PlayerId) > 0)
		{
			NotifySubscriberCountChanged();
		}
	}

	void OnAllPlayersDisconnected(FString DisconnectedStreamerId)
	{
		if (DisconnectedStreamerId == StreamerId &&
			!ConnectedPlayers.IsEmpty())
		{
			ConnectedPlayers.Reset();
			NotifySubscriberCountChanged();
		}
	}

	void NotifySubscriberCountChanged() const
	{
		if (!SubscriberCountChanged)
		{
			return;
		}

		const int32 SubscriberCount = ConnectedPlayers.Num();
		if (IsInGameThread())
		{
			SubscriberCountChanged(SubscriberCount);
			return;
		}

		const TFunction<void(int32)> Callback = SubscriberCountChanged;
		AsyncTask(
			ENamedThreads::GameThread,
			[Callback, SubscriberCount]()
			{
				Callback(SubscriberCount);
			});
	}

	FString StreamerId;
	int32 MaxSubscribers = 1;
	TFunction<void(int32)> SubscriberCountChanged;
	TSet<FPixelStreamingPlayerId> ConnectedPlayers;
	TSharedPtr<IPixelStreamingStreamer> Streamer;
	TSharedPtr<FPixelStreamingVideoInputRenderTarget> VideoInput;
	FDelegateHandle NewConnectionHandle;
	FDelegateHandle ClosedConnectionHandle;
	FDelegateHandle AllConnectionsClosedHandle;
};

FCesiumDISAircraftVideoStreamer::FCesiumDISAircraftVideoStreamer(
	FString InStreamerId)
	: Impl(MakeUnique<FImpl>(MoveTemp(InStreamerId)))
{
}

FCesiumDISAircraftVideoStreamer::~FCesiumDISAircraftVideoStreamer()
{
	Stop();
}

bool FCesiumDISAircraftVideoStreamer::CanStart(
	UTextureRenderTarget2D* RenderTarget)
{
	return IsValid(RenderTarget);
}

bool FCesiumDISAircraftVideoStreamer::Start(
	UTextureRenderTarget2D* RenderTarget,
	int32 FrameRate,
	int32 BitrateKbps,
	const FString& SignallingServerURL,
	FString& OutError)
{
	OutError.Reset();
	if (!CanStart(RenderTarget))
	{
		OutError = TEXT("Cannot start aircraft video streaming without a valid render target.");
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			Warning,
			TEXT("%s StreamerId='%s'."),
			*OutError,
			*Impl->StreamerId);
		return false;
	}

	Stop();

	FModuleManager& ModuleManager = FModuleManager::Get();
	if (!ModuleManager.IsModuleLoaded(TEXT("PixelStreaming")))
	{
		ModuleManager.LoadModulePtr<IPixelStreamingModule>(
			TEXT("PixelStreaming"));
	}
	if (!ModuleManager.IsModuleLoaded(TEXT("PixelStreaming")))
	{
		OutError = TEXT("PixelStreaming module is unavailable.");
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			Warning,
			TEXT("%s StreamerId='%s'; SceneCapture preview remains available."),
			*OutError,
			*Impl->StreamerId);
		return false;
	}

	IPixelStreamingModule& Module = IPixelStreamingModule::Get();
	Impl->Streamer = Module.CreateStreamer(Impl->StreamerId);
	if (!Impl->Streamer)
	{
		OutError = TEXT("PixelStreaming failed to create the named streamer.");
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			Error,
			TEXT("%s StreamerId='%s'; SceneCapture preview remains available."),
			*OutError,
			*Impl->StreamerId);
		return false;
	}

	Impl->VideoInput =
		FPixelStreamingVideoInputRenderTarget::Create(RenderTarget);
	if (!Impl->VideoInput)
	{
		OutError = TEXT("PixelStreaming failed to create a render-target video input.");
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			Error,
			TEXT("%s StreamerId='%s'; SceneCapture preview remains available."),
			*OutError,
			*Impl->StreamerId);
		Stop();
		return false;
	}

	Impl->Streamer->SetStreamFPS(FMath::Max(1, FrameRate));
	Impl->Streamer->SetVideoInput(Impl->VideoInput);

	// Settings panel URL is the default; optional -PixelStreamingURL= overrides for ops.
	FString ResolvedSignallingUrl = SignallingServerURL;
	FString CommandLineSignallingUrl;
	if (FParse::Value(
			FCommandLine::Get(),
			TEXT("PixelStreamingURL="),
			CommandLineSignallingUrl) &&
		!CommandLineSignallingUrl.IsEmpty())
	{
		ResolvedSignallingUrl = CommandLineSignallingUrl;
	}

	ResolvedSignallingUrl.TrimStartAndEndInline();
	if (ResolvedSignallingUrl.IsEmpty())
	{
		OutError =
			TEXT("PixelStreaming signalling URL is empty; set 机载相机 signalling address/port or pass -PixelStreamingURL.");
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			Warning,
			TEXT("%s StreamerId='%s'; SceneCapture preview remains available."),
			*OutError,
			*Impl->StreamerId);
		Stop();
		return false;
	}

	Impl->Streamer->SetSignallingServerURL(ResolvedSignallingUrl);

	Impl->BindPlayerDelegates();
	Impl->Streamer->StartStreaming();
	if (!Impl->Streamer->IsStreaming())
	{
		OutError = FString::Printf(
			TEXT("PixelStreaming did not start for signalling URL '%s'."),
			*ResolvedSignallingUrl);
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			Log,
			TEXT("%s StreamerId='%s'; SceneCapture preview remains available."),
			*OutError,
			*Impl->StreamerId);
		Stop();
		return false;
	}

	if (BitrateKbps > 0)
	{
		UE_LOG(
			LogCesiumDISAircraftVideoStreamer,
			VeryVerbose,
			TEXT("StreamerId='%s' requested %d Kbps; UE 5.7 exposes bitrate as a process-wide setting, so the per-aircraft adapter leaves it unchanged."),
			*Impl->StreamerId,
			BitrateKbps);
	}
	return true;
}

void FCesiumDISAircraftVideoStreamer::Stop()
{
	Impl->UnbindPlayerDelegates();

	if (Impl->Streamer)
	{
		Impl->Streamer->StopStreaming();
		Impl->Streamer->SetVideoInput(nullptr);

		if (FModuleManager::Get().IsModuleLoaded(TEXT("PixelStreaming")))
		{
			IPixelStreamingModule::Get().DeleteStreamer(Impl->Streamer);
		}
	}

	Impl->VideoInput.Reset();
	Impl->Streamer.Reset();
	if (!Impl->ConnectedPlayers.IsEmpty())
	{
		Impl->ConnectedPlayers.Reset();
		Impl->NotifySubscriberCountChanged();
	}
}

bool FCesiumDISAircraftVideoStreamer::IsStreaming() const
{
	return Impl->Streamer && Impl->Streamer->IsStreaming();
}

void FCesiumDISAircraftVideoStreamer::SetMaxSubscribers(int32 MaxSubscribers)
{
	Impl->MaxSubscribers = FMath::Max(1, MaxSubscribers);
}

void FCesiumDISAircraftVideoStreamer::SetSubscriberCountChanged(
	TFunction<void(int32)> InCallback)
{
	Impl->SubscriberCountChanged = MoveTemp(InCallback);
}
