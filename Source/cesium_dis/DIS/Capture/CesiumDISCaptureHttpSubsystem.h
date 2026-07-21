#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCaptureTypes.h"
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

private:
	void OnPostWorldInit(UWorld* World, const UWorld::InitializationValues IVS);
	void OnWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);

	void TryStartHttp(UWorld* World);
	void StopHttp();

	bool HandleCaptureRequest(const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete);

	static TUniquePtr<FHttpServerResponse> MakeJsonError(int32 HttpStatus, const FString& Message);
	static TUniquePtr<FHttpServerResponse> MakeCaptureResponse(const FCesiumDISCaptureResult& Result);
	static bool ParseCaptureRequest(const FHttpServerRequest& Request, FCesiumDISCaptureRequest& OutRequest, FString& OutError);
	static bool IsLoopbackPeer(const FHttpServerRequest& Request);
	static UWorld* ResolveGameWorld();

	UPROPERTY(Transient)
	TObjectPtr<UCesiumDISCaptureService> Service = nullptr;

	TSharedPtr<IHttpRouter> HttpRouter;
	FHttpRouteHandle RouteHandle;
	int32 ListeningPort = 0;
	bool bListening = false;
	volatile int32 bBusy = 0;

	FDelegateHandle PostWorldInitHandle;
	FDelegateHandle WorldCleanupHandle;
};
