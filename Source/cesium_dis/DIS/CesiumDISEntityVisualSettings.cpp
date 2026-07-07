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
			OutProfile.RuntimeGlbPath = Mapping.RuntimeGlbPath;
			OutProfile.Scale = Mapping.Scale;
			OutProfile.LabelOffset = Mapping.LabelOffset;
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

		if (Mapping.StaticMesh.IsNull() && Mapping.RuntimeGlbPath.IsEmpty() && Mapping.ActorClass.IsNull())
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has no mesh, GLB, or actor class: %s"), *EntityTypeKey));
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

		const FSoftObjectPath ActorClassPath = Mapping.ActorClass.ToSoftObjectPath();
		if (!Mapping.ActorClass.IsNull() && !ActorClassPath.IsValid())
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has invalid actor class path: %s"), *EntityTypeKey));
		}
		else if (!Mapping.ActorClass.IsNull() && !DoesSoftObjectPackageExist(ActorClassPath))
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has unresolved actor class: %s -> %s"), *EntityTypeKey, *Mapping.ActorClass.ToString()));
		}
	}
}
