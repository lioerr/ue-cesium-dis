// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含飞机相机类型定义头文件
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"
// 包含视觉配置头文件，其中定义了运动模式枚举
#include "CesiumDISVisualProfile.h"
// 包含开发者设置基类头文件，用于在项目设置中显示自定义配置
#include "Engine/DeveloperSettings.h"
// 包含 Texture2D 头文件，用于引用默认实体图标纹理
#include "Engine/Texture2D.h"
// 包含生成的反射代码头文件
#include "CesiumDISSettings.generated.h"

/**
 * DIS 接收设置结构体
 * 用于配置 DIS 网络接收相关的参数
 */
USTRUCT(BlueprintType)
struct FCesiumDISReceiveSettings
{
	// 生成反射代码宏
	GENERATED_BODY()

	// DIS 演习 ID（0~255），用于区分不同的仿真演习
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 ExerciseID = 1;

	// 是否在游戏开始时自动连接接收 DIS 数据
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive")
	bool bAutoConnectReceive = false;

	// DIS 接收监听地址，默认 "0.0.0.0" 表示监听所有网卡
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive")
	FString ReceiveAddress = TEXT("0.0.0.0");

	// DIS 接收 UDP 端口号，范围 1024~65535，默认 3001
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive", meta = (ClampMin = "1024", ClampMax = "65535"))
	int32 ReceivePort = 3001;

	// 是否允许接收本机回环数据（用于本机自测场景）
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive")
	bool bAllowLoopback = true;
};

/**
 * DIS 可视化设置结构体
 * 用于配置实体在场景中的视觉表现（标签、图标、轨迹等）
 */
USTRUCT(BlueprintType)
struct FCesiumDISVisualizationSettings
{
	// 生成反射代码宏
	GENERATED_BODY()

	// 是否显示实体标签（文字标注）
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	bool bShowLabels = true;

	// 是否显示实体图标
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	bool bShowIcons = true;

	// 图标显示距离阈值（米），超过此距离不显示图标，范围 10~1000000
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization", meta = (ClampMin = "10.0", ClampMax = "1000000.0"))
	float IconDistanceThresholdMeters = 1000.0f;

	// 默认实体图标纹理（软引用，未配置时使用内置默认图标）
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	TSoftObjectPtr<UTexture2D> DefaultEntityIcon;

	// 是否显示实体运动轨迹
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	bool bShowTrails = false;

	// 每个实体轨迹的最大点数，范围 2~2000，超过则自动丢弃旧点
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization", meta = (ClampMin = "2", ClampMax = "2000"))
	int32 MaxTrailPointsPerEntity = 120;
};

/**
 * DIS 相机设置结构体
 * 用于配置场景相机的控制灵敏度
 */
USTRUCT(BlueprintType)
struct FCesiumDISCameraSettings
{
	// 生成反射代码宏
	GENERATED_BODY()

	// 相机环绕旋转灵敏度，控制鼠标拖拽旋转速度，范围 0.01~10.0
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "0.01", ClampMax = "10.0"))
	float OrbitRotationSensitivity = 1.0f;

	// 相机缩放灵敏度，控制鼠标滚轮缩放速度，范围 1.0~10000.0
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Camera", meta = (ClampMin = "1.0", ClampMax = "10000.0"))
	float ZoomSensitivity = 500.0f;
};

/**
 * DIS 截图 HTTP 服务设置结构体
 * 用于配置截图功能的 HTTP 服务参数
 */
USTRUCT(BlueprintType)
struct FCesiumDISCaptureHttpSettings
{
	// 生成反射代码宏
	GENERATED_BODY()

	// 是否启用截图 HTTP 服务
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Capture HTTP")
	bool bEnableCaptureHttp = true;

	// 截图 HTTP 服务监听端口，范围 1024~65535，默认 8787
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Capture HTTP", meta = (ClampMin = "1024", ClampMax = "65535"))
	int32 Port = 8787;

	// 是否仅绑定到 localhost（仅本机可访问），true 则只监听 127.0.0.1
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Capture HTTP")
	bool bBindLocalhostOnly = true;

	// 截图前等待 Cesium 瓦片加载的停留时间（秒），范围 0~60，确保场景完全加载后再截图
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Capture HTTP", meta = (ClampMin = "0.0", ClampMax = "60.0"))
	float TileSettleSeconds = 10.0f;
};

/**
 * Cesium DIS 全局设置类
 * 继承自 UDeveloperSettings，在项目设置面板中显示配置项
 * 所有配置项会自动保存到 DefaultGame.ini 配置文件中
 */
UCLASS(Config = Game, DefaultConfig, BlueprintType, meta = (DisplayName = "Cesium DIS"))
class CESIUM_DIS_API UCesiumDISSettings : public UDeveloperSettings
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	// DIS 接收设置（演习 ID、监听地址、端口等）
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Receive")
	FCesiumDISReceiveSettings Receive;

	// 实体超时时间（秒），超过此时间未收到 PDU 则移除实体，最小值 1.0
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Entity", meta = (ClampMin = "1.0"))
	float EntityTimeoutSeconds = 30.0f;

	// 实体运动模式（原始 PDU / 航位推算 / 航位推算平滑），默认为航位推算平滑
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	// 可视化设置（标签、图标、轨迹等）
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Visualization")
	FCesiumDISVisualizationSettings Visualization;

	// 相机设置（旋转灵敏度、缩放灵敏度）
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Camera")
	FCesiumDISCameraSettings Camera;

	// 飞机相机设置（跟随特定飞机实体的相机配置）
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Aircraft Camera")
	FCesiumDISAircraftCameraGlobalSettings AircraftCamera;

	// 截图 HTTP 服务设置
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Capture HTTP")
	FCesiumDISCaptureHttpSettings CaptureHttp;
};
