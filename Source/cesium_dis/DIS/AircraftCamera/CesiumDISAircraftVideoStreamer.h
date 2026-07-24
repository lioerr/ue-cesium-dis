#pragma once

#include "CoreMinimal.h"

class UTextureRenderTarget2D;

class CESIUM_DIS_API FCesiumDISAircraftVideoStreamer
{
public:
	explicit FCesiumDISAircraftVideoStreamer(FString InStreamerId);
	~FCesiumDISAircraftVideoStreamer();

	static bool CanStart(UTextureRenderTarget2D* RenderTarget);
	bool Start(
		UTextureRenderTarget2D* RenderTarget,
		int32 FrameRate,
		int32 BitrateKbps,
		const FString& SignallingServerURL,
		FString& OutError);
	void Stop();
	bool IsStreaming() const;

	void SetMaxSubscribers(int32 MaxSubscribers);
	void SetSubscriberCountChanged(TFunction<void(int32)> InCallback);

private:
	struct FImpl;
	TUniquePtr<FImpl> Impl;
};
