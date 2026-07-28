// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含机载相机类型定义头文件
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"
// 包含 DIS PDU 主包含文件
#include "PDUMasterInclude.h"
// 包含 Object 基类头文件
#include "UObject/Object.h"
// 包含生成的反射代码头文件
#include "CesiumDISAircraftCameraService.generated.h"

// 前置声明：DIS 实体 Actor
class ACesiumDISEntityActor;
// 前置声明：机载相机组件
class UCesiumDISAircraftCameraComponent;
// 前置声明：纹理渲染目标
class UTextureRenderTarget2D;

/**
 * 机载相机记录结构体
 * 存储单个实体的相机组件和参数覆盖
 */
USTRUCT()
struct FCesiumDISAircraftCameraRecord
{
	// 生成反射代码宏
	GENERATED_BODY()

	// 相机组件指针
	UPROPERTY(Transient)
	TObjectPtr<UCesiumDISAircraftCameraComponent> Camera = nullptr;

	// 实体级参数覆盖
	FCesiumDISAircraftCameraOverrides Overrides;
};

/**
 * 机载相机服务类
 * 管理所有 DIS 飞机实体的机载相机
 * 负责相机的注册/注销、启用/禁用、配置管理
 * 使用按需激活策略：仅在有预览请求或流订阅者时才启用相机捕获
 */
UCLASS()
class CESIUM_DIS_API UCesiumDISAircraftCameraService : public UObject
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	/**
	 * 检查 PDU 是否为飞机类型
	 * @param Pdu - DIS 实体状态 PDU
	 * @return 如果实体类型为飞机则返回 true
	 */
	static bool IsAircraftPdu(const FEntityStatePDU& Pdu);

	/**
	 * 注册实体（为实体创建机载相机）
	 * @param EntityID - DIS 实体 ID
	 * @param Entity - 实体 Actor
	 * @param Overrides - 实体级参数覆盖（可选）
	 */
	void RegisterEntity(
		const FEntityID& EntityID,
		ACesiumDISEntityActor* Entity,
		const FCesiumDISAircraftCameraOverrides& Overrides = FCesiumDISAircraftCameraOverrides());

	/**
	 * 注销实体
	 * @param EntityID - DIS 实体 ID
	 */
	void UnregisterEntity(const FEntityID& EntityID);

	// 查询相机是否已启用
	bool IsCameraEnabled(const FEntityID& EntityID) const;
	// 设置相机是否启用
	void SetCameraEnabled(const FEntityID& EntityID, bool bEnabled);
	// 设置预览请求状态
	void SetPreviewRequested(const FEntityID& EntityID, bool bRequested);
	// 获取渲染目标
	UTextureRenderTarget2D* GetRenderTarget(const FEntityID& EntityID) const;
	// 获取流媒体 ID
	FString GetStreamerId(const FEntityID& EntityID) const;
	// 尝试获取配置
	bool TryGetConfiguration(const FEntityID& EntityID, FCesiumDISAircraftCameraConfig& OutConfig) const;
	// 将全局默认设置应用到所有实体
	void ApplyGlobalDefaultsToAll();
	// 释放所有资源
	void ReleaseAll();

private:
	/**
	 * 根据参数覆盖生成最终配置
	 * @param Overrides - 实体级参数覆盖
	 * @return 返回合并后的最终配置
	 */
	FCesiumDISAircraftCameraConfig MakeConfiguration(
		const FCesiumDISAircraftCameraOverrides& Overrides) const;

	// 实体 ID → 相机记录的映射表
	UPROPERTY(Transient)
	TMap<FEntityID, FCesiumDISAircraftCameraRecord> CameraRecords;
};
