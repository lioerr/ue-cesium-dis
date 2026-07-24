#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCaptureTypes.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "HttpRequestHandler.h"
#include "HttpRouteHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CesiumDISCaptureHttpSubsystem.generated.h"

class IHttpRouter;
class UCesiumDISCaptureService;
struct FHttpServerRequest;
struct FHttpServerResponse;

UCLASS()
class CESIUM_DIS_API UCesiumDISCaptureHttpSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool IsShuttingDown();
	void ReleaseCaptureBusy();

	static TUniquePtr<FHttpServerResponse> MakeJsonError(int32 HttpStatus, const FString& Message);
	static TUniquePtr<FHttpServerResponse> MakeCaptureResponse(const FCesiumDISCaptureResult& Result);

private:
	struct FPendingCapture
	{
		FHttpResultCallback OnComplete;
		FCesiumDISCaptureRequest Request;
		TWeakObjectPtr<UWorld> World;
		float SettleSeconds = 0.0f;
		float ElapsedSeconds = 0.0f;
		bool bPrepared = false;
	};

	void OnPostWorldInit(UWorld* World, const UWorld::InitializationValues IVS);
	void OnWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);
	bool TickRetryStart(float DeltaTime);
	bool TickPendingCapture(float DeltaTime);
	void CancelPendingCapture(int32 HttpStatus, const FString& Message);

	void TryStartHttp(UWorld* World);
	/** @param bPermanent When true (Deinitialize), reject new captures; world cleanup uses false so HTTP can restart. */
	void StopHttp(bool bPermanent);

	bool HandleCaptureRequest(const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete);
	void BeginDeferredCapture(const FCesiumDISCaptureRequest& Request, UWorld* World, float SettleSeconds, const FHttpResultCallback& OnComplete);

	static bool ParseCaptureRequest(const FHttpServerRequest& Request, FCesiumDISCaptureRequest& OutRequest, FString& OutError);
	static bool IsLoopbackPeer(const FHttpServerRequest& Request);
	static UWorld* ResolveGameWorld();

	UPROPERTY(Transient)
	TObjectPtr<UCesiumDISCaptureService> Service = nullptr;

	TSharedPtr<IHttpRouter> HttpRouter;
	FHttpRouteHandle RouteHandle;
	int32 ListeningPort = 0;
	bool bListening = false;
	int32 bBusy = 0;
	int32 bShuttingDown = 0;

	TUniquePtr<FPendingCapture> PendingCapture;

	FDelegateHandle PostWorldInitHandle;
	FDelegateHandle WorldCleanupHandle;
	FTSTicker::FDelegateHandle TickerHandle;
	FTSTicker::FDelegateHandle CaptureTickerHandle;
};
