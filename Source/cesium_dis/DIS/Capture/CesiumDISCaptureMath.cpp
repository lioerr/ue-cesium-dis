#include "CesiumDISCaptureMath.h"

float FCesiumDISCaptureMath::HorizontalFovDegrees(int32 Width, double Fx)
{
	if (Width <= 0 || Fx <= 0.0)
	{
		return 90.f;
	}
	return static_cast<float>(FMath::RadiansToDegrees(2.0 * FMath::Atan(static_cast<double>(Width) / (2.0 * Fx))));
}

FVector FCesiumDISCaptureMath::EnuVectorToEsu(const FVector& Enu)
{
	return FVector(Enu.X, -Enu.Y, Enu.Z);
}

FRotator FCesiumDISCaptureMath::EnuQuatToEsuRotator(const FQuat& CamToEnu)
{
	// R_esu = T * R_enu, T = diag(1,-1,1)
	const FMatrix R_enu = CamToEnu.ToMatrix();
	const FMatrix T(
		FPlane(1, 0, 0, 0),
		FPlane(0, -1, 0, 0),
		FPlane(0, 0, 1, 0),
		FPlane(0, 0, 0, 1));
	const FMatrix R_esu = T * R_enu;
	return R_esu.Rotator();
}

bool FCesiumDISCaptureMath::ParseFormat(const FString& Text, ECesiumDISCaptureImageFormat& OutFormat)
{
	const FString Lower = Text.ToLower();
	if (Lower == TEXT("png"))
	{
		OutFormat = ECesiumDISCaptureImageFormat::Png;
		return true;
	}
	if (Lower == TEXT("jpeg") || Lower == TEXT("jpg"))
	{
		OutFormat = ECesiumDISCaptureImageFormat::Jpeg;
		return true;
	}
	return false;
}

bool FCesiumDISCaptureMath::MergeWithDefaults(const FCesiumDISCaptureRequest& In, FCesiumDISCaptureRequest& Out, FString& OutError)
{
	Out = In;
	if (!In.bHasLat || !In.bHasLon || !In.bHasAlt || !In.bHasQuat)
	{
		OutError = TEXT("missing lat/lon/alt/quat");
		return false;
	}
	if (!In.bHasWidth)
	{
		Out.Width = FCesiumDISCaptureDefaults::Width;
	}
	if (!In.bHasHeight)
	{
		Out.Height = FCesiumDISCaptureDefaults::Height;
	}
	if (!In.bHasFx)
	{
		Out.Fx = FCesiumDISCaptureDefaults::Fx;
	}
	if (!In.bHasFy)
	{
		Out.Fy = FCesiumDISCaptureDefaults::Fy;
	}
	if (!In.bHasCx)
	{
		Out.Cx = FCesiumDISCaptureDefaults::Cx;
	}
	if (!In.bHasCy)
	{
		Out.Cy = FCesiumDISCaptureDefaults::Cy;
	}
	if (!In.bHasFormat)
	{
		Out.Format = ECesiumDISCaptureImageFormat::Png;
	}
	if (!In.bHasJpegQuality)
	{
		Out.JpegQuality = FCesiumDISCaptureDefaults::JpegQuality;
	}

	if (Out.Width <= 0 || Out.Height <= 0
		|| Out.Width > FCesiumDISCaptureDefaults::MaxDimension
		|| Out.Height > FCesiumDISCaptureDefaults::MaxDimension)
	{
		OutError = TEXT("invalid width/height");
		return false;
	}
	if (!(Out.Fx > 0.0) || !FMath::IsFinite(Out.Fx))
	{
		OutError = TEXT("invalid fx");
		return false;
	}
	Out.JpegQuality = FMath::Clamp(Out.JpegQuality, 1, 100);
	OutError.Reset();
	return true;
}
