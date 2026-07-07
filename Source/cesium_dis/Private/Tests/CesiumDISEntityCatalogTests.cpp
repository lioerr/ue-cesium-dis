#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISEntityCatalog.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityCatalogDefaultsTest, "cesium_dis.DIS.EntityCatalog.DefaultMappings", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityCatalogDefaultsTest::RunTest(const FString& Parameters)
{
	const TArray<FCesiumDISEntityTypeVisualMapping> Mappings = FCesiumDISEntityCatalog::MakeDefaultMappings();
	TestTrue(TEXT("Default catalog contains multiple mappings"), Mappings.Num() >= 5);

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

	TestTrue(TEXT("F16 EntityType exists"), ContainsType(1, 2, 225, 1, 3));
	TestTrue(TEXT("SU33 EntityType exists"), ContainsType(1, 2, 222, 1, 20));
	TestTrue(TEXT("SA6 EntityType exists"), ContainsType(1, 1, 222, 28, 6, 2));
	TestTrue(TEXT("M1973 EntityType exists"), ContainsType(3, 1, 225, 4, 0));
	TestTrue(TEXT("Soldier EntityType exists"), ContainsType(3, 1, 222, 19, 0));
	return true;
}

#endif
