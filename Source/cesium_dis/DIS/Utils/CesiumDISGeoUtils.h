// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"

/**
 * DIS 地理工具结构体
 * 提供地理坐标格式化和转换的静态工具函数
 * 包括 ECEF（地心地固坐标系）到 LLA（经纬高）的转换等
 */
struct FCesiumDISGeoUtils
{
	/**
	 * 格式化 ECEF 坐标为可读字符串
	 * @param Ecef - ECEF 坐标向量（单位：米）
	 * @return 返回格式化字符串（如 "1234567.8 / 2345678.9 / 3456789.0 m"），无效时返回 "N/A"
	 */
	static FString FormatEcefSummary(const FVector& Ecef);

	/**
	 * 格式化 ECEF 坐标为经纬高可读字符串
	 * @param Ecef - ECEF 坐标向量（单位：米）
	 * @return 返回格式化字符串（如 "lat=39.908700° lon=116.397400° alt=50m"），无效时返回 "N/A"
	 */
	static FString FormatLlaSummary(const FVector& Ecef);

	/**
	 * 将 ECEF 坐标转换为经纬高坐标
	 * 使用 WGS84 椭球模型进行转换
	 * @param Ecef - ECEF 坐标向量（单位：米）
	 * @param OutLatDeg - 输出：纬度（度）
	 * @param OutLonDeg - 输出：经度（度）
	 * @param OutAltMeters - 输出：海拔高度（米）
	 */
	static void EcefToLla(const FVector& Ecef, double& OutLatDeg, double& OutLonDeg, double& OutAltMeters);
};
