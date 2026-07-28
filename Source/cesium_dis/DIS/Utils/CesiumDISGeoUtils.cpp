// 包含对应的头文件
#include "CesiumDISGeoUtils.h"

// 包含状态转换器头文件，用于验证坐标有效性
#include "CesiumDISStateConverter.h"

// 格式化 ECEF 坐标为可读字符串
FString FCesiumDISGeoUtils::FormatEcefSummary(const FVector& Ecef)
{
	// 创建一个临时 PDU 用于验证
	FEntityStatePDU Pdu;
	Pdu.EcefLocation = Ecef;
	// 如果 ECEF 坐标无效，返回 "N/A"
	if (!FCesiumDISStateConverter::IsValidEntityState(Pdu))
	{
		return TEXT("N/A");
	}

	// 返回格式化的 ECEF 坐标字符串（X / Y / Z，单位：米）
	return FString::Printf(TEXT("%.1f / %.1f / %.1f m"), Ecef.X, Ecef.Y, Ecef.Z);
}

// 将 ECEF 坐标转换为经纬高坐标（使用 WGS84 椭球模型）
void FCesiumDISGeoUtils::EcefToLla(const FVector& Ecef, double& OutLatDeg, double& OutLonDeg, double& OutAltMeters)
{
	// WGS84 椭球参数
	const double a = 6378137.0;              // 地球长半轴（赤道半径，单位：米）
	const double e2 = 6.69437999014e-3;      // 第一偏心率的平方
	const double b = a * FMath::Sqrt(1.0 - e2);  // 地球短半轴（极半径）
	const double ep2 = (a * a - b * b) / (b * b); // 第二偏心率的平方

	// ECEF 坐标分量（转换为 double 精度）
	const double x = static_cast<double>(Ecef.X);  // X 分量（米）
	const double y = static_cast<double>(Ecef.Y);  // Y 分量（米）
	const double z = static_cast<double>(Ecef.Z);  // Z 分量（米）

	// 计算 xy 平面上的投影距离
	const double p = FMath::Sqrt(x * x + y * y);
	// 辅助角度 theta
	const double theta = FMath::Atan2(z * a, p * b);

	// 计算 theta 的正弦和余弦
	const double sinTheta = FMath::Sin(theta);
	const double cosTheta = FMath::Cos(theta);

	// 计算纬度（弧度）- 使用 Bowring 公式的迭代解
	const double latRad = FMath::Atan2(
		z + ep2 * b * sinTheta * sinTheta * sinTheta,   // 分子：z 加上第二偏心率校正项
		p - e2 * a * cosTheta * cosTheta * cosTheta     // 分母：p 减去第一偏心率校正项
	);
	// 计算经度（弧度）- atan2(y, x)
	const double lonRad = FMath::Atan2(y, x);

	// 计算高度
	const double sinLat = FMath::Sin(latRad);
	// 计算卯酉圈曲率半径 N
	const double N = a / FMath::Sqrt(1.0 - e2 * sinLat * sinLat);
	// 高度 = p/cos(lat) - N
	const double alt = p / FMath::Cos(latRad) - N;

	// 将弧度转换为度并输出
	OutLatDeg = FMath::RadiansToDegrees(latRad);    // 纬度（度）
	OutLonDeg = FMath::RadiansToDegrees(lonRad);    // 经度（度）
	OutAltMeters = alt;                              // 海拔高度（米）
}

// 格式化 ECEF 坐标为经纬高可读字符串
FString FCesiumDISGeoUtils::FormatLlaSummary(const FVector& Ecef)
{
	// 检查 ECEF 坐标是否有效
	if (!FCesiumDISStateConverter::IsValidEcef(Ecef))
	{
		return TEXT("N/A");
	}

	// 转换为经纬高
	double latDeg, lonDeg, altM;
	EcefToLla(Ecef, latDeg, lonDeg, altM);
	// 返回格式化的经纬高字符串
	return FString::Printf(TEXT("lat=%.6f° lon=%.6f° alt=%.0fm"), latDeg, lonDeg, altM);
}
