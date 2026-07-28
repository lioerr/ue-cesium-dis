// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含视觉配置文件头文件
#include "CesiumDISVisualProfile.h"
// 包含开发者设置头文件
#include "Engine/DeveloperSettings.h"
// 包含骨骼网格体头文件
#include "Engine/SkeletalMesh.h"
// 包含 2D 纹理头文件
#include "Engine/Texture2D.h"
// 包含 Niagara 系统头文件
#include "NiagaraSystem.h"
// 包含生成的反射代码头文件
#include "CesiumDISEntityVisualSettings.generated.h"

/**
 * 实体类型视觉映射结构体
 * 将 DIS 实体类型（七元组）映射到视觉资源（网格体、图标、特效等）
 * 通过配置文件（DefaultGame.ini）进行配置
 */
USTRUCT(BlueprintType)
struct FCesiumDISEntityTypeVisualMapping
{
	// 生成反射代码宏
	GENERATED_BODY()

	// DIS 实体类型（用于匹配 PDU 中的 EntityType）
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FEntityType EntityType;

	// 静态网格体资源（软引用，按需加载）
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<UStaticMesh> StaticMesh;

	// 骨骼网格体资源（软引用，按需加载）
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<USkeletalMesh> SkeletalMesh;

	// 模型缩放比例
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ClampMin = "0.001"))
	float Scale = 1.0f;

	// 标签偏移量
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FVector LabelOffset = FVector(0.0, 0.0, 220.0);

	// 实体图标纹理
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<UTexture2D> EntityIcon;

	// 网格体偏航角偏移（度），用于补偿模型前向轴方向
	// 0=+X 前向, 90=+Y 前向, 180=-X 前向, -90=-Y 前向
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ToolTip = "Yaw offset in degrees to compensate for model forward axis. 0=+X forward, 90=+Y forward, 180=-X forward, -90=-Y forward"))
	float MeshYawOffsetDegrees = 0.0f;

	// === Niagara 特效 ===

	// 排气尾焰特效
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects")
	TSoftObjectPtr<UNiagaraSystem> ExhaustFX;

	// 凝结尾迹特效
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects")
	TSoftObjectPtr<UNiagaraSystem> VaporFX;

	// 扬尘特效
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects")
	TSoftObjectPtr<UNiagaraSystem> DustFX;

	// 排气特效速度缩放系数
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "0.1"))
	float ExhaustSpeedScale = 1.0f;

	// 凝结尾迹触发的 G 力阈值
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "1.0"))
	float VaporGThreshold = 7.0f;

	// 扬尘特效触发的速度阈值
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "0.0"))
	float DustSpeedThreshold = 5.0f;
};

/**
 * 实体视觉设置类
 * 继承自 UDeveloperSettings，通过项目设置界面配置实体类型到视觉资源的映射
 * 存储在配置文件中（DefaultGame.ini）
 */
UCLASS(Config = Game, DefaultConfig, BlueprintType, meta = (DisplayName = "Cesium DIS Entity Visuals"))
class CESIUM_DIS_API UCesiumDISEntityVisualSettings : public UDeveloperSettings
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	// 是否使用默认实体目录（内置的映射表）
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Visual")
	bool bUseDefaultEntityCatalog = true;

	// 用户自定义的实体类型视觉映射列表
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Visual")
	TArray<FCesiumDISEntityTypeVisualMapping> EntityTypeMappings;

	/**
	 * 从映射列表中解析视觉配置文件
	 * @param Mappings - 映射列表
	 * @param Pdu - 实体状态 PDU
	 * @param OutProfile - 输出视觉配置文件
	 * @return 找到匹配的映射返回 true
	 */
	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Visual")
	static bool ResolveFromMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile);

	/**
	 * 验证映射列表的有效性
	 * @param Mappings - 映射列表
	 * @param OutWarnings - 输出警告信息列表
	 */
	static void ValidateMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, TArray<FString>& OutWarnings);

	/**
	 * 解析视觉配置文件（使用当前设置中的映射）
	 * @param Pdu - 实体状态 PDU
	 * @param OutProfile - 输出视觉配置文件
	 * @return 找到匹配的映射返回 true
	 */
	bool ResolveVisualProfile(const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile) const;
};
