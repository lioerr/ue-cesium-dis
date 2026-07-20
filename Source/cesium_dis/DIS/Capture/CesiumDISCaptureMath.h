#pragma once
#include "CesiumDISCaptureTypes.h"

struct FCesiumDISCaptureMath
{
	static float HorizontalFovDegrees(int32 Width, double Fx);
	static FVector EnuVectorToEsu(const FVector& Enu);
	static FRotator EnuQuatToEsuRotator(const FQuat& CamToEnu);
	static bool MergeWithDefaults(const FCesiumDISCaptureRequest& In, FCesiumDISCaptureRequest& Out, FString& OutError);
	static bool ParseFormat(const FString& Text, ECesiumDISCaptureImageFormat& OutFormat);
};
