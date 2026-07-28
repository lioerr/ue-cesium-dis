// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含实体视觉设置头文件（包含类型映射结构体）
#include "CesiumDISEntityVisualSettings.h"

/**
 * 实体目录结构体
 * 提供默认的实体类型到视觉资源的映射
 * 用于在配置文件中未定义映射时提供回退方案
 */
struct FCesiumDISEntityCatalog
{
	/**
	 * 创建默认的实体类型视觉映射列表
	 * 包含常见 DIS 实体类型（战斗机、运输机、直升机等）的默认模型和特效配置
	 * @return 返回默认映射数组
	 */
	static TArray<FCesiumDISEntityTypeVisualMapping> MakeDefaultMappings();
};
