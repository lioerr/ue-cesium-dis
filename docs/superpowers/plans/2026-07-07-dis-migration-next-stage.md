# DIS Migration Next Stage Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Finish the next receive/display stage of the DIS migration by unblocking validation, adding real EntityType-to-asset mappings, and completing viewer/visualization behavior that was only partially covered in the first stage.

**Architecture:** Keep receive/display as the active scope. Do not implement local DIS sending, JSBSim, or Cesium Ion/TMS bootstrap in this plan. Use small C++ settings/helpers/components with automation tests first, then wire them into `ACesiumDISDemoManager` and `ACesiumDISEntityActor`.

**Tech Stack:** Unreal Engine 5.7 C++, GRILL `DISRuntime`, CesiumRuntime, Slate, DeveloperSettings, GameInstanceSubsystems, Unreal Automation Tests, existing copied DIS example content assets.

---

## Scope Decisions

- In scope: validation unblock, real visual mapping config, mesh/actor soft-reference validation, fallback warnings, camera mode behavior, entity list row selection, HUD geospatial fields, label/icon/trail toggles, ECEF-based trail storage.
- Out of scope: `UCesiumDISSenderComponent`, Tank/Aircraft local roles, JSBSim, Cesium Ion/TMS runtime bootstrap, full reference Blueprint migration.
- Current blocker: full `cesium_disEditor` build is blocked by `Plugins/UE_MCP_Bridge` UE 5.7 API errors. This plan validates DIS work by temporarily disabling the plugin unless the user explicitly asks to fix Bridge separately.

## File Structure

### New Files

- `Source/cesium_dis/DIS/CesiumDISEntityCatalog.h`: static/default EntityType mapping seeds for assets already copied into this project.
- `Source/cesium_dis/DIS/CesiumDISEntityCatalog.cpp`: converts known DIS EntityType values into `FCesiumDISEntityTypeVisualMapping` entries.
- `Source/cesium_dis/DIS/CesiumDISGeoUtils.h`: pure helpers for ECEF validation-safe display formatting and distance calculations.
- `Source/cesium_dis/DIS/CesiumDISGeoUtils.cpp`: geospatial math helpers that do not depend on a live world.
- `Source/cesium_dis/DIS/CesiumDISTrailComponent.h`: stores ECEF trail points and exposes capped history for drawing.
- `Source/cesium_dis/DIS/CesiumDISTrailComponent.cpp`: trail point append/clear/cap logic.
- `Source/cesium_dis/Private/Tests/CesiumDISEntityCatalogTests.cpp`: tests known mappings exist for F16, SU33, SA6, M1973, Soldier.
- `Source/cesium_dis/Private/Tests/CesiumDISGeoUtilsTests.cpp`: tests distance/altitude display helpers and invalid ECEF behavior.
- `Source/cesium_dis/Private/Tests/CesiumDISTrailComponentTests.cpp`: tests ECEF trail cap and clear behavior.

### Modified Files

- `cesium_dis.uproject`: temporarily set `UE_MCP_Bridge` `Enabled=false` for build/test validation only.
- `Config/DefaultGame.ini`: add real `EntityTypeMappings` under `[/Script/cesium_dis.CesiumDISEntityVisualSettings]` for current-project assets.
- `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.h`: add mapping metadata fields and a no-load validation result for missing soft references.
- `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.cpp`: support default catalog fallback and richer validation output.
- `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h`: expose view-mode-specific orbit settings and selected entity invalidation helpers.
- `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.cpp`: implement distinct `DirectView`, `LocalOrbit`, and `WorldOrbit` behavior.
- `Source/cesium_dis/DIS/CesiumDISEntityActor.h`: expose direct/local/world camera rig methods, optional icon/trail components, and HUD geospatial access.
- `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`: apply camera mode transforms, update labels, append trail ECEF points.
- `Source/cesium_dis/DIS/CesiumDISEntityHudData.h`: add latitude/longitude/height/distance fields and formatted text.
- `Source/cesium_dis/DIS/CesiumDISDemoManager.h`: add visualization toggles and clickable selection support helpers.
- `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`: use catalog/default mappings, show mapping/fallback warnings, improve HUD text, manage visualization toggles, and keep view mode consistent when selected entities disappear.
- `Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp`: extend tests for default catalog fallback, empty mappings, soft-reference validation, and fallback warning text.
- `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp`: extend tests for mode transition state and selected entity invalidation.

