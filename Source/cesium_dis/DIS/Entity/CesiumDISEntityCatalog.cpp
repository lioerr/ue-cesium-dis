// 包含对应的头文件
#include "CesiumDISEntityCatalog.h"
// 包含 Niagara 系统头文件
#include "NiagaraSystem.h"

// 匿名命名空间：内部辅助函数
namespace
{
// 为空中实体设置特效配置
void SetAirEffects(FCesiumDISEntityTypeVisualMapping& Mapping, const TCHAR* ExhaustPath)
{
	// 设置排气尾焰特效路径
	if (ExhaustPath)
	{
		Mapping.ExhaustFX = TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(ExhaustPath));
	}
	Mapping.ExhaustSpeedScale = 1.0f;   // 排气速度缩放
	Mapping.VaporGThreshold = 7.0f;     // 凝结G力阈值
}

// 为地面实体设置特效配置
void SetLandEffects(FCesiumDISEntityTypeVisualMapping& Mapping, const TCHAR* DustPath)
{
	// 设置扬尘特效路径
	if (DustPath)
	{
		Mapping.DustFX = TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(DustPath));
	}
	Mapping.DustSpeedThreshold = 5.0f;  // 扬尘速度阈值
}

// 创建实体类型（七元组）
FEntityType MakeEntityType(uint8 Kind, uint8 Domain, uint16 Country, uint8 Category, uint8 Subcategory, uint8 Specific = 0, uint8 Extra = 0)
{
	FEntityType EntityType;
	EntityType.EntityKind = Kind;           // 实体种类
	EntityType.Domain = Domain;             // 领域（1=陆地, 2=空中）
	EntityType.Country = Country;           // 国家代码（225=美国, 222=俄罗斯）
	EntityType.Category = Category;         // 类别
	EntityType.Subcategory = Subcategory;   // 子类别
	EntityType.Specific = Specific;         // 具体类型
	EntityType.Extra = Extra;               // 额外信息
	return EntityType;
}

// 创建静态网格体映射
FCesiumDISEntityTypeVisualMapping MakeStaticMeshMapping(const FEntityType& EntityType, const TCHAR* MeshPath, float Scale, const FVector& LabelOffset)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType = EntityType;
	Mapping.StaticMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(MeshPath));
	Mapping.Scale = Scale;
	Mapping.LabelOffset = LabelOffset;
	return Mapping;
}

// 创建骨骼网格体映射
FCesiumDISEntityTypeVisualMapping MakeSkeletalMeshMapping(const FEntityType& EntityType, const TCHAR* MeshPath, float Scale, const FVector& LabelOffset)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType = EntityType;
	Mapping.SkeletalMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(MeshPath));
	Mapping.Scale = Scale;
	Mapping.LabelOffset = LabelOffset;
	return Mapping;
}
}

// 创建默认的实体类型视觉映射列表
TArray<FCesiumDISEntityTypeVisualMapping> FCesiumDISEntityCatalog::MakeDefaultMappings()
{
	TArray<FCesiumDISEntityTypeVisualMapping> Mappings;

	// ===== 空中实体（标签偏移 Z = 420，适用于飞机） =====
	// A-10 攻击机（美国，类别2子类4）
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 2, 4), TEXT("/Game/Aircrafts/A10/Meshes/Warthog.Warthog"), 1.0f, FVector(0.0, 0.0, 420.0)));
	// AH-64 阿帕奇武装直升机（美国，类别20子类1具体4）
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 20, 1, 4), TEXT("/Game/Aircrafts/AH64/SK_West_Heli_AH64D.SK_West_Heli_AH64D"), 1.0f, FVector(0.0, 0.0, 420.0)));
	// C-130 运输机（美国，类别4子类1）
	Mappings.Add(MakeStaticMeshMapping(MakeEntityType(1, 2, 225, 4, 1), TEXT("/Game/Aircrafts/C130/Meshes/SM_DFA_Models_Gunship1.SM_DFA_Models_Gunship1"), 1.0f, FVector(0.0, 0.0, 420.0)));
	// C-17 运输机（美国，类别4子类9）
	Mappings.Add(MakeStaticMeshMapping(MakeEntityType(1, 2, 225, 4, 9), TEXT("/Game/Aircrafts/C17/C-17.C-17"), 1.0f, FVector(0.0, 0.0, 420.0)));
	// F-15C 战斗机（美国，类别1子类5）
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 1, 5), TEXT("/Game/Aircrafts/F15C/Meshes/sk_F15c.sk_F15c"), 1.0f, FVector(0.0, 0.0, 420.0)));
	// F-16 战斗机（美国，类别1子类3）
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 1, 3), TEXT("/Game/Aircrafts/F16/meshes/sk_Jet.sk_Jet"), 1.0f, FVector(0.0, 0.0, 420.0)));
	// F-18 战斗机（美国，类别1子类9具体3）
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 1, 9, 3), TEXT("/Game/Aircrafts/F18/SK_West_Fighter_F18C.SK_West_Fighter_F18C"), 1.0f, FVector(0.0, 0.0, 420.0)));
	// MiG-29 战斗机（俄罗斯，类别1子类2）
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 222, 1, 2), TEXT("/Game/Aircrafts/Mig29/meshes/sk_Jet.sk_Jet"), 1.0f, FVector(0.0, 0.0, 420.0)));
	// MQ-9 无人机（美国，类别50子类34）
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 50, 34), TEXT("/Game/Aircrafts/MQ9/SkeletalMeshes/MQ9.MQ9"), 1.0f, FVector(0.0, 0.0, 420.0)));
	// Su-33 战斗机（俄罗斯，类别1子类20）
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 222, 1, 20), TEXT("/Game/Aircrafts/SU33/Meshes/SK_SU_33_D_Flanker.SK_SU_33_D_Flanker"), 1.0f, FVector(0.0, 0.0, 420.0)));

	// ===== 地面实体（标签偏移 Z = 300，适用于地面车辆） =====
	// SA-6 防空导弹（俄罗斯，类别28子类6具体2）
	Mappings.Add(MakeStaticMeshMapping(MakeEntityType(1, 1, 222, 28, 6, 2), TEXT("/Game/GroundUnits/SA-6/SA-6.SA-6"), 1.0f, FVector(0.0, 0.0, 300.0)));
	// M-1973 自行火炮（美国，类别4子类0）
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(3, 1, 225, 4, 0), TEXT("/Game/GroundUnits/M-1973/Meshes/SK_East_SPG_2S3Akatsia.SK_East_SPG_2S3Akatsia"), 1.0f, FVector(0.0, 0.0, 300.0)));

	// 根据领域设置默认特效配置
	for (FCesiumDISEntityTypeVisualMapping& M : Mappings)
	{
		if (M.EntityType.Domain == 2)       // 空中领域
		{
			SetAirEffects(M, nullptr);      // 设置空中特效（无排气路径）
		}
		else if (M.EntityType.Domain == 1)  // 陆地领域
		{
			SetLandEffects(M, nullptr);     // 设置地面特效（无扬尘路径）
		}
	}

	return Mappings;
}
