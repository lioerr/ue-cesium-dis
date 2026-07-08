#pragma once

#include "CoreMinimal.h"
#include "CesiumDISVisualProfile.h"
#include "Engine/DeveloperSettings.h"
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

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive")
	bool bReceiveMulticast = false;
};

USTRUCT(BlueprintType)
struct FCesiumDISSendSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Send", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 ExerciseID = 1;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Send", meta = (ClampMin = "0", ClampMax = "65535"))
	int32 SiteID = 1;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Send", meta = (ClampMin = "0", ClampMax = "65535"))
	int32 ApplicationID = 1;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Send")
	bool bAutoConnectSend = false;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Send")
	FString SendAddress = TEXT("127.0.0.1");

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Send", meta = (ClampMin = "1024", ClampMax = "65535"))
	int32 SendPort = 3001;
};

USTRUCT(BlueprintType)
struct FCesiumDISVisualizationSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	bool bShowLabels = true;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	bool bShowIcons = false;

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

UCLASS(Config = Game, DefaultConfig, BlueprintType, meta = (DisplayName = "Cesium DIS"))
class CESIUM_DIS_API UCesiumDISSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Receive")
	FCesiumDISReceiveSettings Receive;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Send")
	FCesiumDISSendSettings Send;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Entity", meta = (ClampMin = "1.0"))
	float EntityTimeoutSeconds = 30.0f;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Visualization")
	FCesiumDISVisualizationSettings Visualization;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Camera")
	FCesiumDISCameraSettings Camera;
};
