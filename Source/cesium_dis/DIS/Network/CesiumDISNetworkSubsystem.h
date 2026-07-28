// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含网络类型定义头文件（Socket 状态等）
#include "CesiumDISNetworkTypes.h"
// 包含 DIS 全局设置头文件（接收设置等）
#include "CesiumDISSettings.h"
// 包含游戏实例子系统基类头文件
#include "Subsystems/GameInstanceSubsystem.h"
// 包含生成的反射代码头文件
#include "CesiumDISNetworkSubsystem.generated.h"

// 前置声明：GRILL DIS 的 UDP 子系统类
class UUDPSubsystem;

/**
 * Cesium DIS 网络子系统类
 * 继承自 UGameInstanceSubsystem，在整个游戏实例生命周期内存在
 * 负责管理 DIS UDP 网络接收 Socket 的创建、关闭和状态查询
 * 底层使用 GRILL DIS 插件的 UUDPSubsystem 来处理实际的网络通信
 */
UCLASS()
class CESIUM_DIS_API UCesiumDISNetworkSubsystem : public UGameInstanceSubsystem
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	// 子系统初始化函数（游戏实例启动时调用）
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	// 子系统反初始化函数（游戏实例关闭时调用）
	virtual void Deinitialize() override;

	/**
	 * 开始接收 DIS UDP 数据
	 * @param Settings - 接收设置（地址、端口、演习 ID 等）
	 * @return 成功启动返回 true，失败返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Network")
	bool StartReceive(const FCesiumDISReceiveSettings& Settings);

	/**
	 * 停止接收 DIS UDP 数据
	 */
	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Network")
	void StopReceive();

	/**
	 * 获取当前接收 Socket 的状态
	 * @return 返回接收 Socket 状态的常引用
	 */
	const FCesiumDISReceiveSocketStatus& GetReceiveStatus() const { return ReceiveStatus; }

private:
	// GRILL DIS 的 UDP 子系统对象（负责底层 UDP Socket 操作）
	UPROPERTY(Transient)
	TObjectPtr<UUDPSubsystem> UdpSubsystem = nullptr;

	// 当前接收 Socket 的状态信息
	FCesiumDISReceiveSocketStatus ReceiveStatus;
};
