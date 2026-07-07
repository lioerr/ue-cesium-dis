# Cesium DIS Demo Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a GRILL-led Cesium DIS visualization demo that first shows a DIS Options configuration panel, receives Entity State PDUs after the user starts capture, spawns Cesium-anchored entities, applies GRILL dead reckoning/smoothing, and exposes runtime status.

**Architecture:** Keep GRILL DIS responsible for UDP, PDU parsing, and dead reckoning. Add a Cesium-specific manager, startup DIS Options panel, and entity actor that adapt GRILL state into Cesium GlobeAnchor placement, model/profile selection, labels, and demo HUD state.

**Tech Stack:** Unreal Engine 5.7 C++, CesiumForUnreal, GRILLDISForUnreal `DISRuntime`, `UCesiumGlobeAnchorComponent`, `UDISReceiveComponent`, `UPDUProcessor`, `UUDPSubsystem`, Unreal automation tests, existing Python DIS simulator.

---

## File Structure

- Modify: `Source/cesium_dis/cesium_dis.Build.cs`
  - Add include paths and dependencies required by the new Cesium/GRILL/HUD code.

- Create: `Source/cesium_dis/DIS/CesiumDISVisualProfile.h`
  - Defines display profile structs and movement mode enum.

- Create: `Source/cesium_dis/DIS/CesiumDISStateConverter.h`
- Create: `Source/cesium_dis/DIS/CesiumDISStateConverter.cpp`
  - Validates PDU state, converts DIS orientation into Cesium East-South-Up rotation, and detects large jumps.

- Create: `Source/cesium_dis/DIS/CesiumDISEntityActor.h`
- Create: `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`
  - Visualizes one DIS entity using Cesium GlobeAnchor, GRILL receive component, mesh/label components, and visual profile data.

- Create: `Source/cesium_dis/DIS/CesiumDISDemoManager.h`
- Create: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
  - Level-placed entry actor that opens GRILL UDP receive socket, subscribes to PDU events, spawns/updates/removes entity actors, and exposes status data.

- Create: `Source/cesium_dis/DIS/CesiumDISStatusTypes.h`
  - Defines a compact status snapshot struct used by UI or Blueprints.

- Create: `Source/cesium_dis/DIS/CesiumDISStatusWidget.h`
- Create: `Source/cesium_dis/DIS/CesiumDISStatusWidget.cpp`
  - Startup DIS Options/status widget bridge. The visible panel must appear before capture starts and must expose Start/Stop/Restart/Clear controls.

- Create or modify: `Source/cesium_dis/DIS/CesiumDISOptionsPanel` implementation inside manager/widget code
  - Runtime panel shown automatically at Play start. It configures receive IP, receive port, exercise ID, movement mode, entity timeout, and status overlay visibility before starting UDP capture.

- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
  - Center the DIS Options panel as a semi-transparent modal and add a compact status-panel button to reopen it.

- Create: `Source/cesium_dis/Private/Tests/CesiumDISStateConverterTests.cpp`
  - Automation tests for validation, basic orientation conversion, and jump detection.

- Modify: `Source/cesium_dis/DIS/DISVisualizationManager.h`
- Modify: `Source/cesium_dis/DIS/DISVisualizationManager.cpp`
- Modify: `Source/cesium_dis/DIS/DISSmoothEntityActor.h`
- Modify: `Source/cesium_dis/DIS/DISSmoothEntityActor.cpp`
  - Leave existing classes compiling, but stop treating them as the preferred path. Add deprecation comments only if needed after the new manager is working.

## Task 0A: Center DIS Options Modal And Opener

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
- Modify: `docs/superpowers/specs/2026-07-07-cesium-dis-demo-design.md`

- [ ] **Step 1: Add an open-options callback**

Declare `FReply HandleOpenOptionsClicked();` next to the other Slate button callbacks in `ACesiumDISDemoManager`.

- [ ] **Step 2: Center the options modal**

Change `CreateOptionsPanel()` so the viewport widget is a full-screen overlay with a semi-transparent dark backdrop and a centered fixed-width rectangular panel.

- [ ] **Step 3: Add modal close control**

Add a small `X` button in the modal header that calls `HandleHideOptionsClicked()`.

- [ ] **Step 4: Add compact opener button**

Add an `Open DIS Options` button to the compact status panel that calls `HandleOpenOptionsClicked()`.

- [ ] **Step 5: Prevent duplicate panels**

Keep the existing `OptionsPanelWidget.IsValid()` guard so repeated opener clicks do not add duplicate viewport widgets.

- [ ] **Step 6: Verify**

Run: `& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex`

Run: `& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.StateConverter; Quit"`

## Task 1: Module Dependencies And State Types

**Files:**
- Modify: `Source/cesium_dis/cesium_dis.Build.cs`
- Create: `Source/cesium_dis/DIS/CesiumDISVisualProfile.h`
- Create: `Source/cesium_dis/DIS/CesiumDISStatusTypes.h`

