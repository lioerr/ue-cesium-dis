#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISEntityVisualSettings.h"
#include "DIS/CesiumDISVisualProfile.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISVisualProfileMatchingTest, "cesium_dis.DIS.VisualProfile.Matching", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISVisualProfileMatchingTest::RunTest(const FString& Parameters)
{
	FEntityStatePDU Pdu;
	Pdu.Marking = TEXT("F16-DEMO");
	Pdu.EntityType.EntityKind = 1;
	Pdu.EntityType.Domain = 2;
	Pdu.EntityType.Country = 225;
	Pdu.EntityType.Category = 1;
	Pdu.EntityType.Subcategory = 3;

	FCesiumDISVisualProfile WildcardProfile;
	WildcardProfile.Marking = TEXT("*");
	TestTrue(TEXT("Wildcard marking and default EntityType match"), WildcardProfile.Matches(Pdu));

	FCesiumDISVisualProfile EntityTypeProfile;
	EntityTypeProfile.Marking = TEXT("*");
	EntityTypeProfile.EntityTypeFilter = Pdu.EntityType;
	TestTrue(TEXT("Exact EntityType matches"), EntityTypeProfile.Matches(Pdu));

	EntityTypeProfile.EntityTypeFilter.Subcategory = 4;
	TestFalse(TEXT("Different EntityType does not match"), EntityTypeProfile.Matches(Pdu));

	FCesiumDISVisualProfile MarkingProfile;
	MarkingProfile.Marking = TEXT("f16-demo");
	TestTrue(TEXT("Marking match is case insensitive"), MarkingProfile.Matches(Pdu));

	FCesiumDISVisualProfile SpecificMarkingDefaultEntity;
	SpecificMarkingDefaultEntity.Marking = TEXT("F16-DEMO");
	TestTrue(TEXT("Specific marking with default EntityType matches by marking"), SpecificMarkingDefaultEntity.Matches(Pdu));

	SpecificMarkingDefaultEntity.Marking = TEXT("OTHER");
	TestFalse(TEXT("Different marking with default EntityType does not match"), SpecificMarkingDefaultEntity.Matches(Pdu));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsResolveTest, "cesium_dis.DIS.VisualSettings.Resolve", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsResolveTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;
	Mapping.EntityType.Country = 225;
	Mapping.EntityType.Category = 1;
	Mapping.EntityType.Subcategory = 3;
	Mapping.Scale = 2.5f;
	Mapping.LabelOffset = FVector(0.0, 0.0, 500.0);

	FEntityStatePDU Pdu;
	Pdu.Marking = TEXT("VIPER-1");
	Pdu.EntityType = Mapping.EntityType;

	FCesiumDISVisualProfile Profile;
	const bool bMatched = UCesiumDISEntityVisualSettings::ResolveFromMappings({ Mapping }, Pdu, Profile);
	TestTrue(TEXT("Exact EntityType mapping resolves"), bMatched);
	TestEqual(TEXT("Scale copied to profile"), Profile.Scale, 2.5f);
	TestEqual(TEXT("Label offset copied to profile"), Profile.LabelOffset, FVector(0.0, 0.0, 500.0));

	Pdu.EntityType.Subcategory = 99;
	TestFalse(TEXT("Unmatched EntityType returns false"), UCesiumDISEntityVisualSettings::ResolveFromMappings({ Mapping }, Pdu, Profile));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsSkeletalResolveTest, "cesium_dis.DIS.VisualSettings.SkeletalResolve", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsSkeletalResolveTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;
	Mapping.EntityType.Country = 225;
	Mapping.EntityType.Category = 1;
	Mapping.EntityType.Subcategory = 3;
	Mapping.SkeletalMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Aircrafts/F16/meshes/sk_Jet.sk_Jet")));

	FEntityStatePDU Pdu;
	Pdu.EntityType = Mapping.EntityType;

	FCesiumDISVisualProfile Profile;
	const bool bMatched = UCesiumDISEntityVisualSettings::ResolveFromMappings({ Mapping }, Pdu, Profile);
	TestTrue(TEXT("Skeletal mesh mapping resolves"), bMatched);
	TestNotNull(TEXT("SkeletalMesh loaded into profile"), Profile.SkeletalMesh.Get());
	TestNull(TEXT("StaticMesh is null when only skeletal is set"), Profile.StaticMesh.Get());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsBothMeshResolveTest, "cesium_dis.DIS.VisualSettings.BothMeshResolve", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsBothMeshResolveTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;
	Mapping.EntityType.Country = 225;
	Mapping.EntityType.Category = 1;
	Mapping.EntityType.Subcategory = 3;
	Mapping.StaticMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cone.Cone")));
	Mapping.SkeletalMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Aircrafts/F16/meshes/sk_Jet.sk_Jet")));

	FEntityStatePDU Pdu;
	Pdu.EntityType = Mapping.EntityType;

	FCesiumDISVisualProfile Profile;
	const bool bMatched = UCesiumDISEntityVisualSettings::ResolveFromMappings({ Mapping }, Pdu, Profile);
	TestTrue(TEXT("Both mesh mapping resolves"), bMatched);
	TestNotNull(TEXT("StaticMesh loaded into profile"), Profile.StaticMesh.Get());
	TestNotNull(TEXT("SkeletalMesh loaded into profile"), Profile.SkeletalMesh.Get());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsValidationTest, "cesium_dis.DIS.VisualSettings.Validation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsValidationTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping First;
	First.EntityType.EntityKind = 1;
	First.EntityType.Domain = 2;
	First.EntityType.Country = 225;
	First.EntityType.Category = 1;

	FCesiumDISEntityTypeVisualMapping Duplicate = First;
	TArray<FString> Warnings;
	UCesiumDISEntityVisualSettings::ValidateMappings({ First, Duplicate }, Warnings);

	TestTrue(TEXT("Duplicate EntityType mapping emits warning"), Warnings.ContainsByPredicate([](const FString& Warning)
	{
		return Warning.Contains(TEXT("Duplicate EntityType"));
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsMissingSoftReferenceTest, "cesium_dis.DIS.VisualSettings.MissingSoftReference", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsMissingSoftReferenceTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;
	Mapping.StaticMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/DoesNotExist/MissingMesh.MissingMesh")));

	TArray<FString> Warnings;
	UCesiumDISEntityVisualSettings::ValidateMappings({ Mapping }, Warnings);

	TestTrue(TEXT("Missing soft static mesh reference emits warning"), Warnings.ContainsByPredicate([](const FString& Warning)
	{
		return Warning.Contains(TEXT("unresolved static mesh"));
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsMissingSkeletalSoftReferenceTest, "cesium_dis.DIS.VisualSettings.MissingSkeletalSoftReference", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsMissingSkeletalSoftReferenceTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;
	Mapping.SkeletalMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/DoesNotExist/MissingSkelMesh.MissingSkelMesh")));

	TArray<FString> Warnings;
	UCesiumDISEntityVisualSettings::ValidateMappings({ Mapping }, Warnings);

	TestTrue(TEXT("Missing soft skeletal mesh reference emits warning"), Warnings.ContainsByPredicate([](const FString& Warning)
	{
		return Warning.Contains(TEXT("unresolved skeletal mesh"));
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsNoMeshWarningTest, "cesium_dis.DIS.VisualSettings.NoMeshWarning", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsNoMeshWarningTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;

	TArray<FString> Warnings;
	UCesiumDISEntityVisualSettings::ValidateMappings({ Mapping }, Warnings);

	TestTrue(TEXT("Mapping with no mesh emits warning"), Warnings.ContainsByPredicate([](const FString& Warning)
	{
		return Warning.Contains(TEXT("no static or skeletal mesh"));
	}));
	return true;
}

#endif
