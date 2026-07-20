#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCaptureTypes.generated.h"

UENUM()
enum class ECesiumDISCaptureImageFormat : uint8
{
	Png,
	Jpeg
};

struct FCesiumDISCaptureDefaults
{
	static constexpr int32 Width = 640;
	static constexpr int32 Height = 480;
	static constexpr double Fx = 1242.1626064277;
	static constexpr double Fy = 1114.17905697451;
	static constexpr double Cx = 317.427065242113;
	static constexpr double Cy = 246.693924281846;
	static constexpr int32 JpegQuality = 90;
	static constexpr int32 MaxDimension = 4096;
};

struct FCesiumDISCaptureRequest
{
	bool bHasLat = false;
	bool bHasLon = false;
	bool bHasAlt = false;
	bool bHasQuat = false;
	double Lat = 0.0;
	double Lon = 0.0;
	double Alt = 0.0;
	// Camera-local (UE: +X fwd, +Y right, +Z up) relative to ENU.
	// JSON quat order is w,x,y,z; FQuat ctor is (X, Y, Z, W).
	FQuat Quat = FQuat::Identity;

	bool bHasWidth = false;
	bool bHasHeight = false;
	bool bHasFx = false;
	bool bHasFy = false;
	bool bHasCx = false;
	bool bHasCy = false;
	bool bHasFormat = false;
	bool bHasJpegQuality = false;
	int32 Width = FCesiumDISCaptureDefaults::Width;
	int32 Height = FCesiumDISCaptureDefaults::Height;
	double Fx = FCesiumDISCaptureDefaults::Fx;
	double Fy = FCesiumDISCaptureDefaults::Fy;
	double Cx = FCesiumDISCaptureDefaults::Cx;
	double Cy = FCesiumDISCaptureDefaults::Cy;
	ECesiumDISCaptureImageFormat Format = ECesiumDISCaptureImageFormat::Png;
	int32 JpegQuality = FCesiumDISCaptureDefaults::JpegQuality;
};

struct FCesiumDISCaptureResult
{
	bool bSuccess = false;
	int32 HttpStatus = 500;
	FString Error;
	FString ContentType;
	TArray<uint8> ImageBytes;
};
