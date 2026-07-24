#pragma once

#include "CoreMinimal.h"
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"
#include "CesiumDISVisualProfile.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/Texture2D.h"
#include "CesiumDISSettings.generated.h"

USTRUCT(BlueprintType)
struct FCesiumDISReceiveSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 ExerciseID = 1;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive")
	bool bAutoConnectReceive = false;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive")
	FString ReceiveAddress = TEXT("0.0.0.0");

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive", meta = (ClampMin = "1024", ClampMax = "65535"))
	int32 ReceivePort = 3001;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive")
	bool bAllowLoopback = true;
};

USTRUCT(BlueprintType)
struct FCesiumDISVisualizationSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	bool bShowLabels = true;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	bool bShowIcons = true;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization", meta = (ClampMin = "10.0", ClampMax = "1000000.0"))
	float IconDistanceThresholdMeters = 1000.0f;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	TSoftObjectPtr<UTexture2D> DefaultEntityIcon;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	bool bShowTrails = false;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization", meta = (ClampMin = "2", ClampMax = "2000"))
	int32 MaxTrailPointsPerEntity = 120;
};

USTRUCT(BlueprintType)
struct FCesiumDISCameraSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "0.01", ClampMax = "10.0"))
	float OrbitRotationSensitivity = 1.0f;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "1.0", ClampMax = "10000.0"))
	float ZoomSensitivity = 500.0f;
};

USTRUCT(BlueprintType)
struct FCesiumDISCaptureHttpSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Capture HTTP")
	bool bEnableCaptureHttp = true;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Capture HTTP", meta = (ClampMin = "1024", ClampMax = "65535"))
	int32 Port = 8787;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Capture HTTP")
	bool bBindLocalhostOnly = true;

	/** Seconds to wait after posing the capture camera so Cesium can load tiles for that view. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Capture HTTP", meta = (ClampMin = "0.0", ClampMax = "60.0"))
	float TileSettleSeconds = 10.0f;
};

UCLASS(Config = Game, DefaultConfig, BlueprintType, meta = (DisplayName = "Cesium DIS"))
class CESIUM_DIS_API UCesiumDISSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Receive")
	FCesiumDISReceiveSettings Receive;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Entity", meta = (ClampMin = "1.0"))
	float EntityTimeoutSeconds = 30.0f;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Visualization")
	FCesiumDISVisualizationSettings Visualization;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Camera")
	FCesiumDISCameraSettings Camera;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Aircraft Camera")
	FCesiumDISAircraftCameraSettings AircraftCamera;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Capture HTTP")
	FCesiumDISCaptureHttpSettings CaptureHttp;
};
