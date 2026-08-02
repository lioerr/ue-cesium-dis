// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含生成的反射代码头文件
#include "CesiumDISCaptureTypes.generated.h"

/**
 * 截图图像格式枚举
 */
UENUM()
enum class ECesiumDISCaptureImageFormat : uint8
{
	Png,    // PNG 格式（无损压缩）
	Jpeg    // JPEG 格式（有损压缩）
};

/**
 * 截图默认参数结构体
 * 提供相机内参和图像参数的默认值
 */
struct FCesiumDISCaptureDefaults
{
	static constexpr int32 Width = 640;                      // 默认图像宽度（像素）
	static constexpr int32 Height = 480;                     // 默认图像高度（像素）
	static constexpr double Fx = 1242.1626064277;            // 默认 X 方向焦距（像素）
	static constexpr double Fy = 1114.17905697451;           // 默认 Y 方向焦距（像素）
	static constexpr double Cx = 317.427065242113;           // 默认主点 X 坐标（像素）
	static constexpr double Cy = 246.693924281846;           // 默认主点 Y 坐标（像素）
	static constexpr int32 JpegQuality = 90;                 // 默认 JPEG 质量（1~100）
	static constexpr int32 MaxDimension = 4096;              // 最大图像尺寸（像素）
};

/**
 * 截图请求结构体
 * 包含截图所需的相机位姿、内参和图像格式等参数
 */
struct FCesiumDISCaptureRequest
{
	// ===== 位姿参数存在标志 =====
	bool bHasLat = false;       // 是否提供了纬度
	bool bHasLon = false;       // 是否提供了经度
	bool bHasAlt = false;       // 是否提供了高度
	bool bHasQuat = false;      // 是否提供了姿态四元数

	// ===== 相机位姿 =====
	double Lat = 0.0;           // 纬度（度）
	double Lon = 0.0;           // 经度（度）
	double Alt = 0.0;           // 海拔高度（米）
	// 相机局部坐标系（UE: +X前, +Y右, +Z上）相对于本地 ESU（东-南-上）坐标系的姿态四元数，
	// 即 UCesiumGlobeAnchorComponent::SetEastSouthUpRotation 接受的旋转；
	// 客户端应发送 FRotator(Pitch, heading - 90, Roll).Quaternion()（heading 0 = 正北）。
	// JSON 中四元数顺序为 w,x,y,z；FQuat 构造函数顺序为 (X, Y, Z, W)
	FQuat Quat = FQuat::Identity;

	// ===== 内参和格式存在标志 =====
	bool bHasWidth = false;         // 是否提供了宽度
	bool bHasHeight = false;        // 是否提供了高度
	bool bHasFx = false;            // 是否提供了 X 焦距
	bool bHasFy = false;            // 是否提供了 Y 焦距
	bool bHasCx = false;            // 是否提供了主点 X
	bool bHasCy = false;            // 是否提供了主点 Y
	bool bHasFormat = false;        // 是否提供了图像格式
	bool bHasJpegQuality = false;   // 是否提供了 JPEG 质量

	// ===== 内参和格式参数（使用默认值） =====
	int32 Width = FCesiumDISCaptureDefaults::Width;              // 图像宽度
	int32 Height = FCesiumDISCaptureDefaults::Height;            // 图像高度
	double Fx = FCesiumDISCaptureDefaults::Fx;                   // X 方向焦距
	double Fy = FCesiumDISCaptureDefaults::Fy;                   // Y 方向焦距
	double Cx = FCesiumDISCaptureDefaults::Cx;                   // 主点 X 坐标
	double Cy = FCesiumDISCaptureDefaults::Cy;                   // 主点 Y 坐标
	ECesiumDISCaptureImageFormat Format = ECesiumDISCaptureImageFormat::Png;  // 图像格式
	int32 JpegQuality = FCesiumDISCaptureDefaults::JpegQuality;  // JPEG 质量
};

/**
 * 截图结果结构体
 */
struct FCesiumDISCaptureResult
{
	bool bSuccess = false;             // 是否成功
	int32 HttpStatus = 500;            // HTTP 状态码
	FString Error;                     // 错误信息
	FString ContentType;               // 响应内容类型（如 "image/png"）
	TArray<uint8> ImageBytes;          // 图像二进制数据
};
