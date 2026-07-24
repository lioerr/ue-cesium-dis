#include "CesiumDISEntityVisualSettings.h"

#include "CesiumDISEntityCatalog.h"
#include "Misc/PackageName.h"

namespace
{
bool DoesSoftObjectPackageExist(const FSoftObjectPath& ObjectPath)
{
	return ObjectPath.IsValid() && FPackageName::DoesPackageExist(ObjectPath.GetLongPackageName());
}
}

bool UCesiumDISEntityVisualSettings::ResolveFromMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile)
{
	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		if (Mapping.EntityType == Pdu.EntityType)
		{
			OutProfile.Marking = TEXT("*");
			OutProfile.EntityTypeFilter = Mapping.EntityType;
			OutProfile.StaticMesh = Mapping.StaticMesh.LoadSynchronous();
			OutProfile.SkeletalMesh = Mapping.SkeletalMesh.LoadSynchronous();
			OutProfile.Scale = Mapping.Scale;
			OutProfile.LabelOffset = Mapping.LabelOffset;
			OutProfile.EntityIcon = Mapping.EntityIcon;
			OutProfile.MeshYawOffsetDegrees = Mapping.MeshYawOffsetDegrees;
			OutProfile.ExhaustFX = Mapping.ExhaustFX;
			OutProfile.VaporFX = Mapping.VaporFX;
			OutProfile.DustFX = Mapping.DustFX;
			OutProfile.ExhaustSpeedScale = Mapping.ExhaustSpeedScale;
			OutProfile.VaporGThreshold = Mapping.VaporGThreshold;
			OutProfile.DustSpeedThreshold = Mapping.DustSpeedThreshold;
			return true;
		}
	}

	return false;
}

bool UCesiumDISEntityVisualSettings::ResolveVisualProfile(const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile) const
{
	if (ResolveFromMappings(EntityTypeMappings, Pdu, OutProfile))
	{
		return true;
	}

	return bUseDefaultEntityCatalog && ResolveFromMappings(FCesiumDISEntityCatalog::MakeDefaultMappings(), Pdu, OutProfile);
}

void UCesiumDISEntityVisualSettings::ValidateMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, TArray<FString>& OutWarnings)
{
	TSet<FString> SeenEntityTypes;
	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		const FString EntityTypeKey = Mapping.EntityType.ToString();
		if (SeenEntityTypes.Contains(EntityTypeKey))
		{
			OutWarnings.Add(FString::Printf(TEXT("Duplicate EntityType visual mapping: %s"), *EntityTypeKey));
		}
		SeenEntityTypes.Add(EntityTypeKey);

		if (Mapping.StaticMesh.IsNull() && Mapping.SkeletalMesh.IsNull())
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has no static or skeletal mesh: %s"), *EntityTypeKey));
		}

		const FSoftObjectPath StaticMeshPath = Mapping.StaticMesh.ToSoftObjectPath();
		if (!Mapping.StaticMesh.IsNull() && !StaticMeshPath.IsValid())
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has invalid static mesh path: %s"), *EntityTypeKey));
		}
		else if (!Mapping.StaticMesh.IsNull() && !DoesSoftObjectPackageExist(StaticMeshPath))
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has unresolved static mesh: %s -> %s"), *EntityTypeKey, *Mapping.StaticMesh.ToString()));
		}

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
