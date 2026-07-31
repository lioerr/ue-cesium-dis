// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含飞机相机类型定义头文件，用于飞机相机相关设置
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"
// 包含视觉配置头文件，其中定义了 ECesiumDISMovementMode 运动模式枚举
#include "CesiumDISVisualProfile.h" // ECesiumDISMovementMode

/**
 * 主菜单分类枚举
 * 用于区分主菜单中不同的设置类别
 */
enum class ECesiumDISMainMenuCategory : uint8
{
	Network = 0,       // 网络设置类别（DIS 网络监听配置等）
	Camera,            // 相机设置类别（视角控制相关）
	Visual,            // 视觉设置类别（图标显示、运动模式等）
	AircraftCamera     // 飞机相机设置类别（飞机跟随相机配置）
,
	Maps
};

/**
 * 瓦片集配置结构体
 * 用于存储 Cesium 地形或影像瓦片集的配置信息
 */
struct FCesiumDISTilesetConfig
{
	FString Name;              // 瓦片集的显示名称
	uint8 Source = 0;          // 数据源类型（0=从URL加载, 1=从Cesium Ion加载, 2=其他）
	int64 IonAssetID = 0;      // Cesium Ion 平台的资产 ID
	FString IonAccessToken;    // Cesium Ion 平台的访问令牌
	FString Url;               // 自定义数据源的 URL（当 Source 为 0 时使用）
	bool bEnabled = true;      // 是否启用此瓦片集
};

/**
 * 地形与影像配置结构体
 * 包含地形和影像两个瓦片集的配置，以及全局 Ion 访问令牌
 * 提供配置文件的加载、保存和清理功能
 */
struct FCesiumDISTerrainImageryConfig
{
	FCesiumDISTilesetConfig Terrain;    // 地形瓦片集配置
	FCesiumDISTilesetConfig Imagery;    // 影像瓦片集配置
	FString GlobalIonAccessToken;       // 全局 Ion 访问令牌（可用于地形和影像的默认令牌）

	/**
	 * 获取配置文件的存储路径
	 * @return 返回配置文件的完整路径字符串
	 */
	FString GetConfigFilePath() const;

	/**
	 * 从 JSON 配置文件中加载配置数据
	 * @return 成功加载返回 true，失败返回 false
	 */
	bool LoadFromFile();

	/**
	 * 将当前配置数据保存到 JSON 配置文件
	 * @return 成功保存返回 true，失败返回 false
	 */
	bool SaveToFile() const;

	/**
	 * 对配置数据进行清理和校验
	 * 去除字符串首尾空白，确保数值在有效范围内
	 */
	void Sanitize();
};

/**
 * 主菜单设置结构体
 * 包含 DIS 仿真的所有主菜单配置项，包括网络、相机、视觉等设置
 */
struct FCesiumDISMainMenuSettings
{
	FString ListenAddress = TEXT("0.0.0.0");   // DIS 网络监听地址，默认绑定所有网卡
	int32 UDPPort = 3001;                      // DIS UDP 通信端口号，默认 3001
	int32 ExerciseID = 1;                      // DIS 演习 ID，用于区分不同的仿真演习
	float EntityTimeoutSeconds = 30.f;         // 实体超时时间（秒），超过此时间未收到 PDU 则移除实体
	float OrbitSensitivity = 1.f;              // 相机环绕灵敏度，控制鼠标拖拽旋转的速度
	float ZoomSensitivity = 500.f;             // 相机缩放灵敏度，控制鼠标滚轮缩放的速度
	bool bShowIcons = true;                    // 是否显示实体图标
	float IconDistanceThresholdMeters = 1000.f;// 图标显示距离阈值（米），超过此距离不显示图标
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed; // 实体运动模式，默认为航位推算平滑
	FCesiumDISAircraftCameraGlobalSettings AircraftCamera; // 飞机跟随相机的设置

	void AddAircraftCameraSlot();
	bool RemoveAircraftCameraSlot(int32 Index);
	bool MoveAircraftCameraSlot(int32 FromIndex, int32 ToIndex);

	/**
	 * 获取运动模式的显示文本
	 * @param Mode - 运动模式枚举值
	 * @return 返回对应模式的中文显示文本
	 */
	static FString MovementModeDisplayText(ECesiumDISMovementMode Mode)
	{
		switch (Mode)
		{
		case ECesiumDISMovementMode::RawPDU: return TEXT("原始PDU");           // 原始 PDU 模式：直接使用 PDU 中的位置数据
		case ECesiumDISMovementMode::DeadReckoning: return TEXT("航位推算");    // 航位推算模式：使用 DR 算法推算位置
		case ECesiumDISMovementMode::DeadReckoningSmoothed: return TEXT("航位推算平滑"); // 航位推算平滑模式：DR 算法 + 平滑插值
		default: return TEXT("未知");                                          // 未知模式
		}
	}

	/**
	 * 循环切换运动模式
	 * 切换顺序：原始PDU -> 航位推算 -> 航位推算平滑 -> 原始PDU
	 * @param Mode - 当前运动模式
	 * @return 返回下一个运动模式
	 */
	static ECesiumDISMovementMode CycleMovementMode(ECesiumDISMovementMode Mode)
	{
		// 循环切换：原始PDU -> 航位推算 -> 航位推算平滑 -> 原始PDU
		switch (Mode)
		{
		case ECesiumDISMovementMode::RawPDU: return ECesiumDISMovementMode::DeadReckoning;              // 原始PDU 切换到 航位推算
		case ECesiumDISMovementMode::DeadReckoning: return ECesiumDISMovementMode::DeadReckoningSmoothed; // 航位推算 切换到 航位推算平滑
		default: return ECesiumDISMovementMode::RawPDU;                                                  // 航位推算平滑 切换回 原始PDU
		}
	}

	/**
	 * 对设置数据进行清理和校验
	 * 确保所有数值在合理范围内，避免非法配置
	 */
	void Sanitize()
	{
		// 去除监听地址的首尾空白字符
		ListenAddress.TrimStartAndEndInline();
		// 如果监听地址为空，则设置为默认值 "0.0.0.0"（监听所有网卡）
		if (ListenAddress.IsEmpty()) { ListenAddress = TEXT("0.0.0.0"); }
		// 将 UDP 端口限制在 1024~65535 的有效范围内（避免使用系统保留端口）
		UDPPort = FMath::Clamp(UDPPort, 1024, 65535);
		// 将演习 ID 限制在 0~255 范围内（DIS 协议中演习 ID 为单字节）
		ExerciseID = FMath::Clamp(ExerciseID, 0, 255);
		// 确保实体超时时间不小于 1 秒
		EntityTimeoutSeconds = FMath::Max(EntityTimeoutSeconds, 1.f);
		// 将环绕灵敏度限制在 0.01~10.0 范围内
		OrbitSensitivity = FMath::Clamp(OrbitSensitivity, 0.01f, 10.f);
		// 将缩放灵敏度限制在 1.0~5000.0 范围内
		ZoomSensitivity = FMath::Clamp(ZoomSensitivity, 1.f, 5000.f);
		// 将图标显示距离阈值限制在 10~1000000 米范围内
		IconDistanceThresholdMeters = FMath::Clamp(IconDistanceThresholdMeters, 10.f, 1000000.f);
		// 对飞机相机设置进行清理和校验
		AircraftCamera.Sanitize();
	}
};