- [ ] **Step 1: Update module dependencies and include paths**

Patch `Source/cesium_dis/cesium_dis.Build.cs` to include `System.IO`, add `UMG`, `Slate`, `SlateCore`, `Json`, and `ProceduralMeshComponent`, and add module include paths.

Use this complete file content:

```csharp
// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;

public class cesium_dis : ModuleRules
{
	public cesium_dis(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"Sockets",
			"Networking",
			"UMG",
			"Slate",
			"SlateCore",
			"Json",
			"JsonUtilities",
			"CesiumRuntime",
			"DISRuntime",
			"ProceduralMeshComponent"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.Add(ModuleDirectory);
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS"));
	}
}
```

- [ ] **Step 2: Add visual profile types**

Create `Source/cesium_dis/DIS/CesiumDISVisualProfile.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "PDUMasterInclude.h"
#include "CesiumDISVisualProfile.generated.h"

UENUM(BlueprintType)
enum class ECesiumDISMovementMode : uint8
{
	RawPDU UMETA(DisplayName = "Raw PDU"),
	DeadReckoning UMETA(DisplayName = "Dead Reckoning"),
	DeadReckoningSmoothed UMETA(DisplayName = "Dead Reckoning Smoothed")
};

USTRUCT(BlueprintType)
struct FCesiumDISVisualProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FString Marking = TEXT("*");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FEntityType EntityTypeFilter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TObjectPtr<UStaticMesh> StaticMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FString RuntimeGlbPath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ClampMin = "0.001"))
	float Scale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FVector LabelOffset = FVector(0.0, 0.0, 220.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	bool bOverrideForceColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (EditCondition = "bOverrideForceColor"))
	FColor ForceColorOverride = FColor::White;

	bool Matches(const FEntityStatePDU& Pdu) const
	{
		const FString TrimmedMarking = Pdu.Marking.TrimStartAndEnd();
		const bool bMarkingMatches = Marking == TEXT("*") || Marking.Equals(TrimmedMarking, ESearchCase::IgnoreCase);
		const bool bEntityTypeMatches = EntityTypeFilter == FEntityType() || EntityTypeFilter == Pdu.EntityType;
		return bMarkingMatches && bEntityTypeMatches;
	}
};
```

- [ ] **Step 3: Add status snapshot type**

Create `Source/cesium_dis/DIS/CesiumDISStatusTypes.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "CesiumDISVisualProfile.h"
#include "CesiumDISStatusTypes.generated.h"

USTRUCT(BlueprintType)
struct FCesiumDISStatusSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	bool bListening = false;

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	FString ListenAddress = TEXT("0.0.0.0");

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	int32 ListenPort = 3001;

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	int32 TrackedEntityCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	float SecondsSinceLastPdu = -1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
	FString LastWarning;
};
```

- [ ] **Step 4: Build to verify type headers compile**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: build succeeds. If it fails on `FEntityType::operator==` constness, replace the `bEntityTypeMatches` line with this explicit comparison:

```cpp
const bool bEntityTypeMatches = EntityTypeFilter == FEntityType() || EntityTypeFilter.ToString() == Pdu.EntityType.ToString();
```

- [ ] **Step 5: Commit or record no-git status**

Run:

```powershell
git status --short
```

Expected in current workspace: `fatal: not a git repository`. Because this workspace is not a git repo, do not run commit commands. Record the changed files in the implementation summary instead.

## Task 2: State Converter And Automation Tests

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISStateConverter.h`
- Create: `Source/cesium_dis/DIS/CesiumDISStateConverter.cpp`
- Create: `Source/cesium_dis/Private/Tests/CesiumDISStateConverterTests.cpp`

- [ ] **Step 1: Write failing automation tests**

Create `Source/cesium_dis/Private/Tests/CesiumDISStateConverterTests.cpp`:

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "DIS/CesiumDISStateConverter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISStateConverterValidityTest, "cesium_dis.DIS.StateConverter.Validity", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISStateConverterValidityTest::RunTest(const FString& Parameters)
{
	FEntityStatePDU Pdu;
	Pdu.EcefLocation = FVector(6378137.0, 0.0, 0.0);
	TestTrue(TEXT("ECEF on earth surface is valid"), FCesiumDISStateConverter::IsValidEntityState(Pdu));

	Pdu.EcefLocation = FVector::ZeroVector;
	TestFalse(TEXT("Zero ECEF is invalid for display"), FCesiumDISStateConverter::IsValidEntityState(Pdu));

	Pdu.EcefLocation = FVector(NAN, 0.0, 0.0);
	TestFalse(TEXT("NaN ECEF is invalid"), FCesiumDISStateConverter::IsValidEntityState(Pdu));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISStateConverterJumpTest, "cesium_dis.DIS.StateConverter.JumpDetection", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISStateConverterJumpTest::RunTest(const FString& Parameters)
{
	const FVector Current(6378137.0, 0.0, 0.0);
	const FVector Nearby(6378138.0, 0.0, 0.0);
	const FVector FarAway(6378137.0 + 1000000.0, 0.0, 0.0);

	TestFalse(TEXT("Nearby update is not a jump"), FCesiumDISStateConverter::IsLargeJump(Current, Nearby, 10.0f));
	TestTrue(TEXT("Large update is a jump"), FCesiumDISStateConverter::IsLargeJump(Current, FarAway, 10.0f));

	return true;
}

#endif
```

