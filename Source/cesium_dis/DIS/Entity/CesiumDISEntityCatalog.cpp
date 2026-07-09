#include "CesiumDISEntityCatalog.h"
#include "NiagaraSystem.h"

namespace
{
void SetAirEffects(FCesiumDISEntityTypeVisualMapping& Mapping, const TCHAR* ExhaustPath)
{
	if (ExhaustPath)
	{
		Mapping.ExhaustFX = TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(ExhaustPath));
	}
	Mapping.ExhaustSpeedScale = 1.0f;
	Mapping.VaporGThreshold = 7.0f;
}

void SetLandEffects(FCesiumDISEntityTypeVisualMapping& Mapping, const TCHAR* DustPath)
{
	if (DustPath)
	{
		Mapping.DustFX = TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(DustPath));
	}
	Mapping.DustSpeedThreshold = 5.0f;
}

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

FCesiumDISEntityTypeVisualMapping MakeStaticMeshMapping(const FEntityType& EntityType, const TCHAR* MeshPath, float Scale, const FVector& LabelOffset)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType = EntityType;
	Mapping.StaticMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(MeshPath));
	Mapping.Scale = Scale;
	Mapping.LabelOffset = LabelOffset;
	return Mapping;
}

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

TArray<FCesiumDISEntityTypeVisualMapping> FCesiumDISEntityCatalog::MakeDefaultMappings()
{
	TArray<FCesiumDISEntityTypeVisualMapping> Mappings;

	// Air entities (LabelOffset Z = 420 for aircraft)
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 2, 4), TEXT("/Game/Aircrafts/A10/Meshes/Warthog.Warthog"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 20, 1, 4), TEXT("/Game/Aircrafts/AH64/SK_West_Heli_AH64D.SK_West_Heli_AH64D"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeStaticMeshMapping(MakeEntityType(1, 2, 225, 4, 1), TEXT("/Game/Aircrafts/C130/Meshes/SM_DFA_Models_Gunship1.SM_DFA_Models_Gunship1"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeStaticMeshMapping(MakeEntityType(1, 2, 225, 4, 9), TEXT("/Game/Aircrafts/C17/C-17.C-17"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 1, 5), TEXT("/Game/Aircrafts/F15C/Meshes/sk_F15c.sk_F15c"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 1, 3), TEXT("/Game/Aircrafts/F16/meshes/sk_Jet.sk_Jet"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 1, 9, 3), TEXT("/Game/Aircrafts/F18/SK_West_Fighter_F18C.SK_West_Fighter_F18C"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 222, 1, 2), TEXT("/Game/Aircrafts/Mig29/meshes/sk_Jet.sk_Jet"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 50, 34), TEXT("/Game/Aircrafts/MQ9/SkeletalMeshes/MQ9.MQ9"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 222, 1, 20), TEXT("/Game/Aircrafts/SU33/Meshes/SK_SU_33_D_Flanker.SK_SU_33_D_Flanker"), 1.0f, FVector(0.0, 0.0, 420.0)));

	// Ground entities (LabelOffset Z = 300 for ground vehicles)
	Mappings.Add(MakeStaticMeshMapping(MakeEntityType(1, 1, 222, 28, 6, 2), TEXT("/Game/GroundUnits/SA-6/SA-6.SA-6"), 1.0f, FVector(0.0, 0.0, 300.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(3, 1, 225, 4, 0), TEXT("/Game/GroundUnits/M-1973/Meshes/SK_East_SPG_2S3Akatsia.SK_East_SPG_2S3Akatsia"), 1.0f, FVector(0.0, 0.0, 300.0)));

	// Apply default effect configs based on domain
	for (FCesiumDISEntityTypeVisualMapping& M : Mappings)
	{
		if (M.EntityType.Domain == 2)
		{
			SetAirEffects(M, nullptr);
		}
		else if (M.EntityType.Domain == 1)
		{
			SetLandEffects(M, nullptr);
		}
	}

	return Mappings;
}