---

## Task 1: Unblock DIS Validation Build

**Files:**
- Modify: `cesium_dis.uproject`

- [ ] **Step 1: Confirm Bridge is the build blocker**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: failure in `Plugins/UE_MCP_Bridge`, with errors in files such as `AnimationHandlers_MotionMatching.cpp`, `AssetHandlers_Import.cpp`, or `ChooserHandlers.cpp`.

- [ ] **Step 2: Disable Bridge for validation**

Modify `cesium_dis.uproject`:

```json
{
	"Name": "UE_MCP_Bridge",
	"Enabled": false
}
```

- [ ] **Step 3: Build with Bridge disabled**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: `Result: Succeeded`.

- [ ] **Step 4: Run current DIS automation suite**

Run each command separately because UE command-line automation does not reliably accept multiple `Automation RunTests` entries in one `-ExecCmds` string:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.Settings; Quit" -log
```

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.Network; Quit" -log
```

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.PduRouter; Quit" -log
```

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.VisualSettings; Quit" -log
```

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.Camera; Quit" -log
```

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.ReceiveComponent; Quit" -log
```

Expected: each matching test group reports `Result={成功}` in `Saved/Logs/cesium_dis.log`.

---

## Task 2: Seed Current-Project Entity Visual Catalog

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISEntityCatalog.h`
- Create: `Source/cesium_dis/DIS/CesiumDISEntityCatalog.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISEntityCatalogTests.cpp`

- [ ] **Step 1: Write failing catalog test**

Create `Source/cesium_dis/Private/Tests/CesiumDISEntityCatalogTests.cpp`:

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISEntityCatalog.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityCatalogDefaultsTest, "cesium_dis.DIS.EntityCatalog.DefaultMappings", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityCatalogDefaultsTest::RunTest(const FString& Parameters)
{
	const TArray<FCesiumDISEntityTypeVisualMapping> Mappings = FCesiumDISEntityCatalog::MakeDefaultMappings();
	TestTrue(TEXT("Default catalog contains multiple mappings"), Mappings.Num() >= 5);

	auto ContainsType = [&Mappings](uint8 Kind, uint8 Domain, uint16 Country, uint8 Category, uint8 Subcategory) -> bool
	{
		return Mappings.ContainsByPredicate([&](const FCesiumDISEntityTypeVisualMapping& Mapping)
		{
			return Mapping.EntityType.EntityKind == Kind
				&& Mapping.EntityType.Domain == Domain
				&& Mapping.EntityType.Country == Country
				&& Mapping.EntityType.Category == Category
				&& Mapping.EntityType.Subcategory == Subcategory;
		});
	};

	TestTrue(TEXT("F16 EntityType exists"), ContainsType(1, 2, 225, 1, 3));
	TestTrue(TEXT("SU33 EntityType exists"), ContainsType(1, 2, 222, 1, 20));
	TestTrue(TEXT("SA6 EntityType exists"), ContainsType(1, 1, 222, 28, 6));
	TestTrue(TEXT("M1973 EntityType exists"), ContainsType(3, 1, 225, 4, 0));
	TestTrue(TEXT("Soldier EntityType exists"), ContainsType(3, 1, 222, 19, 0));
	return true;
}

#endif
```

- [ ] **Step 2: Run test to verify it fails**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: compile fails because `DIS/CesiumDISEntityCatalog.h` does not exist.

- [ ] **Step 3: Add catalog declarations**

Create `Source/cesium_dis/DIS/CesiumDISEntityCatalog.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "CesiumDISEntityVisualSettings.h"

struct FCesiumDISEntityCatalog
{
	static TArray<FCesiumDISEntityTypeVisualMapping> MakeDefaultMappings();
};
```

- [ ] **Step 4: Implement default mappings**

Create `Source/cesium_dis/DIS/CesiumDISEntityCatalog.cpp`:

