// 包含对应的头文件
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"

// 匿名命名空间：内部辅助函数
namespace
{
	// 最大安全世界坐标值（厘米），超过此值可能导致浮点精度问题
	constexpr double MaxSafeWorldCoordinateCentimeters = 100000000.0;

	// 检查向量是否所有分量都是有限值
	bool IsFinite(const FVector& Value)
	{
		return FMath::IsFinite(Value.X) && FMath::IsFinite(Value.Y) && FMath::IsFinite(Value.Z);
	}

	// 检查相对位置（米）是否在安全范围内
	bool IsSafeRelativeLocationMeters(const FVector& Value)
	{
		// 将米转换为厘米
		const FVector ValueCentimeters = Value * 100.0;
		// 检查是否有限且不超过最大安全坐标值
		return IsFinite(ValueCentimeters)
			&& FMath::Abs(ValueCentimeters.X) <= MaxSafeWorldCoordinateCentimeters
			&& FMath::Abs(ValueCentimeters.Y) <= MaxSafeWorldCoordinateCentimeters
			&& FMath::Abs(ValueCentimeters.Z) <= MaxSafeWorldCoordinateCentimeters;
	}

	// 检查旋转器是否所有分量都是有限值
	bool IsFinite(const FRotator& Value)
	{
		return FMath::IsFinite(Value.Pitch) && FMath::IsFinite(Value.Yaw) && FMath::IsFinite(Value.Roll);
	}

	// 将数值限制在 64~4096 范围内并确保为偶数（视频编码要求）
	int32 ClampEven(int32 Value)
	{
		Value = FMath::Clamp(Value, 64, 4096);
		return Value % 2 == 0 ? Value : Value + 1;  // 奇数则+1变为偶数
	}
}

// 数据清理和校验
void FCesiumDISAircraftCameraSettings::Sanitize()
{
	// 创建默认设置用于回退
	const FCesiumDISAircraftCameraSettings DefaultSettings;
	// 检查相对位置是否有效
	if (!IsFinite(RelativeLocationMeters) || !IsSafeRelativeLocationMeters(RelativeLocationMeters))
	{
		RelativeLocationMeters = DefaultSettings.RelativeLocationMeters;  // 回退到默认值
	}
	// 检查相对旋转是否有效
	if (!IsFinite(RelativeRotation))
	{
		RelativeRotation = DefaultSettings.RelativeRotation;
	}
	// 检查轴修正是否有效
	if (!IsFinite(CameraLocalAxisCorrection))
	{
		CameraLocalAxisCorrection = DefaultSettings.CameraLocalAxisCorrection;
	}

	// 限制画面尺寸为偶数且在 64~4096 范围内
	Width = ClampEven(Width);
	Height = ClampEven(Height);
	// 限制帧率在 1~60 范围内
	FrameRate = FMath::Clamp(FrameRate, 1, 60);
	// 限制视场角在 5~170 度范围内
	HorizontalFovDegrees = FMath::Clamp(HorizontalFovDegrees, 5.0f, 170.0f);
	// 限制码率在 250~50000 Kbps 范围内
	BitrateKbps = FMath::Clamp(BitrateKbps, 250, 50000);
	// 限制最大相机数在 1~16 范围内
	MaxActiveCameras = FMath::Clamp(MaxActiveCameras, 1, 16);
	// 限制最大订阅数在 1~64 范围内
	MaxStreamSubscribers = FMath::Clamp(MaxStreamSubscribers, 1, 64);

	// 去除信令地址首尾空白
	SignallingAddress.TrimStartAndEndInline();
	// 如果为空则使用默认值
	if (SignallingAddress.IsEmpty())
	{
		SignallingAddress = DefaultSettings.SignallingAddress;
	}
	// 限制信令端口在 1~65535 范围内
	SignallingPort = FMath::Clamp(SignallingPort, 1, 65535);
}

// 生成信令服务器 WebSocket URL
FString FCesiumDISAircraftCameraSettings::MakeSignallingServerURL() const
{
	// 格式：ws://地址:端口
	return FString::Printf(TEXT("ws://%s:%d"), *SignallingAddress, SignallingPort);
}

// 将全局默认设置与实体级覆盖合并为最终配置
FCesiumDISAircraftCameraConfig FCesiumDISAircraftCameraConfig::Merge(
	const FCesiumDISAircraftCameraSettings& Defaults,
	const FCesiumDISAircraftCameraOverrides& Overrides)
{
	// 创建配置对象
	FCesiumDISAircraftCameraConfig Config;
	// 先使用默认值
	Config.RelativeLocationMeters = Defaults.RelativeLocationMeters;
	Config.RelativeRotation = Defaults.RelativeRotation;
	Config.CameraLocalAxisCorrection = Defaults.CameraLocalAxisCorrection;
	Config.Width = Defaults.Width;
	Config.Height = Defaults.Height;
	Config.FrameRate = Defaults.FrameRate;
	Config.HorizontalFovDegrees = Defaults.HorizontalFovDegrees;
	Config.BitrateKbps = Defaults.BitrateKbps;
	Config.MaxActiveCameras = Defaults.MaxActiveCameras;
	Config.MaxStreamSubscribers = Defaults.MaxStreamSubscribers;
	Config.SignallingAddress = Defaults.SignallingAddress;
	Config.SignallingPort = Defaults.SignallingPort;

	// 如果有覆盖则使用覆盖值
	if (Overrides.bOverrideRelativeLocationMeters) { Config.RelativeLocationMeters = Overrides.RelativeLocationMeters; }
	if (Overrides.bOverrideRelativeRotation) { Config.RelativeRotation = Overrides.RelativeRotation; }
	if (Overrides.bOverrideCameraLocalAxisCorrection) { Config.CameraLocalAxisCorrection = Overrides.CameraLocalAxisCorrection; }
	if (Overrides.bOverrideWidth) { Config.Width = Overrides.Width; }
	if (Overrides.bOverrideHeight) { Config.Height = Overrides.Height; }
	if (Overrides.bOverrideFrameRate) { Config.FrameRate = Overrides.FrameRate; }
	if (Overrides.bOverrideHorizontalFovDegrees) { Config.HorizontalFovDegrees = Overrides.HorizontalFovDegrees; }
	if (Overrides.bOverrideBitrateKbps) { Config.BitrateKbps = Overrides.BitrateKbps; }
	if (Overrides.bOverrideMaxActiveCameras) { Config.MaxActiveCameras = Overrides.MaxActiveCameras; }
	if (Overrides.bOverrideMaxStreamSubscribers) { Config.MaxStreamSubscribers = Overrides.MaxStreamSubscribers; }

	// 清理和校验
	Config.Sanitize();
	return Config;
}

// 根据飞机变换和相机配置计算相机的挂载变换
FTransform FCesiumDISAircraftCameraConfig::MakeMountedTransform(
	const FTransform& AircraftTransform,
	const FCesiumDISAircraftCameraConfig& Config)
{
	// UE/Hamilton 四元数组合 A * B 先应用 B，所以这里先应用配置的相对旋转，
	// 再应用相机局部坐标系轴修正
	const FQuat RelativeRotation = (
		Config.CameraLocalAxisCorrection.Quaternion() * Config.RelativeRotation.Quaternion()).GetNormalized();
	// 创建相对变换（位置从米转换为厘米）
	const FTransform RelativeTransform(
		RelativeRotation,                                    // 旋转
		Config.RelativeLocationMeters * 100.0,               // 位置（米→厘米）
		FVector::OneVector);                                  // 缩放（1:1）
	// 飞机变换 * 相对变换 = 相机世界变换
	return AircraftTransform * RelativeTransform;
}
