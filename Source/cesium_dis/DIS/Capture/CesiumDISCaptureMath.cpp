// 包含对应的头文件
#include "CesiumDISCaptureMath.h"

// 根据图像宽度和焦距计算水平视场角
float FCesiumDISCaptureMath::HorizontalFovDegrees(int32 Width, double Fx)
{
	// 如果宽度或焦距无效，返回默认90度
	if (Width <= 0 || Fx <= 0.0)
	{
		return 90.f;
	}
	// FOV = 2 * atan(Width / (2 * Fx))，转换为度
	return static_cast<float>(FMath::RadiansToDegrees(2.0 * FMath::Atan(static_cast<double>(Width) / (2.0 * Fx))));
}

// 将 ENU 向量转换为 ESU 向量
FVector FCesiumDISCaptureMath::EnuVectorToEsu(const FVector& Enu)
{
	// ENU(东-北-上) → ESU(东-南-上)：Y 轴取反
	return FVector(Enu.X, -Enu.Y, Enu.Z);
}

// 将相机相对本地 ESU（东-南-上）坐标系的姿态四元数转换为 UE 旋转器
FRotator FCesiumDISCaptureMath::EsuQuatToRotator(const FQuat& CamToEsu)
{
	// 请求四元数即为可直接用于 SetEastSouthUpRotation 的 ESU 姿态，
	// 与 DIS 实体参考实现（MakeEastSouthUpRotation）保持一致，无需再翻转坐标轴。
	return CamToEsu.Rotator();
}

// 解析图像格式字符串
bool FCesiumDISCaptureMath::ParseFormat(const FString& Text, ECesiumDISCaptureImageFormat& OutFormat)
{
	// 转换为小写
	const FString Lower = Text.ToLower();
	if (Lower == TEXT("png"))
	{
		OutFormat = ECesiumDISCaptureImageFormat::Png;  // PNG 格式
		return true;
	}
	if (Lower == TEXT("jpeg") || Lower == TEXT("jpg"))
	{
		OutFormat = ECesiumDISCaptureImageFormat::Jpeg;  // JPEG 格式
		return true;
	}
	return false;  // 无法识别的格式
}

// 将请求与默认值合并，并验证参数有效性
bool FCesiumDISCaptureMath::MergeWithDefaults(const FCesiumDISCaptureRequest& In, FCesiumDISCaptureRequest& Out, FString& OutError)
{
	// 复制输入到输出
	Out = In;
	// 检查必需参数（纬度、经度、高度、姿态四元数）
	if (!In.bHasLat || !In.bHasLon || !In.bHasAlt || !In.bHasQuat)
	{
		OutError = TEXT("missing lat/lon/alt/quat");
		return false;
	}
	// 未提供的参数使用默认值
	if (!In.bHasWidth)  Out.Width = FCesiumDISCaptureDefaults::Width;
	if (!In.bHasHeight) Out.Height = FCesiumDISCaptureDefaults::Height;
	if (!In.bHasFx)     Out.Fx = FCesiumDISCaptureDefaults::Fx;
	if (!In.bHasFy)     Out.Fy = FCesiumDISCaptureDefaults::Fy;
	if (!In.bHasCx)     Out.Cx = FCesiumDISCaptureDefaults::Cx;
	if (!In.bHasCy)     Out.Cy = FCesiumDISCaptureDefaults::Cy;
	if (!In.bHasFormat) Out.Format = ECesiumDISCaptureImageFormat::Png;
	if (!In.bHasJpegQuality) Out.JpegQuality = FCesiumDISCaptureDefaults::JpegQuality;

	// 验证图像尺寸
	if (Out.Width <= 0 || Out.Height <= 0
		|| Out.Width > FCesiumDISCaptureDefaults::MaxDimension
		|| Out.Height > FCesiumDISCaptureDefaults::MaxDimension)
	{
		OutError = TEXT("invalid width/height");
		return false;
	}
	// 验证焦距
	if (!(Out.Fx > 0.0) || !FMath::IsFinite(Out.Fx))
	{
		OutError = TEXT("invalid fx");
		return false;
	}
	// 限制 JPEG 质量在 1~100 范围内
	Out.JpegQuality = FMath::Clamp(Out.JpegQuality, 1, 100);
	OutError.Reset();
	return true;
}