```cpp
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

FCesiumDISEntityTypeVisualMapping MakeMapping(const FEntityType& EntityType, const TCHAR* MeshPath, float Scale, const FVector& LabelOffset)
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
	Mappings.Add(MakeMapping(MakeEntityType(1, 2, 225, 1, 3), TEXT("/Game/Aircrafts/F16/F16.F16"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeMapping(MakeEntityType(1, 2, 222, 1, 20), TEXT("/Game/Aircrafts/SU33/Meshes/SK_SU_33_D_Flanker.SK_SU_33_D_Flanker"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeMapping(MakeEntityType(1, 1, 222, 28, 6), TEXT("/Game/GroundUnits/SA-6/SA-6.SA-6"), 1.0f, FVector(0.0, 0.0, 300.0)));
	Mappings.Add(MakeMapping(MakeEntityType(3, 1, 225, 4, 0), TEXT("/Game/GroundUnits/M-1973/Meshes/SK_East_SPG_2S3Akatsia.SK_East_SPG_2S3Akatsia"), 1.0f, FVector(0.0, 0.0, 300.0)));
	Mappings.Add(MakeMapping(MakeEntityType(3, 1, 222, 19, 0), TEXT("/Game/Actors/DISEntities/Ground/DISEntity_Soldier.DISEntity_Soldier"), 1.0f, FVector(0.0, 0.0, 220.0)));
	return Mappings;
}
```

- [ ] **Step 5: Add catalog fallback setting**

Modify `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.h`:

```cpp
UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Visual")
bool bUseDefaultEntityCatalog = true;
```

- [ ] **Step 6: Use catalog fallback in settings resolution**

Modify `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.cpp`:

```cpp
#include "CesiumDISEntityCatalog.h"

bool UCesiumDISEntityVisualSettings::ResolveVisualProfile(const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile) const
{
	if (ResolveFromMappings(EntityTypeMappings, Pdu, OutProfile))
	{
		return true;
	}

	if (bUseDefaultEntityCatalog)
	{
		return ResolveFromMappings(FCesiumDISEntityCatalog::MakeDefaultMappings(), Pdu, OutProfile);
	}

	return false;
}
```

- [ ] **Step 7: Run catalog tests**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.EntityCatalog; Quit" -log
```

Expected: `Result={成功}`.

---

## Task 3: Validate Asset Paths Without Loading Everything

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp`

- [ ] **Step 1: Write failing validation test**

Append to `Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp`:

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsMissingSoftReferenceTest, "cesium_dis.DIS.VisualSettings.MissingSoftReference", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsMissingSoftReferenceTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;
	Mapping.StaticMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/DoesNotExist/MissingMesh.MissingMesh")));

	TArray<FString> Warnings;
	UCesiumDISEntityVisualSettings::ValidateMappings({ Mapping }, Warnings);

	TestTrue(TEXT("Missing soft mesh reference emits warning"), Warnings.ContainsByPredicate([](const FString& Warning)
	{
		return Warning.Contains(TEXT("unresolved static mesh"));
	}));
	return true;
}
```

- [ ] **Step 2: Run test to verify it fails**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.VisualSettings.MissingSoftReference; Quit" -log
```

Expected: test fails because validation does not check unresolved soft references.

- [ ] **Step 3: Add soft-reference validation**

Modify `UCesiumDISEntityVisualSettings::ValidateMappings`:

```cpp
if (!Mapping.StaticMesh.IsNull() && !Mapping.StaticMesh.ToSoftObjectPath().IsValid())
{
	OutWarnings.Add(FString::Printf(TEXT("Visual mapping has invalid static mesh path: %s"), *EntityTypeKey));
}
else if (!Mapping.StaticMesh.IsNull() && !FPackageName::DoesPackageExist(Mapping.StaticMesh.ToSoftObjectPath().GetLongPackageName()))
{
	OutWarnings.Add(FString::Printf(TEXT("Visual mapping has unresolved static mesh: %s -> %s"), *EntityTypeKey, *Mapping.StaticMesh.ToString()));
}
```

Also include:

```cpp
#include "Misc/PackageName.h"
```

- [ ] **Step 4: Run validation tests**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.VisualSettings; Quit" -log
```

Expected: `Resolve`, `Validation`, and `MissingSoftReference` all pass.

---

## Task 4: Complete Camera Mode Behavior

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp`

- [ ] **Step 1: Write failing camera transition test**

