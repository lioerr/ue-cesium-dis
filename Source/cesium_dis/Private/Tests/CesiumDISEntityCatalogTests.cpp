#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISEntityCatalog.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityCatalogDefaultsTest, "cesium_dis.DIS.EntityCatalog.DefaultMappings", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityCatalogDefaultsTest::RunTest(const FString& Parameters)
{
	const TArray<FCesiumDISEntityTypeVisualMapping> Mappings = FCesiumDISEntityCatalog::MakeDefaultMappings();
	TestEqual(TEXT("Default catalog contains 12 mappings"), Mappings.Num(), 12);

	auto ContainsType = [&Mappings](uint8 Kind, uint8 Domain, uint16 Country, uint8 Category, uint8 Subcategory, uint8 Specific = 0, uint8 Extra = 0) -> bool
	{
		return Mappings.ContainsByPredicate([&](const FCesiumDISEntityTypeVisualMapping& Mapping)
		{
			return Mapping.EntityType.EntityKind == Kind
				&& Mapping.EntityType.Domain == Domain
				&& Mapping.EntityType.Country == Country
				&& Mapping.EntityType.Category == Category
				&& Mapping.EntityType.Subcategory == Subcategory
				&& Mapping.EntityType.Specific == Specific
				&& Mapping.EntityType.Extra == Extra;
		});
	};

	TestTrue(TEXT("A10 EntityType exists"), ContainsType(1, 2, 225, 2, 4));
	TestTrue(TEXT("AH64 EntityType exists"), ContainsType(1, 2, 225, 20, 1, 4));
	TestTrue(TEXT("C130 EntityType exists"), ContainsType(1, 2, 225, 4, 1));
	TestTrue(TEXT("C17 EntityType exists"), ContainsType(1, 2, 225, 4, 9));
	TestTrue(TEXT("F15 EntityType exists"), ContainsType(1, 2, 225, 1, 5));
	TestTrue(TEXT("F16 EntityType exists"), ContainsType(1, 2, 225, 1, 3));
	TestTrue(TEXT("F18 EntityType exists"), ContainsType(1, 2, 225, 1, 9, 3));
	TestTrue(TEXT("MiG29 EntityType exists"), ContainsType(1, 2, 222, 1, 2));
	TestTrue(TEXT("MQ9 EntityType exists"), ContainsType(1, 2, 225, 50, 34));
	TestTrue(TEXT("SU33 EntityType exists"), ContainsType(1, 2, 222, 1, 20));
	TestTrue(TEXT("SA6 EntityType exists"), ContainsType(1, 1, 222, 28, 6, 2));
	TestTrue(TEXT("M1973 EntityType exists"), ContainsType(3, 1, 225, 4, 0));

	TestFalse(TEXT("Soldier EntityType removed"), ContainsType(3, 1, 222, 19, 0));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityCatalogNoDuplicatesTest, "cesium_dis.DIS.EntityCatalog.NoDuplicates", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityCatalogNoDuplicatesTest::RunTest(const FString& Parameters)
{
	const TArray<FCesiumDISEntityTypeVisualMapping> Mappings = FCesiumDISEntityCatalog::MakeDefaultMappings();

	TSet<FString> SeenEntityTypes;
	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		const FString Key = Mapping.EntityType.ToString();
		TestFalse(TEXT("No duplicate EntityType in default catalog"), SeenEntityTypes.Contains(Key));
		SeenEntityTypes.Add(Key);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityCatalogAllHaveMeshTest, "cesium_dis.DIS.EntityCatalog.AllHaveMesh", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityCatalogAllHaveMeshTest::RunTest(const FString& Parameters)
{
	const TArray<FCesiumDISEntityTypeVisualMapping> Mappings = FCesiumDISEntityCatalog::MakeDefaultMappings();

	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		const bool bHasMesh = !Mapping.StaticMesh.IsNull() || !Mapping.SkeletalMesh.IsNull();
		TestTrue(TEXT("Every default mapping has a static or skeletal mesh"), bHasMesh);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityCatalogAllNonZeroEntityTypeTest, "cesium_dis.DIS.EntityCatalog.AllNonZeroEntityType", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityCatalogAllNonZeroEntityTypeTest::RunTest(const FString& Parameters)
{
	const TArray<FCesiumDISEntityTypeVisualMapping> Mappings = FCesiumDISEntityCatalog::MakeDefaultMappings();

	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		const bool bIsAllZero = Mapping.EntityType.EntityKind == 0
			&& Mapping.EntityType.Domain == 0
			&& Mapping.EntityType.Country == 0
			&& Mapping.EntityType.Category == 0
			&& Mapping.EntityType.Subcategory == 0
			&& Mapping.EntityType.Specific == 0
			&& Mapping.EntityType.Extra == 0;
		TestFalse(TEXT("No all-zero EntityType in default catalog"), bIsAllZero);
	}
	return true;
}

#endif
