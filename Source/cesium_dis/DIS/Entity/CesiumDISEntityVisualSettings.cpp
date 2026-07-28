// 包含对应的头文件
#include "CesiumDISEntityVisualSettings.h"

// 包含实体目录头文件（提供默认映射）
#include "CesiumDISEntityCatalog.h"
// 包含包名工具头文件
#include "Misc/PackageName.h"

// 匿名命名空间：内部辅助函数
namespace
{
// 检查软引用对象路径对应的包是否存在
bool DoesSoftObjectPackageExist(const FSoftObjectPath& ObjectPath)
{
	return ObjectPath.IsValid() && FPackageName::DoesPackageExist(ObjectPath.GetLongPackageName());
}
}

// 从映射列表中解析视觉配置文件
bool UCesiumDISEntityVisualSettings::ResolveFromMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile)
{
	// 遍历所有映射
	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		// 检查实体类型是否匹配
		if (Mapping.EntityType == Pdu.EntityType)
		{
			// 填充视觉配置文件
			OutProfile.Marking = TEXT("*");                         // 匹配所有标记
			OutProfile.EntityTypeFilter = Mapping.EntityType;        // 实体类型过滤器
			OutProfile.StaticMesh = Mapping.StaticMesh.LoadSynchronous();   // 同步加载静态网格体
			OutProfile.SkeletalMesh = Mapping.SkeletalMesh.LoadSynchronous(); // 同步加载骨骼网格体
			OutProfile.Scale = Mapping.Scale;                        // 缩放比例
			OutProfile.LabelOffset = Mapping.LabelOffset;            // 标签偏移
			OutProfile.EntityIcon = Mapping.EntityIcon;              // 实体图标
			OutProfile.MeshYawOffsetDegrees = Mapping.MeshYawOffsetDegrees;  // 偏航角偏移
			OutProfile.ExhaustFX = Mapping.ExhaustFX;                // 排气特效
			OutProfile.VaporFX = Mapping.VaporFX;                    // 凝结特效
			OutProfile.DustFX = Mapping.DustFX;                      // 扬尘特效
			OutProfile.ExhaustSpeedScale = Mapping.ExhaustSpeedScale;  // 排气速度缩放
			OutProfile.VaporGThreshold = Mapping.VaporGThreshold;    // 凝结G力阈值
			OutProfile.DustSpeedThreshold = Mapping.DustSpeedThreshold;  // 扬尘速度阈值
			return true;  // 找到匹配项
		}
	}
	return false;  // 未找到匹配项
}

// 解析视觉配置文件（使用当前设置中的映射）
bool UCesiumDISEntityVisualSettings::ResolveVisualProfile(const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile) const
{
	// 首先尝试用户自定义映射
	if (ResolveFromMappings(EntityTypeMappings, Pdu, OutProfile))
	{
		return true;
	}
	// 如果启用了默认目录，尝试默认映射
	return bUseDefaultEntityCatalog && ResolveFromMappings(FCesiumDISEntityCatalog::MakeDefaultMappings(), Pdu, OutProfile);
}

// 验证映射列表的有效性
void UCesiumDISEntityVisualSettings::ValidateMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, TArray<FString>& OutWarnings)
{
	// 已见实体类型集合（用于检测重复）
	TSet<FString> SeenEntityTypes;
	// 遍历所有映射
	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		// 将实体类型转换为字符串键
		const FString EntityTypeKey = Mapping.EntityType.ToString();
		// 检查是否有重复映射
		if (SeenEntityTypes.Contains(EntityTypeKey))
		{
			OutWarnings.Add(FString::Printf(TEXT("Duplicate EntityType visual mapping: %s"), *EntityTypeKey));
		}
		SeenEntityTypes.Add(EntityTypeKey);

		// 检查是否缺少网格体
		if (Mapping.StaticMesh.IsNull() && Mapping.SkeletalMesh.IsNull())
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has no static or skeletal mesh: %s"), *EntityTypeKey));
		}

		// 验证静态网格体路径
		const FSoftObjectPath StaticMeshPath = Mapping.StaticMesh.ToSoftObjectPath();
		if (!Mapping.StaticMesh.IsNull() && !StaticMeshPath.IsValid())
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has invalid static mesh path: %s"), *EntityTypeKey));
		}
		else if (!Mapping.StaticMesh.IsNull() && !DoesSoftObjectPackageExist(StaticMeshPath))
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has unresolved static mesh: %s -> %s"), *EntityTypeKey, *Mapping.StaticMesh.ToString()));
		}

		// 验证骨骼网格体路径
		const FSoftObjectPath SkeletalMeshPath = Mapping.SkeletalMesh.ToSoftObjectPath();
		if (!Mapping.SkeletalMesh.IsNull() && !SkeletalMeshPath.IsValid())
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has invalid skeletal mesh path: %s"), *EntityTypeKey));
		}
		else if (!Mapping.SkeletalMesh.IsNull() && !DoesSoftObjectPackageExist(SkeletalMeshPath))
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has unresolved skeletal mesh: %s -> %s"), *EntityTypeKey, *Mapping.SkeletalMesh.ToString()));
		}
	}
}