- [ ] **Step 2: Build to verify tests fail because converter does not exist**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: compile fails with an include or unresolved symbol error for `CesiumDISStateConverter.h` / `FCesiumDISStateConverter`.

- [ ] **Step 3: Add converter header**

Create `Source/cesium_dis/DIS/CesiumDISStateConverter.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "PDUMasterInclude.h"

struct FCesiumDISStateConverter
{
	static bool IsFiniteVector(const FVector& Vector);
	static bool IsValidEntityState(const FEntityStatePDU& Pdu);
	static bool IsLargeJump(const FVector& CurrentEcef, const FVector& NextEcef, float MaxDeltaMeters);
	static FQuat MakeEastSouthUpRotation(const FEntityStatePDU& Pdu);
};
```

- [ ] **Step 4: Add converter implementation**

Create `Source/cesium_dis/DIS/CesiumDISStateConverter.cpp`:

```cpp
#include "CesiumDISStateConverter.h"

bool FCesiumDISStateConverter::IsFiniteVector(const FVector& Vector)
{
	return FMath::IsFinite(Vector.X) && FMath::IsFinite(Vector.Y) && FMath::IsFinite(Vector.Z);
}

bool FCesiumDISStateConverter::IsValidEntityState(const FEntityStatePDU& Pdu)
{
	if (!IsFiniteVector(Pdu.EcefLocation))
	{
		return false;
	}

	// ECEF zero is Earth's center and is not a valid visual location for DIS entities in this demo.
	return !Pdu.EcefLocation.IsNearlyZero(1.0);
}

bool FCesiumDISStateConverter::IsLargeJump(const FVector& CurrentEcef, const FVector& NextEcef, float MaxDeltaMeters)
{
	if (!IsFiniteVector(CurrentEcef) || !IsFiniteVector(NextEcef))
	{
		return true;
	}

	return FVector::Distance(CurrentEcef, NextEcef) > MaxDeltaMeters;
}

FQuat FCesiumDISStateConverter::MakeEastSouthUpRotation(const FEntityStatePDU& Pdu)
{
	const float YawDeg = -FMath::RadiansToDegrees(Pdu.EntityOrientation.Yaw);
	const float PitchDeg = FMath::RadiansToDegrees(Pdu.EntityOrientation.Pitch);
	const float RollDeg = FMath::RadiansToDegrees(Pdu.EntityOrientation.Roll);
	return FRotator(PitchDeg, YawDeg, RollDeg).Quaternion();
}
```

- [ ] **Step 5: Build to verify converter compiles**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: build succeeds.

## Task 3: Cesium Entity Actor

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISEntityActor.h`
- Create: `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`

- [ ] **Step 1: Add entity actor header**

Create `Source/cesium_dis/DIS/CesiumDISEntityActor.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CesiumDISVisualProfile.h"
#include "PDUMasterInclude.h"
#include "CesiumDISEntityActor.generated.h"

class UCesiumGlobeAnchorComponent;
class UDISReceiveComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISEntityActor : public AActor
{
	GENERATED_BODY()

public:
	ACesiumDISEntityActor();

	void InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode);
	void HandleEntityStatePDU(const FEntityStatePDU& Pdu);
	void HandleEntityStateUpdatePDU(const FEntityStateUpdatePDU& Pdu);

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	FEntityID GetEntityID() const { return EntityID; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	FString GetEntityMarking() const { return Marking; }

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Entity")
	bool IsUsingFallbackVisual() const { return bUsingFallbackVisual; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement", meta = (ClampMin = "0.0"))
	float MaxSingleUpdateMeters = 50000.0f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCesiumGlobeAnchorComponent> GlobeAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UDISReceiveComponent> DISReceiveComponent;

private:
	UFUNCTION()
	void OnDeadReckoningUpdate(FEntityStatePDU Pdu);

	UFUNCTION()
	void OnReceivedEntityState(FEntityStatePDU Pdu);

	UFUNCTION()
	void OnReceivedEntityStateUpdate(FEntityStateUpdatePDU Pdu);

	void ApplyVisualProfile();
	void ApplyStateToCesium(const FEntityStatePDU& Pdu, bool bAllowJumpReset);
	void UpdateLabel();
	FColor GetForceColor() const;

	FEntityID EntityID;
	FString Marking;
	EForceID ForceID = EForceID::Other;
	FCesiumDISVisualProfile VisualProfile;
	FVector LastAppliedEcef = FVector::ZeroVector;
	bool bHasAppliedState = false;
	bool bUsingFallbackVisual = false;
};
```

- [ ] **Step 2: Add entity actor implementation**

Create `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`:

```cpp
#include "CesiumDISEntityActor.h"

#include "CesiumDISStateConverter.h"
#include "CesiumGlobeAnchorComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "DISReceiveComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ACesiumDISEntityActor::ACesiumDISEntityActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetRelativeScale3D(FVector(120.0f, 60.0f, 30.0f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (ConeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(ConeMesh.Object);
	}

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Root);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(90.0f);

	GlobeAnchor = CreateDefaultSubobject<UCesiumGlobeAnchorComponent>(TEXT("CesiumGlobeAnchor"));
	GlobeAnchor->SetAdjustOrientationForGlobeWhenMoving(true);
	GlobeAnchor->SetTeleportWhenUpdatingTransform(true);

	DISReceiveComponent = CreateDefaultSubobject<UDISReceiveComponent>(TEXT("DISReceiveComponent"));
	DISReceiveComponent->ApplyToOwner = false;
	DISReceiveComponent->PerformDeadReckoning = true;
	DISReceiveComponent->PerformDeadReckoningSmoothing = true;
	DISReceiveComponent->PerformGroundClamping = EGroundClampingMode::None;
}