Append to `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp`:

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISCameraModeStateTest, "cesium_dis.DIS.Camera.StateTransitions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCameraModeStateTest::RunTest(const FString& Parameters)
{
	UCesiumDISCameraRigComponent* Rig = NewObject<UCesiumDISCameraRigComponent>();
	TestEqual(TEXT("Default mode is FreeFlying"), Rig->GetViewMode(), ECesiumDISEntityViewMode::FreeFlying);

	Rig->SetViewModeForTest(ECesiumDISEntityViewMode::DirectView);
	TestEqual(TEXT("DirectView can be selected"), Rig->GetViewMode(), ECesiumDISEntityViewMode::DirectView);

	Rig->SetViewModeForTest(ECesiumDISEntityViewMode::WorldOrbit);
	TestEqual(TEXT("WorldOrbit can be selected"), Rig->GetViewMode(), ECesiumDISEntityViewMode::WorldOrbit);

	Rig->ClearTrackedEntityForTest();
	TestEqual(TEXT("Missing tracked entity restores FreeFlying"), Rig->GetViewMode(), ECesiumDISEntityViewMode::FreeFlying);
	return true;
}
```

- [ ] **Step 2: Run test to verify it fails**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.Camera.StateTransitions; Quit" -log
```

Expected: compile fails because test helpers do not exist.

- [ ] **Step 3: Add testable state helpers**

Modify `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h`:

```cpp
#if WITH_DEV_AUTOMATION_TESTS
	void SetViewModeForTest(ECesiumDISEntityViewMode NewMode) { ViewMode = NewMode; }
	void ClearTrackedEntityForTest() { TrackedEntity.Reset(); ViewMode = ECesiumDISEntityViewMode::FreeFlying; }
#endif

private:
	TWeakObjectPtr<ACesiumDISEntityActor> TrackedEntity;
```

- [ ] **Step 4: Track entity and mode in production methods**

Modify `SetViewMode`:

```cpp
TrackedEntity = EntityActor;
ViewMode = NewMode;
PlayerController->SetViewTargetWithBlend(EntityActor, 0.35f);
```

Modify `RestoreFreeView`:

```cpp
TrackedEntity.Reset();
ViewMode = ECesiumDISEntityViewMode::FreeFlying;
```

- [ ] **Step 5: Add actor camera mode transform method**

Modify `Source/cesium_dis/DIS/CesiumDISEntityActor.h`:

```cpp
void ApplyCameraViewMode(ECesiumDISEntityViewMode ViewMode);
```

Include `CesiumDISCameraTypes.h`.

Modify `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`:

```cpp
void ACesiumDISEntityActor::ApplyCameraViewMode(ECesiumDISEntityViewMode ViewMode)
{
	if (!CameraBoom)
	{
		return;
	}

	switch (ViewMode)
	{
	case ECesiumDISEntityViewMode::DirectView:
		CameraBoom->TargetArmLength = 850.0f;
		CameraBoom->SetRelativeRotation(FRotator(-8.0f, 0.0f, 0.0f));
		break;
	case ECesiumDISEntityViewMode::LocalOrbit:
		UpdateFollowCameraTransform();
		break;
	case ECesiumDISEntityViewMode::WorldOrbit:
		CameraBoom->TargetArmLength = CameraOrbitDistance;
		CameraBoom->SetWorldRotation(FRotator(CameraOrbitPitchDegrees, CameraOrbitYawDegrees, 0.0f));
		break;
	case ECesiumDISEntityViewMode::FreeFlying:
		break;
	}
}
```

- [ ] **Step 6: Apply actor camera mode from rig**

Modify `UCesiumDISCameraRigComponent::SetViewMode`:

```cpp
EntityActor->ApplyCameraViewMode(NewMode);
```

- [ ] **Step 7: Run camera tests**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.Camera; Quit" -log
```

Expected: `ModeText` and `StateTransitions` pass.

---

## Task 5: Add Geospatial HUD Fields

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISGeoUtils.h`
- Create: `Source/cesium_dis/DIS/CesiumDISGeoUtils.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityHudData.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISGeoUtilsTests.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISEntityHudDataTests.cpp`

- [ ] **Step 1: Write failing geo utility test**

