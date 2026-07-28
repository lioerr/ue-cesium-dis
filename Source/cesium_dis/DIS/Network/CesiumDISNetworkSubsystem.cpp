// 包含对应的头文件
#include "CesiumDISNetworkSubsystem.h"

// 包含游戏实例头文件，用于获取子系统
#include "Engine/GameInstance.h"
// 包含 GRILL DIS 的 UDP 子系统头文件
#include "UDPSubsystem.h"

// 子系统初始化函数
void UCesiumDISNetworkSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// 调用父类初始化
	Super::Initialize(Collection);
	// 从游戏实例获取 GRILL DIS 的 UDP 子系统
	UdpSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UUDPSubsystem>() : nullptr;
}

// 子系统反初始化函数
void UCesiumDISNetworkSubsystem::Deinitialize()
{
	// 停止接收
	StopReceive();
	// 清空 UDP 子系统指针
	UdpSubsystem = nullptr;
	// 调用父类反初始化
	Super::Deinitialize();
}

// 开始接收 DIS UDP 数据
bool UCesiumDISNetworkSubsystem::StartReceive(const FCesiumDISReceiveSettings& Settings)
{
	// 更新接收状态中的地址和端口
	ReceiveStatus.Address = Settings.ReceiveAddress;
	ReceiveStatus.Port = Settings.ReceivePort;
	// 清空错误信息
	ReceiveStatus.LastError.Empty();

	// 如果已经在监听，直接返回成功
	if (ReceiveStatus.IsListening())
	{
		return true;
	}

	// 如果 UDP 子系统不可用
	if (!UdpSubsystem)
	{
		ReceiveStatus.LastError = TEXT("GRILL UDP subsystem is unavailable");
		return false;
	}

	// 构建 Socket 设置
	FReceiveSocketSettings SocketSettings;
	SocketSettings.bAllowLoopback = Settings.bAllowLoopback;           // 是否允许回环
	SocketSettings.bReceiveDataOnGameThread = true;                    // 在游戏线程上接收数据
	SocketSettings.SocketDescription = TEXT("cesium_dis_receive_socket"); // Socket 描述

	// 尝试打开接收 Socket
	int32 NewSocketID = INDEX_NONE;
	if (!UdpSubsystem->OpenReceiveSocket(SocketSettings, NewSocketID, Settings.ReceiveAddress, Settings.ReceivePort))
	{
		// 打开失败，记录错误
		ReceiveStatus.ReceiveSocketID = INDEX_NONE;
		ReceiveStatus.LastError = FString::Printf(TEXT("Failed to listen on %s:%d"), *Settings.ReceiveAddress, Settings.ReceivePort);
		return false;
	}

	// 记录新的 Socket ID
	ReceiveStatus.ReceiveSocketID = NewSocketID;
	// 输出日志
	UE_LOG(LogTemp, Log, TEXT("Cesium DIS receive socket listening on %s:%d ExerciseID=%d"), *Settings.ReceiveAddress, Settings.ReceivePort, Settings.ExerciseID);
	return true;
}

// 停止接收 DIS UDP 数据
void UCesiumDISNetworkSubsystem::StopReceive()
{
	// 如果 UDP 子系统存在且正在监听
	if (UdpSubsystem && ReceiveStatus.IsListening())
	{
		// 关闭接收 Socket
		UdpSubsystem->CloseReceiveSocket(ReceiveStatus.ReceiveSocketID);
	}
	// 重置 Socket ID
	ReceiveStatus.ReceiveSocketID = INDEX_NONE;
}