void ACesiumDISEntityActor::BeginPlay()
{
	Super::BeginPlay();

	if (DISReceiveComponent)
	{
		DISReceiveComponent->OnDeadReckoningUpdate.AddDynamic(this, &ACesiumDISEntityActor::OnDeadReckoningUpdate);
		DISReceiveComponent->OnReceivedEntityStatePDU.AddDynamic(this, &ACesiumDISEntityActor::OnReceivedEntityState);
		DISReceiveComponent->OnReceivedEntityStateUpdatePDU.AddDynamic(this, &ACesiumDISEntityActor::OnReceivedEntityStateUpdate);
	}
}

void ACesiumDISEntityActor::InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode)
{
	EntityID = Pdu.EntityID;
	Marking = Pdu.Marking.TrimStartAndEnd();
	ForceID = Pdu.ForceID;
	VisualProfile = InProfile;
	MovementMode = InMovementMode;

	ApplyVisualProfile();
	UpdateLabel();
	HandleEntityStatePDU(Pdu);
}

void ACesiumDISEntityActor::HandleEntityStatePDU(const FEntityStatePDU& Pdu)
{
	if (!DISReceiveComponent)
	{
		ApplyStateToCesium(Pdu, true);
		return;
	}

	DISReceiveComponent->SpawnedFromNetwork = true;
	DISReceiveComponent->PerformDeadReckoning = MovementMode != ECesiumDISMovementMode::RawPDU;
	DISReceiveComponent->PerformDeadReckoningSmoothing = MovementMode == ECesiumDISMovementMode::DeadReckoningSmoothed;
	DISReceiveComponent->HandleEntityStatePDU(Pdu);

	if (MovementMode == ECesiumDISMovementMode::RawPDU)
	{
		ApplyStateToCesium(Pdu, true);
	}
}

void ACesiumDISEntityActor::HandleEntityStateUpdatePDU(const FEntityStateUpdatePDU& Pdu)
{
	if (DISReceiveComponent)
	{
		DISReceiveComponent->HandleEntityStateUpdatePDU(Pdu);
	}
}

void ACesiumDISEntityActor::OnDeadReckoningUpdate(FEntityStatePDU Pdu)
{
	ApplyStateToCesium(Pdu, false);
}

void ACesiumDISEntityActor::OnReceivedEntityState(FEntityStatePDU Pdu)
{
	if (MovementMode == ECesiumDISMovementMode::RawPDU)
	{
		ApplyStateToCesium(Pdu, true);
	}
}

void ACesiumDISEntityActor::OnReceivedEntityStateUpdate(FEntityStateUpdatePDU Pdu)
{
	if (MovementMode != ECesiumDISMovementMode::RawPDU)
	{
		return;
	}

	FEntityStatePDU Converted;
	Converted = Pdu;
	ApplyStateToCesium(Converted, true);
}

void ACesiumDISEntityActor::ApplyVisualProfile()
{
	if (VisualProfile.StaticMesh && Mesh)
	{
		Mesh->SetStaticMesh(VisualProfile.StaticMesh);
		bUsingFallbackVisual = false;
	}
	else
	{
		bUsingFallbackVisual = true;
	}

	if (Mesh)
	{
		Mesh->SetRelativeScale3D(FVector(VisualProfile.Scale));
	}

	if (Label)
	{
		Label->SetRelativeLocation(VisualProfile.LabelOffset);
	}
}