Create `Source/cesium_dis/Private/Tests/CesiumDISGeoUtilsTests.cpp`:

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISGeoUtils.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISGeoUtilsDistanceTest, "cesium_dis.DIS.GeoUtils.Distance", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISGeoUtilsDistanceTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Distance between nearby ECEF points is computed in meters"), FMath::IsNearlyEqual(FCesiumDISGeoUtils::DistanceMeters(FVector(6378137.0, 0.0, 0.0), FVector(6378138.0, 0.0, 0.0)), 1.0f));
	TestEqual(TEXT("Invalid ECEF formats as unavailable"), FCesiumDISGeoUtils::FormatEcefSummary(FVector::ZeroVector), FString(TEXT("N/A")));
	return true;
}

#endif
```

- [ ] **Step 2: Run test to verify it fails**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: compile fails because `CesiumDISGeoUtils.h` does not exist.

- [ ] **Step 3: Add geo utility API**

Create `Source/cesium_dis/DIS/CesiumDISGeoUtils.h`:

```cpp
#pragma once

#include "CoreMinimal.h"

struct FCesiumDISGeoUtils
{
	static float DistanceMeters(const FVector& EcefA, const FVector& EcefB);
	static FString FormatEcefSummary(const FVector& Ecef);
};
```

- [ ] **Step 4: Implement utility**

Create `Source/cesium_dis/DIS/CesiumDISGeoUtils.cpp`:

```cpp
#include "CesiumDISGeoUtils.h"

#include "CesiumDISStateConverter.h"

float FCesiumDISGeoUtils::DistanceMeters(const FVector& EcefA, const FVector& EcefB)
{
	return static_cast<float>(FVector::Distance(EcefA, EcefB));
}

FString FCesiumDISGeoUtils::FormatEcefSummary(const FVector& Ecef)
{
	FEntityStatePDU Pdu;
	Pdu.EcefLocation = Ecef;
	if (!FCesiumDISStateConverter::IsValidEntityState(Pdu))
	{
		return TEXT("N/A");
	}

	return FString::Printf(TEXT("%.1f / %.1f / %.1f m"), Ecef.X, Ecef.Y, Ecef.Z);
}
```

- [ ] **Step 5: Extend HUD data**

Modify `Source/cesium_dis/DIS/CesiumDISEntityHudData.h`:

```cpp
FString EcefSummaryText;
float DistanceFromReferenceMeters = -1.0f;
```

Set `EcefSummaryText` in `FromEntityState` using `FCesiumDISGeoUtils::FormatEcefSummary(Pdu.EcefLocation)`.

- [ ] **Step 6: Show ECEF summary in selected panel**

Modify `MakeSelectedEntityPanelText` in `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp` to use `Data.EcefSummaryText` instead of raw `%.1f / %.1f / %.1f m` formatting.

- [ ] **Step 7: Run geo and HUD tests**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.GeoUtils; Quit" -log
```

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.EntityHudData; Quit" -log
```

Expected: both groups pass.

---

## Task 6: Add Visualization Toggles To Settings

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISSettings.h`
- Modify: `Config/DefaultGame.ini`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp`

- [ ] **Step 1: Write failing settings toggle test**

Append to `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp`:

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISVisualizationSettingsDefaultsTest, "cesium_dis.DIS.Settings.VisualizationDefaults", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISVisualizationSettingsDefaultsTest::RunTest(const FString& Parameters)
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	TestTrue(TEXT("Labels are enabled by default"), Settings->Visualization.bShowLabels);
	TestFalse(TEXT("Icons are disabled by default"), Settings->Visualization.bShowIcons);
	TestFalse(TEXT("Trails are disabled by default"), Settings->Visualization.bShowTrails);
	TestEqual(TEXT("Trail point cap has safe default"), Settings->Visualization.MaxTrailPointsPerEntity, 120);
	return true;
}
```

