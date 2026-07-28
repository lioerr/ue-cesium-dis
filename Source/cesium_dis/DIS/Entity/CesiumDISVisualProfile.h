// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含静态网格体头文件
#include "Engine/StaticMesh.h"
// 包含骨骼网格体头文件
#include "Engine/SkeletalMesh.h"
// 包含 2D 纹理头文件
#include "Engine/Texture2D.h"
// 包含 DIS PDU 主包含文件
#include "PDUMasterInclude.h"
// 包含 Niagara 系统头文件
#include "NiagaraSystem.h"
// 包含生成的反射代码头文件
#include "CesiumDISVisualProfile.generated.h"

/**
 * 实体运动模式枚举
 * 控制 DIS 实体在场景中的移动方式
 */
UENUM(BlueprintType)
enum class ECesiumDISMovementMode : uint8
{
	RawPDU UMETA(DisplayName = "Raw PDU"),                          // 原始 PDU 模式：直接使用 PDU 中的位置和姿态
	DeadReckoning UMETA(DisplayName = "Dead Reckoning"),            // 航位推算模式：使用速度进行推算
	DeadReckoningSmoothed UMETA(DisplayName = "Dead Reckoning Smoothed")  // 航位推算平滑模式：推算并平滑过渡
};

/**
 * 视觉配置文件结构体
 * 定义 DIS 实体的视觉表现参数
 * 包括网格体、缩放、标签偏移、图标、特效等
 */
USTRUCT(BlueprintType)
struct FCesiumDISVisualProfile
{
	// 生成反射代码宏
	GENERATED_BODY()

	// 实体标记文本过滤器（"*" 表示匹配所有）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FString Marking = TEXT("*");

	// 实体类型过滤器（用于匹配特定类型的实体）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FEntityType EntityTypeFilter;

	// 静态网格体资源（实体的 3D 模型）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TObjectPtr<UStaticMesh> StaticMesh = nullptr;

	// 骨骼网格体资源（用于带动画的实体）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr;

	// 模型缩放比例
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ClampMin = "0.001"))
	float Scale = 1.0f;

	// 标签偏移量（相对于实体位置）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FVector LabelOffset = FVector(0.0, 0.0, 220.0);

	// 实体图标纹理（远距离显示用）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<UTexture2D> EntityIcon;

	// 网格体偏航角偏移（度），用于补偿模型前向轴方向
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ToolTip = "Yaw offset in degrees to compensate for model forward axis"))
	float MeshYawOffsetDegrees = 0.0f;

	// === Niagara 特效（从 VisualSettings 数据驱动） ===

	// 排气尾焰特效
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects")
	TSoftObjectPtr<UNiagaraSystem> ExhaustFX;

	// 凝结尾迹特效（高空水汽凝结）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects")
	TSoftObjectPtr<UNiagaraSystem> VaporFX;

	// 扬尘特效（地面车辆移动时）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects")
	TSoftObjectPtr<UNiagaraSystem> DustFX;

	// 排气特效速度缩放系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "0.1"))
	float ExhaustSpeedScale = 1.0f;

	// 凝结尾迹触发的 G 力阈值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "1.0"))
	float VaporGThreshold = 7.0f;

	// 扬尘特效触发的速度阈值（米/秒）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "0.0"))
	float DustSpeedThreshold = 5.0f;
};
