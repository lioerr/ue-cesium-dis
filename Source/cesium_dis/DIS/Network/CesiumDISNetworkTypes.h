// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"

/**
 * DIS 接收 Socket 状态结构体
 * 用于跟踪 UDP 接收 Socket 的状态信息
 */
struct FCesiumDISReceiveSocketStatus
{
	// 接收 Socket 的 ID（由 GRILL UDP 子系统分配），-1 表示未创建
	int32 ReceiveSocketID = INDEX_NONE;
	// 监听地址（如 "0.0.0.0" 或 "127.0.0.1"）
	FString Address = TEXT("0.0.0.0");
	// 监听端口号（默认 3001）
	int32 Port = 3001;
	// 最近的错误信息（空字符串表示无错误）
	FString LastError;

	/**
	 * 检查是否正在监听
	 * @return 如果 Socket ID 有效（非 -1）则返回 true，表示正在监听
	 */
	bool IsListening() const
	{
		return ReceiveSocketID != INDEX_NONE;
	}
};