void ACesiumDISEntityActor::ApplyStateToCesium(const FEntityStatePDU& Pdu, bool bAllowJumpReset)
{
	if (!GlobeAnchor || !FCesiumDISStateConverter::IsValidEntityState(Pdu))
	{
		return;
	}

	if (bHasAppliedState && !bAllowJumpReset && FCesiumDISStateConverter::IsLargeJump(LastAppliedEcef, Pdu.EcefLocation, MaxSingleUpdateMeters))
	{
		return;
	}

	GlobeAnchor->MoveToEarthCenteredEarthFixedPosition(Pdu.EcefLocation);
	GlobeAnchor->SetEastSouthUpRotation(FCesiumDISStateConverter::MakeEastSouthUpRotation(Pdu));
	LastAppliedEcef = Pdu.EcefLocation;
	bHasAppliedState = true;
}

void ACesiumDISEntityActor::UpdateLabel()
{
	if (!Label)
	{
		return;
	}

	const FString EntityName = Marking.IsEmpty()
		? FString::Printf(TEXT("%d:%d:%d"), EntityID.Site, EntityID.Application, EntityID.Entity)
		: Marking;
	Label->SetText(FText::FromString(EntityName));
	Label->SetTextRenderColor(GetForceColor());
}

FColor ACesiumDISEntityActor::GetForceColor() const
{
	if (VisualProfile.bOverrideForceColor)
	{
		return VisualProfile.ForceColorOverride;
	}

	switch (static_cast<uint8>(ForceID))
	{
	case 1:
	case 4:
		return FColor::Green;
	case 2:
	case 5:
		return FColor::Red;
	case 3:
	case 6:
		return FColor::Yellow;
	default:
		return FColor::White;
	}
}
```

- [ ] **Step 3: Build to verify entity actor compiles**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: build succeeds.

## Task 4: Demo Manager And GRILL Receive Wiring

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISDemoManager.h`
- Create: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`

- [ ] **Step 1: Add manager header**

Create `Source/cesium_dis/DIS/CesiumDISDemoManager.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CesiumDISStatusTypes.h"
#include "CesiumDISVisualProfile.h"
#include "PDUMasterInclude.h"
#include "CesiumDISDemoManager.generated.h"

class ACesiumDISEntityActor;
class UPDUProcessor;
class UUDPSubsystem;

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISDemoManager : public AActor
{
	GENERATED_BODY()

public:
	ACesiumDISDemoManager();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	bool StartListening();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	void StopListening();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Demo")
	void ClearEntities();

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Demo")
	FCesiumDISStatusSnapshot GetStatusSnapshot() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Network")
	FString ListenAddress = TEXT("0.0.0.0");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Network", meta = (ClampMin = "1024", ClampMax = "65535"))
	int32 UDPPort = 3001;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Network")
	bool bStartListeningOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|DIS", meta = (ClampMin = "0", ClampMax = "255"))
	int32 ExerciseID = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Entity", meta = (ClampMin = "1.0"))
	float EntityTimeoutSeconds = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Entity")
	TSubclassOf<ACesiumDISEntityActor> EntityActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TArray<FCesiumDISVisualProfile> VisualProfiles;

private:
	UFUNCTION()
	void HandleEntityStatePDU(FEntityStatePDU Pdu);

	UFUNCTION()
	void HandleEntityStateUpdatePDU(FEntityStateUpdatePDU Pdu);

	UFUNCTION()
	void HandleRemoveEntityPDU(FRemoveEntityPDU Pdu);

	ACesiumDISEntityActor* FindOrSpawnEntity(const FEntityStatePDU& Pdu);
	FCesiumDISVisualProfile ResolveVisualProfile(const FEntityStatePDU& Pdu) const;
	void RemoveStaleEntities();
	void SetWarning(const FString& Warning);

	UPROPERTY(Transient)
	TObjectPtr<UPDUProcessor> PduProcessor = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UUDPSubsystem> UdpSubsystem = nullptr;

	UPROPERTY(Transient)
	TMap<FEntityID, TObjectPtr<ACesiumDISEntityActor>> EntityActors;

	TMap<FEntityID, float> LastUpdateTimes;
	int32 ReceiveSocketID = INDEX_NONE;
	float LastPduWorldTime = -1.0f;
	FString LastWarning;
};
```

- [ ] **Step 2: Add manager implementation**

Create `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`:

```cpp
#include "CesiumDISDemoManager.h"

#include "CesiumDISEntityActor.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "PDUProcessor.h"
#include "UDPSubsystem.h"

ACesiumDISDemoManager::ACesiumDISDemoManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ACesiumDISDemoManager::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		UdpSubsystem = GameInstance->GetSubsystem<UUDPSubsystem>();
		PduProcessor = GameInstance->GetSubsystem<UPDUProcessor>();
	}

	if (PduProcessor)
	{
		PduProcessor->OnEntityStatePDUProcessed.AddDynamic(this, &ACesiumDISDemoManager::HandleEntityStatePDU);
		PduProcessor->OnEntityStateUpdatePDUProcessed.AddDynamic(this, &ACesiumDISDemoManager::HandleEntityStateUpdatePDU);
		PduProcessor->OnRemoveEntityPDUProcessed.AddDynamic(this, &ACesiumDISDemoManager::HandleRemoveEntityPDU);
	}

	if (bStartListeningOnBeginPlay)
	{
		StartListening();
	}
}

void ACesiumDISDemoManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopListening();

	if (PduProcessor)
	{
		PduProcessor->OnEntityStatePDUProcessed.RemoveDynamic(this, &ACesiumDISDemoManager::HandleEntityStatePDU);
		PduProcessor->OnEntityStateUpdatePDUProcessed.RemoveDynamic(this, &ACesiumDISDemoManager::HandleEntityStateUpdatePDU);
		PduProcessor->OnRemoveEntityPDUProcessed.RemoveDynamic(this, &ACesiumDISDemoManager::HandleRemoveEntityPDU);
	}

	ClearEntities();
	Super::EndPlay(EndPlayReason);
}

void ACesiumDISDemoManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	RemoveStaleEntities();
}

bool ACesiumDISDemoManager::StartListening()
{
	if (!UdpSubsystem)
	{
		SetWarning(TEXT("GRILL UDP subsystem is unavailable"));
		return false;
	}

	if (ReceiveSocketID != INDEX_NONE)
	{
		return true;
	}

	FReceiveSocketSettings SocketSettings;
	SocketSettings.bAllowLoopback = true;
	SocketSettings.bReceiveDataOnGameThread = true;
	SocketSettings.SocketDescription = TEXT("cesium_dis_demo_receive_socket");

	if (!UdpSubsystem->OpenReceiveSocket(SocketSettings, ReceiveSocketID, ListenAddress, UDPPort))
	{
		SetWarning(FString::Printf(TEXT("Failed to listen on %s:%d"), *ListenAddress, UDPPort));
		ReceiveSocketID = INDEX_NONE;
		return false;
	}

	SetWarning(TEXT(""));
	return true;
}

void ACesiumDISDemoManager::StopListening()
{
	if (UdpSubsystem && ReceiveSocketID != INDEX_NONE)
	{
		UdpSubsystem->CloseReceiveSocket(ReceiveSocketID);
		ReceiveSocketID = INDEX_NONE;
	}
}

void ACesiumDISDemoManager::ClearEntities()
{
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->Destroy();
		}
	}

	EntityActors.Empty();
	LastUpdateTimes.Empty();
}

FCesiumDISStatusSnapshot ACesiumDISDemoManager::GetStatusSnapshot() const
{
	FCesiumDISStatusSnapshot Snapshot;
	Snapshot.bListening = ReceiveSocketID != INDEX_NONE;
	Snapshot.ListenAddress = ListenAddress;
	Snapshot.ListenPort = UDPPort;
	Snapshot.TrackedEntityCount = EntityActors.Num();
	Snapshot.MovementMode = MovementMode;
	Snapshot.LastWarning = LastWarning;

	if (LastPduWorldTime >= 0.0f && GetWorld())
	{
		Snapshot.SecondsSinceLastPdu = GetWorld()->GetTimeSeconds() - LastPduWorldTime;
	}

	return Snapshot;
}

void ACesiumDISDemoManager::HandleEntityStatePDU(FEntityStatePDU Pdu)
{
	if (Pdu.ExerciseID != ExerciseID)
	{
		return;
	}

	ACesiumDISEntityActor* EntityActor = FindOrSpawnEntity(Pdu);
	if (!EntityActor)
	{
		SetWarning(TEXT("Failed to spawn DIS entity"));
		return;
	}

	EntityActor->HandleEntityStatePDU(Pdu);
	LastUpdateTimes.Add(Pdu.EntityID, GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f);
	LastPduWorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : LastPduWorldTime;
}

void ACesiumDISDemoManager::HandleEntityStateUpdatePDU(FEntityStateUpdatePDU Pdu)
{
	if (Pdu.ExerciseID != ExerciseID)
	{
		return;
	}

	if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(Pdu.EntityID))
	{
		EntityActor->HandleEntityStateUpdatePDU(Pdu);
		LastUpdateTimes.Add(Pdu.EntityID, GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f);
		LastPduWorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : LastPduWorldTime;
	}
}

void ACesiumDISDemoManager::HandleRemoveEntityPDU(FRemoveEntityPDU Pdu)
{
	const FEntityID Key = Pdu.ReceivingEntityID;
	if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(Key))
	{
		EntityActor->Destroy();
	}
	EntityActors.Remove(Key);
	LastUpdateTimes.Remove(Key);
}

