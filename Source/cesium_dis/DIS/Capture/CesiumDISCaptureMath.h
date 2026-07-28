// 头文件保护宏，防止头文件被重复包含
#pragma once
// 包含截图类型定义头文件
#include "CesiumDISCaptureTypes.h"

/**
 * 截图数学工具结构体
 * 提供坐标转换、FOV 计算和请求合并等静态工具函数
 */
struct FCesiumDISCaptureMath
{
	/**
	 * 根据图像宽度和焦距计算水平视场角
	 * @param Width - 图像宽度（像素）
	 * @param Fx - X 方向焦距（像素）
	 * @return 返回水平视场角（度），无效输入返回90度
	 */
	static float HorizontalFovDegrees(int32 Width, double Fx);

	/**
	 * 将 ENU（东-北-上）向量转换为 ESU（东-南-上）向量
	 * ENU 和 ESU 的区别在于 Y 轴方向相反（北 vs 南）
	 * @param Enu - ENU 坐标系下的向量
	 * @return 返回 ESU 坐标系下的向量
	 */
	static FVector EnuVectorToEsu(const FVector& Enu);

	/**
	 * 将 ENU 坐标系下的四元数转换为 ESU 坐标系下的旋转器
	 * @param CamToEnu - 相机相对于 ENU 的姿态四元数
	 * @return 返回 ESU 坐标系下的旋转器
	 */
	static FRotator EnuQuatToEsuRotator(const FQuat& CamToEnu);

	/**
	 * 将请求与默认值合并，并验证参数有效性
	 * @param In - 输入请求
	 * @param Out - 输出请求（合并默认值后）
	 * @param OutError - 输出错误信息
	 * @return 合并并验证成功返回 true
	 */
	static bool MergeWithDefaults(const FCesiumDISCaptureRequest& In, FCesiumDISCaptureRequest& Out, FString& OutError);

	/**
	 * 解析图像格式字符串
	 * @param Text - 格式文本（"png" 或 "jpeg"/"jpg"）
	 * @param OutFormat - 输出格式枚举
	 * @return 解析成功返回 true
	 */
	static bool ParseFormat(const FString& Text, ECesiumDISCaptureImageFormat& OutFormat);
};
