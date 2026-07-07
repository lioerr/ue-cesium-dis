#include "CesiumDISEntityCatalog.h"

namespace
{
FEntityType MakeEntityType(uint8 Kind, uint8 Domain, uint16 Country, uint8 Category, uint8 Subcategory, uint8 Specific = 0, uint8 Extra = 0)
{
	FEntityType EntityType;
	EntityType.EntityKind = Kind;
	EntityType.Domain = Domain;
	EntityType.Country = Country;
	EntityType.Category = Category;
	EntityType.Subcategory = Subcategory;
	EntityType.Specific = Specific;
	EntityType.Extra = Extra;
	return EntityType;
}

FCesiumDISEntityTypeVisualMapping MakeActorMapping(const FEntityType& EntityType, const TCHAR* ActorClassPath, float Scale, const FVector& LabelOffset)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType = EntityType;
	Mapping.ActorClass = TSoftClassPtr<ACesiumDISEntityActor>(FSoftObjectPath(ActorClassPath));
	Mapping.Scale = Scale;
	Mapping.LabelOffset = LabelOffset;
	return Mapping;
}

FCesiumDISEntityTypeVisualMapping MakeStaticMeshMapping(const FEntityType& EntityType, const TCHAR* MeshPath, float Scale, const FVector& LabelOffset)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType = EntityType;
	Mapping.StaticMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(MeshPath));
	Mapping.Scale = Scale;
	Mapping.LabelOffset = LabelOffset;
	return Mapping;
}
}

TArray<FCesiumDISEntityTypeVisualMapping> FCesiumDISEntityCatalog::MakeDefaultMappings()
{
	TArray<FCesiumDISEntityTypeVisualMapping> Mappings;
	Mappings.Add(MakeActorMapping(MakeEntityType(1, 2, 225, 1, 3), TEXT("/Game/Actors/DISEntities/Air/DISEntity_F16.DISEntity_F16_C"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeStaticMeshMapping(MakeEntityType(1, 2, 222, 1, 20), TEXT("/Game/Aircrafts/SU33/Meshes/SK_SU_33_D_Flanker.SK_SU_33_D_Flanker"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeStaticMeshMapping(MakeEntityType(1, 1, 222, 28, 6, 2), TEXT("/Game/GroundUnits/SA-6/SA-6.SA-6"), 1.0f, FVector(0.0, 0.0, 300.0)));
	Mappings.Add(MakeStaticMeshMapping(MakeEntityType(3, 1, 225, 4, 0), TEXT("/Game/GroundUnits/M-1973/Meshes/SK_East_SPG_2S3Akatsia.SK_East_SPG_2S3Akatsia"), 1.0f, FVector(0.0, 0.0, 300.0)));
	Mappings.Add(MakeActorMapping(MakeEntityType(3, 1, 222, 19, 0), TEXT("/Game/Actors/DISEntities/Ground/DISEntity_Soldier.DISEntity_Soldier_C"), 1.0f, FVector(0.0, 0.0, 220.0)));
	return Mappings;
}