ACesiumDISEntityActor* ACesiumDISDemoManager::FindOrSpawnEntity(const FEntityStatePDU& Pdu)
{
	if (ACesiumDISEntityActor* Existing = EntityActors.FindRef(Pdu.EntityID))
	{
		return Existing;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const TSubclassOf<ACesiumDISEntityActor> SpawnClass = EntityActorClass.Get()
		? EntityActorClass
		: ACesiumDISEntityActor::StaticClass();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ACesiumDISEntityActor* NewActor = World->SpawnActor<ACesiumDISEntityActor>(SpawnClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (!NewActor)
	{
		return nullptr;
	}

	NewActor->InitializeFromEntityState(Pdu, ResolveVisualProfile(Pdu), MovementMode);
	EntityActors.Add(Pdu.EntityID, NewActor);
	return NewActor;
}

FCesiumDISVisualProfile ACesiumDISDemoManager::ResolveVisualProfile(const FEntityStatePDU& Pdu) const
{
	for (const FCesiumDISVisualProfile& Profile : VisualProfiles)
	{
		if (Profile.Matches(Pdu))
		{
			return Profile;
		}
	}

	FCesiumDISVisualProfile DefaultProfile;
	DefaultProfile.Marking = TEXT("*");
	DefaultProfile.Scale = 1.0f;
	DefaultProfile.LabelOffset = FVector(0.0, 0.0, 220.0);
	return DefaultProfile;
}

void ACesiumDISDemoManager::RemoveStaleEntities()
{
	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	TArray<FEntityID> StaleKeys;
	for (const TPair<FEntityID, float>& Pair : LastUpdateTimes)
	{
		if (Now - Pair.Value > EntityTimeoutSeconds)
		{
			StaleKeys.Add(Pair.Key);
		}
	}

	for (const FEntityID& Key : StaleKeys)
	{
		if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(Key))
		{
			EntityActor->Destroy();
		}
		EntityActors.Remove(Key);
		LastUpdateTimes.Remove(Key);
	}
}

void ACesiumDISDemoManager::SetWarning(const FString& Warning)
{
	LastWarning = Warning;
	if (!Warning.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("CesiumDISDemoManager: %s"), *Warning);
	}
}
```

- [ ] **Step 3: Build to verify manager compiles**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: build succeeds. If `FRemoveEntityPDU` uses a field name other than `ReceivingEntityID` in this plugin version, inspect `GRILL_RemoveEntityPDU.h`, update `HandleRemoveEntityPDU` to use the actual entity ID field, and rebuild.

## Task 5: Status Widget Bridge

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISStatusWidget.h`
- Create: `Source/cesium_dis/DIS/CesiumDISStatusWidget.cpp`

- [ ] **Step 1: Add widget header**

Create `Source/cesium_dis/DIS/CesiumDISStatusWidget.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CesiumDISStatusTypes.h"
#include "CesiumDISStatusWidget.generated.h"

class ACesiumDISDemoManager;

UCLASS(BlueprintType)
class CESIUM_DIS_API UCesiumDISStatusWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Status")
	void SetDemoManager(ACesiumDISDemoManager* InManager);

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Status")
	FCesiumDISStatusSnapshot GetStatusSnapshot() const;

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Status")
	bool RestartListening();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Status")
	void StopListening();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Status")
	void ClearEntities();

private:
	UPROPERTY(Transient)
	TObjectPtr<ACesiumDISDemoManager> DemoManager;
};
```

- [ ] **Step 2: Add widget implementation**

Create `Source/cesium_dis/DIS/CesiumDISStatusWidget.cpp`:

```cpp
#include "CesiumDISStatusWidget.h"

#include "CesiumDISDemoManager.h"

void UCesiumDISStatusWidget::SetDemoManager(ACesiumDISDemoManager* InManager)
{
	DemoManager = InManager;
}

FCesiumDISStatusSnapshot UCesiumDISStatusWidget::GetStatusSnapshot() const
{
	return DemoManager ? DemoManager->GetStatusSnapshot() : FCesiumDISStatusSnapshot();
}

bool UCesiumDISStatusWidget::RestartListening()
{
	if (!DemoManager)
	{
		return false;
	}

	DemoManager->StopListening();
	return DemoManager->StartListening();
}

void UCesiumDISStatusWidget::StopListening()
{
	if (DemoManager)
	{
		DemoManager->StopListening();
	}
}

void UCesiumDISStatusWidget::ClearEntities()
{
	if (DemoManager)
	{
		DemoManager->ClearEntities();
	}
}
```

- [ ] **Step 3: Build to verify widget bridge compiles**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: build succeeds.