- [ ] **Step 2: Run test to verify it fails**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.Settings.VisualizationDefaults; Quit" -log
```

Expected: compile fails because `Visualization` does not exist.

- [ ] **Step 3: Add visualization settings struct**

Modify `Source/cesium_dis/DIS/CesiumDISSettings.h`:

```cpp
USTRUCT(BlueprintType)
struct FCesiumDISVisualizationSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	bool bShowLabels = true;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	bool bShowIcons = false;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
	bool bShowTrails = false;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization", meta = (ClampMin = "2", ClampMax = "2000"))
	int32 MaxTrailPointsPerEntity = 120;
};
```

Add to `UCesiumDISSettings`:

```cpp
UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Visualization")
FCesiumDISVisualizationSettings Visualization;
```

- [ ] **Step 4: Add config defaults**

Modify `Config/DefaultGame.ini`:

```ini
Visualization=(bShowLabels=True,bShowIcons=False,bShowTrails=False,MaxTrailPointsPerEntity=120)
```

- [ ] **Step 5: Apply label visibility**

Add method to `ACesiumDISEntityActor`:

```cpp
void SetVisualizationOptions(bool bShowLabels, bool bShowIcons, bool bShowTrails, int32 MaxTrailPoints);
```

Implement label visibility:

```cpp
if (Label)
{
	Label->SetVisibility(bShowLabels);
}
```

- [ ] **Step 6: Apply settings when spawning entities**

In `ACesiumDISDemoManager::FindOrSpawnEntity`, after `InitializeFromEntityState`, read `UCesiumDISSettings` and call `SetVisualizationOptions`.

- [ ] **Step 7: Run settings tests**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.Settings; Quit" -log
```

Expected: all settings tests pass.

---

## Task 7: Add ECEF Trail Component

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISTrailComponent.h`
- Create: `Source/cesium_dis/DIS/CesiumDISTrailComponent.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISTrailComponentTests.cpp`

- [ ] **Step 1: Write failing trail test**

Create `Source/cesium_dis/Private/Tests/CesiumDISTrailComponentTests.cpp`:

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISTrailComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISTrailComponentHistoryTest, "cesium_dis.DIS.TrailComponent.HistoryCap", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISTrailComponentHistoryTest::RunTest(const FString& Parameters)
{
	UCesiumDISTrailComponent* Trail = NewObject<UCesiumDISTrailComponent>();
	Trail->SetMaxTrailPoints(3);
	Trail->AppendEcefPoint(FVector(1.0, 0.0, 0.0));
	Trail->AppendEcefPoint(FVector(2.0, 0.0, 0.0));
	Trail->AppendEcefPoint(FVector(3.0, 0.0, 0.0));
	Trail->AppendEcefPoint(FVector(4.0, 0.0, 0.0));

	TestEqual(TEXT("Trail is capped"), Trail->GetEcefPoints().Num(), 3);
	TestEqual(TEXT("Oldest point is dropped"), Trail->GetEcefPoints()[0], FVector(2.0, 0.0, 0.0));
	Trail->ClearTrail();
	TestEqual(TEXT("Clear removes all points"), Trail->GetEcefPoints().Num(), 0);
	return true;
}

#endif
```

- [ ] **Step 2: Run test to verify it fails**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: compile fails because `CesiumDISTrailComponent.h` does not exist.

- [ ] **Step 3: Add trail component API**

Create `Source/cesium_dis/DIS/CesiumDISTrailComponent.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CesiumDISTrailComponent.generated.h"

UCLASS(ClassGroup = (CesiumDIS), meta = (BlueprintSpawnableComponent))
class CESIUM_DIS_API UCesiumDISTrailComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void SetMaxTrailPoints(int32 InMaxTrailPoints);
	void AppendEcefPoint(const FVector& EcefPoint);
	void ClearTrail();
	const TArray<FVector>& GetEcefPoints() const { return EcefPoints; }

private:
	int32 MaxTrailPoints = 120;
	TArray<FVector> EcefPoints;
};
```

- [ ] **Step 4: Implement trail component**

Create `Source/cesium_dis/DIS/CesiumDISTrailComponent.cpp`:

```cpp
#include "CesiumDISTrailComponent.h"

void UCesiumDISTrailComponent::SetMaxTrailPoints(int32 InMaxTrailPoints)
{
	MaxTrailPoints = FMath::Max(InMaxTrailPoints, 2);
	while (EcefPoints.Num() > MaxTrailPoints)
	{
		EcefPoints.RemoveAt(0);
	}
}

void UCesiumDISTrailComponent::AppendEcefPoint(const FVector& EcefPoint)
{
	EcefPoints.Add(EcefPoint);
	while (EcefPoints.Num() > MaxTrailPoints)
	{
		EcefPoints.RemoveAt(0);
	}
}

void UCesiumDISTrailComponent::ClearTrail()
{
	EcefPoints.Reset();
}
```

- [ ] **Step 5: Attach trail to entity actor**

Add component member to `ACesiumDISEntityActor`:

```cpp
UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
TObjectPtr<UCesiumDISTrailComponent> TrailComponent;
```