## Task 5B: Startup DIS Options Panel

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISStatusTypes.h`

- [ ] **Step 1: Change startup behavior**

Set `bStartListeningOnBeginPlay` default to `false`. Add a separate `bShowOptionsPanelOnBeginPlay = true` property. BeginPlay should show the options panel first and only call `StartListening()` after the user activates `Start Capture`.

- [ ] **Step 2: Add configurable runtime fields to the panel**

The panel must expose editable values for:

```text
Receive IP: 0.0.0.0
Receive Port: 3001
Exercise ID: 1
Movement Mode: RawPDU / DeadReckoning / DeadReckoningSmoothed
Entity Timeout Seconds: 30.0
Show Status Overlay: true
```

- [ ] **Step 3: Add panel actions**

The panel must expose buttons or equivalent controls for:

```text
Start Capture
Stop Capture
Restart Capture
Clear Entities
Show/Hide Options
```

- [ ] **Step 4: Verify startup gating**

Run PIE and confirm:

```text
The DIS Options panel appears before UDP capture starts.
No receive socket is open before Start Capture.
Clicking Start Capture starts listening on the configured receive port.
The compact status overlay shows Listening, port, entity count, and last PDU age.
```

- [ ] **Step 5: Build after panel changes**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: build succeeds.

## Task 6: Manual Demo Verification

**Files:**
- Use: `tools/dis_flight_simulator.py`
- Use: `Content/Main.umap` or `Content/NewMap.umap`
- Use: `Source/cesium_dis/DIS/CesiumDISDemoManager.*`
- Use: `Source/cesium_dis/DIS/CesiumDISEntityActor.*`

- [ ] **Step 1: Place manager in a test level**

Open the project in Unreal Editor and place `ACesiumDISDemoManager` into `Main.umap` or a duplicate test map. Configure these properties in Details:

```text
ListenAddress = 0.0.0.0
UDPPort = 3001
bStartListeningOnBeginPlay = true
ExerciseID = 1
MovementMode = DeadReckoningSmoothed
EntityTimeoutSeconds = 30.0
```

Expected: level starts without socket warnings in the output log.

- [ ] **Step 2: Run the simulator at 20Hz**

Run in PowerShell from the project root:

```powershell
python .\tools\dis_flight_simulator.py --host 127.0.0.1 --port 3001 --rate 20 --marking F22 --entity 1 --speed 200
```

Expected: simulator prints one progress line per second and sends 144-byte Entity State PDUs.

- [ ] **Step 3: Verify Unreal behavior**

In Play mode, verify:

```text
One F22/default entity appears on the Cesium globe.
The label shows F22 or 1:1:1 if marking is empty.
Movement is continuous between simulator updates.
The entity disappears after EntityTimeoutSeconds if the simulator stops.
No recurring per-frame warnings appear in Output Log.
```

- [ ] **Step 4: Verify low-rate dead reckoning**

Stop the simulator and run:

```powershell
python .\tools\dis_flight_simulator.py --host 127.0.0.1 --port 3001 --rate 1 --marking F22 --entity 2 --speed 200
```

Expected: entity `1:1:2` still moves between packets using GRILL dead reckoning. Motion can be less precise than 20Hz but should not freeze for a full second between packets.

- [ ] **Step 5: Verify multi-entity handling**

Run a second simulator with another entity ID:

```powershell
python .\tools\dis_flight_simulator.py --host 127.0.0.1 --port 3001 --rate 5 --marking UNKNOWN --entity 3 --speed 150
```

Expected: a second entity appears using fallback visual profile and a label of `UNKNOWN`.

## Task 7: Cleanup Existing DIS Classes

**Files:**
- Modify: `Source/cesium_dis/DIS/DISVisualizationManager.h`
- Modify: `Source/cesium_dis/DIS/DISVisualizationManager.cpp`
- Modify: `Source/cesium_dis/DIS/DISSmoothEntityActor.h`
- Modify: `Source/cesium_dis/DIS/DISSmoothEntityActor.cpp`

- [ ] **Step 1: Decide whether legacy classes are still referenced**

Run:

```powershell
rg "DISVisualizationManager|DISSmoothEntityActor" "D:\script\UnrealProject\cesium_dis_open\Source" "D:\script\UnrealProject\cesium_dis_open\Config"
```

Expected: references are limited to their own files and generated intermediates are excluded because the command only searches `Source` and `Config`.

- [ ] **Step 2: Add deprecation comments without removing code**

At the top of `DISVisualizationManager.h`, below `#pragma once`, add:

```cpp
// Legacy prototype retained for existing maps. Prefer ACesiumDISDemoManager for new DIS/Cesium demos.
```

At the top of `DISSmoothEntityActor.h`, below `#pragma once`, add:

```cpp
// Legacy prototype retained for existing maps. Prefer ACesiumDISEntityActor for GRILL-led dead reckoning and Cesium visualization.
```

- [ ] **Step 3: Build after cleanup**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: build succeeds.

## Plan Self-Review

- Spec coverage: Tasks cover module dependencies, GRILL reuse, Cesium entity actor, demo manager, status UI bridge, movement modes, validation, manual simulator verification, and legacy cleanup. Full equipment-library migration and full runtime editor UI remain out of scope as specified.
- Placeholder scan: No incomplete implementation placeholders are intentionally present.
- Type consistency: `ECesiumDISMovementMode`, `FCesiumDISVisualProfile`, `FCesiumDISStatusSnapshot`, `FCesiumDISStateConverter`, `ACesiumDISEntityActor`, `ACesiumDISDemoManager`, and `UCesiumDISStatusWidget` use consistent names across tasks.
- Git note: Current workspace is not a git repository, so commit steps are replaced by no-git status recording.