Create it in constructor:

```cpp
TrailComponent = CreateDefaultSubobject<UCesiumDISTrailComponent>(TEXT("DISTrail"));
```

Append ECEF after successful apply in `ApplyStateToCesium` when trails are enabled.

- [ ] **Step 6: Run trail tests**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.TrailComponent; Quit" -log
```

Expected: `Result={成功}`.

---

## Task 8: Add Manual PIE Acceptance Checklist

**Files:**
- Create: `docs/validation/CesiumDIS_Receive_Display_Checklist.md`

- [ ] **Step 1: Create validation checklist**

Create `docs/validation/CesiumDIS_Receive_Display_Checklist.md`:

```markdown
# Cesium DIS Receive/Display Validation Checklist

## Build

- [ ] `UE_MCP_Bridge` is disabled or fixed for UE 5.7.
- [ ] `cesium_disEditor Win64 Development` build succeeds.

## Startup

- [ ] DIS Options opens before capture.
- [ ] Defaults show `0.0.0.0`, port `3001`, Exercise ID `1`.
- [ ] Start Capture opens receive socket and status changes to Listening.

## Entity Receive

- [ ] F16 EntityType `1.2.225.1.3.0.0` spawns with mapped visual or a logged fallback reason.
- [ ] SA6 EntityType `1.1.222.28.6.2.0` spawns with mapped visual or a logged fallback reason.
- [ ] Incorrect Exercise ID packets are ignored.
- [ ] Remove Entity PDU removes the matching entity key.

## UI Input

- [ ] Clicking blank space in the right-bottom entity list does not hide the mouse.
- [ ] Clicking blank space in the left-bottom detail panel does not pass through to Cesium camera controls.
- [ ] Clicking outside fixed panel bounds still allows map interaction.

## Camera Modes

- [ ] Free Flying restores the previous player view.
- [ ] Direct View follows the selected entity from a fixed forward view.
- [ ] Local Orbit rotates around the selected entity using right mouse drag.
- [ ] World Orbit keeps orbit orientation independent of entity yaw.
- [ ] Destroying or clearing the selected entity restores Free Flying.

## Visualization

- [ ] Labels can be hidden without restarting receive.
- [ ] Trail history remains stable after Cesium origin rebasing or is visibly disabled with a warning.
```

- [ ] **Step 2: Use checklist after automation passes**

Run PIE manually and check each item. Record failures at the bottom of the checklist under `## Findings` with date/time and map name.

---

## Follow-Up Plans To Write Separately

- Sender roles plan: `UCesiumDISSenderComponent`, `ACesiumDISLocalEntityActor`, send socket lifecycle, Wireshark validation, second receiver validation.
- Cesium world bootstrap plan: `UCesiumDISWorldSettings`, `UCesiumDISWorldBootstrapSubsystem`, terrain/photogrammetry URL and Ion token handling without committing secrets.
- Reference Blueprint audit plan: inspect `DISGameState`, `DISEntity_BPBase`, sender assets, DIS options widgets, and camera widgets inside the editor; document only behavior worth reimplementing in C++.

## Verification Matrix

- Build: `& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex`
- Catalog tests: `Automation RunTests cesium_dis.DIS.EntityCatalog`
- Visual tests: `Automation RunTests cesium_dis.DIS.VisualSettings`
- Camera tests: `Automation RunTests cesium_dis.DIS.Camera`
- Geo tests: `Automation RunTests cesium_dis.DIS.GeoUtils`
- Trail tests: `Automation RunTests cesium_dis.DIS.TrailComponent`
- Existing receive tests: `Automation RunTests cesium_dis.DIS.ReceiveComponent`
- Manual PIE checklist: `docs/validation/CesiumDIS_Receive_Display_Checklist.md`

## Self-Review Notes

- Spec coverage: this plan covers the partial/uncovered receive-display areas from the guide: real visual mappings, asset validation, camera mode behavior, HUD geospatial data, visualization toggles, ECEF trail storage, validation unblock, and manual PIE checks.
- Intentional scoping: sender roles, JSBSim, and Cesium Ion/TMS are not implemented here because each requires separate behavior discovery and validation.
- Completion scan: tasks include concrete files, test-first steps, code snippets, commands, and expected results for the next-stage receive/display work.
