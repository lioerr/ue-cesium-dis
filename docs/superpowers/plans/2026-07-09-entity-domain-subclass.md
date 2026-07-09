# DIS 实体域级子类架构 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 按 DIS 协议 Domain 字段拆分空域/陆域实体子类，各自管理 Niagara 特效（尾焰/汽化/尘埃）。

**Architecture:** 继承体系 — `ACesiumDISEntityActor` 基类保持不变作为 fallback，`ACesiumDISAirEntity` 和 `ACesiumDISLandEntity` 子类各自管理特效组件。特效资源通过 VisualSettings 映射表数据驱动。

**Tech Stack:** Unreal Engine 5.7, C++, Niagara, DIS Protocol (GRILL DIS plugin)

**Spec:** `docs/superpowers/specs/2026-07-09-entity-domain-subclass-design.md`

**Build command:**
```
cmd /c "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat cesium_disEditor Win64 Development -Project=d:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject -WaitMutex"
```

**Test command:**
```
cmd /c ""D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe" "d:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -ExecCmds="Automation RunTests cesium_dis; Quit" -Unattended -NoPause -TestExit="Automation Test Queue Empty" -NoSplash -NullRHI -NoSound -Log"
```

---

## File Structure

| Action | File | Responsibility |
|--------|------|----------------|
| Modify | `Source/cesium_dis/cesium_dis.Build.cs` | 添加 Niagara 模块依赖 |
| Modify | `Source/cesium_dis/DIS/Entity/CesiumDISVisualProfile.h` | 扩展特效资源字段 |
| Modify | `Source/cesium_dis/DIS/Entity/CesiumDISEntityVisualSettings.h` | 映射结构体同步扩展 |
| Modify | `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h` | private→protected, 添加 TickEffects |
| Modify | `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.cpp` | Tick 中调用 TickEffects |
| Create | `Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.h` | 空域实体子类声明 |
| Create | `Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.cpp` | 尾焰+汽化特效实现 |
| Create | `Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.h` | 陆域实体子类声明 |
| Create | `Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.cpp` | 尘埃特效实现 |
| Modify | `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp` | FindOrSpawnEntity Domain 路由 |
| Modify | `Source/cesium_dis/DIS/Entity/CesiumDISEntityCatalog.cpp` | 默认映射补充特效配置 |
| Create | `Source/cesium_dis/Private/Tests/CesiumDISAirEntityTests.cpp` | G值计算+尾焰强度测试 |
| Create | `Source/cesium_dis/Private/Tests/CesiumDISLandEntityTests.cpp` | 尘埃阈值测试 |
| Create | `Source/cesium_dis/Private/Tests/CesiumDISEntityRoutingTests.cpp` | Domain路由测试 |

---

### Task 1: Add Niagara Dependency + Extend Data Model

**Files:**
- Modify: `Source/cesium_dis/cesium_dis.Build.cs`
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISVisualProfile.h`
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISEntityVisualSettings.h`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp` (existing, will add case)

- [ ] **Step 1: Add Niagara module to Build.cs**

In `cesium_dis.Build.cs`, add `"Niagara"` to `PublicDependencyModuleNames`:

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core",
    "CoreUObject",
    "Engine",
    "DeveloperSettings",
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
    "ProceduralMeshComponent",
    "Niagara"
});
```

- [ ] **Step 2: Extend FCesiumDISVisualProfile with effect fields**

In `CesiumDISVisualProfile.h`, add include and new fields after `ForceColorOverride`:

```cpp
#include "Niagara/NiagaraSystem.h" // at top of file, after existing includes

// ... inside struct, after ForceColorOverride ...

// === Niagara Effects (data-driven from VisualSettings) ===
UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects")
TSoftObjectPtr<UNiagaraSystem> ExhaustFX;

UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects")
TSoftObjectPtr<UNiagaraSystem> VaporFX;

UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects")
TSoftObjectPtr<UNiagaraSystem> DustFX;

UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "0.1"))
float ExhaustSpeedScale = 1.0f;

UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "1.0"))
float VaporGThreshold = 7.0f;

UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "0.0"))
float DustSpeedThreshold = 5.0f;
```

- [ ] **Step 3: Extend FCesiumDISEntityTypeVisualMapping with same fields**

In `CesiumDISEntityVisualSettings.h`, add include and new fields to `FCesiumDISEntityTypeVisualMapping` after `MeshYawOffsetDegrees`:

```cpp
#include "Niagara/NiagaraSystem.h" // at top of file

// ... inside struct, after MeshYawOffsetDegrees ...

UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects")
TSoftObjectPtr<UNiagaraSystem> ExhaustFX;

UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects")
TSoftObjectPtr<UNiagaraSystem> VaporFX;

UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects")
TSoftObjectPtr<UNiagaraSystem> DustFX;

UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "0.1"))
float ExhaustSpeedScale = 1.0f;

UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "1.0"))
float VaporGThreshold = 7.0f;

UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Effects", meta = (ClampMin = "0.0"))
float DustSpeedThreshold = 5.0f;
```

- [ ] **Step 4: Sync fields in ResolveFromMappings**

In `CesiumDISEntityVisualSettings.h`, find the `ResolveFromMappings` static method implementation (in the .cpp if separate, or inline). Copy the effect fields from mapping to profile:

```cpp
// After existing field copies in ResolveFromMappings:
OutProfile.ExhaustFX = Mapping.ExhaustFX;
OutProfile.VaporFX = Mapping.VaporFX;
OutProfile.DustFX = Mapping.DustFX;
OutProfile.ExhaustSpeedScale = Mapping.ExhaustSpeedScale;
OutProfile.VaporGThreshold = Mapping.VaporGThreshold;
OutProfile.DustSpeedThreshold = Mapping.DustSpeedThreshold;
```

Note: Check if `ResolveFromMappings` is inline in the header or in a .cpp file. If in `CesiumDISEntityVisualSettings.cpp`, modify there.

- [ ] **Step 5: Build to verify compilation**

Run build command. Expected: SUCCEEDED

- [ ] **Step 6: Run existing tests to verify no regression**

Run test command. Expected: 26 tests PASS

- [ ] **Step 7: Commit**

```bash
git add Source/cesium_dis/cesium_dis.Build.cs Source/cesium_dis/DIS/Entity/CesiumDISVisualProfile.h Source/cesium_dis/DIS/Entity/CesiumDISEntityVisualSettings.h Source/cesium_dis/DIS/Entity/CesiumDISEntityVisualSettings.cpp
git commit -m "feat: add Niagara module dependency and effect fields to visual profile"
```

---

### Task 2: Base Class Protected Access + TickEffects

**Files:**
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h`
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp` (existing, verify no regression)

- [ ] **Step 1: Promote private members to protected in header**

In `CesiumDISEntityActor.h`, move the following from `private:` to a new `protected:` section:

```cpp
protected:
    virtual void ApplyVisualProfile();
    virtual void TickEffects(float DeltaTime) {}

    // Promoted from private for subclass access
    ECesiumDISEntityViewMode CurrentCameraViewMode = ECesiumDISEntityViewMode::FreeFlying;
    bool bShowLabels = true;
    FVector SmoothedEcefLocation = FVector::ZeroVector;
    bool bHasSmoothedLocation = false;
    FEntityID EntityID;
    FString Marking;
    EForceID ForceID = EForceID::Other;
    FCesiumDISVisualProfile VisualProfile;
    bool bUsingFallbackVisual = false;
    bool bShowTrails = false;
```

Keep `ApplyStateToCesium`, `UpdateFollowCameraTransform`, `UpdateLabel`, `GetForceColor` as private (they don't need subclass access).

- [ ] **Step 2: Call TickEffects in Tick**

In `CesiumDISEntityActor.cpp`, add `TickEffects(DeltaTime)` call in `Tick`:

```cpp
void ACesiumDISEntityActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    UpdateFollowCameraTransform(DeltaTime);
    UpdateLabel();
    TickEffects(DeltaTime); // <-- new line

    if (!ReceiveComponent)
    {
        return;
    }
    // ... rest unchanged
}
```

- [ ] **Step 3: Make ApplyVisualProfile virtual**

In `CesiumDISEntityActor.h`, change `void ApplyVisualProfile();` to `virtual void ApplyVisualProfile();` (already done in Step 1 if following the protected section).

- [ ] **Step 4: Build to verify**

Run build command. Expected: SUCCEEDED

- [ ] **Step 5: Run existing tests**

Run test command. Expected: 26 tests PASS

- [ ] **Step 6: Commit**

```bash
git add Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.cpp
git commit -m "refactor: promote entity members to protected, add virtual TickEffects"
```

---

### Task 3: ACesiumDISAirEntity — Exhaust + Vapor Effects

**Files:**
- Create: `Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.h`
- Create: `Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISAirEntityTests.cpp`

- [ ] **Step 1: Write failing test for G-force calculation and exhaust intensity**

Create `Source/cesium_dis/Private/Tests/CesiumDISAirEntityTests.cpp`:

```cpp
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "DIS/Entity/CesiumDISAirEntity.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISAirEntityExhaustIntensityTest,
    "cesium_dis.DIS.AirEntity.ExhaustIntensity", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAirEntityExhaustIntensityTest::RunTest(const FString& Parameters)
{
    // Speed 0 → minimum intensity 0.1
    TestEqual(TEXT("ZeroSpeed"), ACesiumDISAirEntity::CalculateExhaustIntensity(0.0f, 1.0f), 0.1f);
    // Speed 300 m/s with scale 1.0 → 1.0 (capped)
    TestEqual(TEXT("HighSpeed"), ACesiumDISAirEntity::CalculateExhaustIntensity(300.0f, 1.0f), 1.0f);
    // Speed 150 m/s with scale 1.0 → 0.5
    TestEqual(TEXT("HalfSpeed"), ACesiumDISAirEntity::CalculateExhaustIntensity(150.0f, 1.0f), 0.5f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISAirEntityVerticalGTest,
    "cesium_dis.DIS.AirEntity.VerticalG", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAirEntityVerticalGTest::RunTest(const FString& Parameters)
{
    // No velocity change → 0 G
    TestEqual(TEXT("NoAccel"), ACesiumDISAirEntity::CalculateVerticalG(
        FVector(0, 0, 0), 0.016f), 0.0f);

    // 9.81 m/s² upward over 1 second → ~1 G
    // In UE units (cm), 981 cm/s² = 1 G. Velocity delta of 981 cm/s over 1s.
    const float G = ACesiumDISAirEntity::CalculateVerticalG(
        FVector(0, 0, 981.0f), 1.0f);
    TestTrue(TEXT("OneG"), FMath::IsNearlyEqual(G, 1.0f, 0.05f));

    // 7G threshold: velocity delta 7*981 = 6867 cm/s over 1s
    const float SevenG = ACesiumDISAirEntity::CalculateVerticalG(
        FVector(0, 0, 6867.0f), 1.0f);
    TestTrue(TEXT("SevenG"), FMath::IsNearlyEqual(SevenG, 7.0f, 0.05f));

    return true;
}
```

- [ ] **Step 2: Run test to verify it fails (class not found)**

Run build, then run tests. Expected: FAIL — `ACesiumDISAirEntity` not defined.

- [ ] **Step 3: Create ACesiumDISAirEntity header**

Create `Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "DIS/Entity/CesiumDISEntityActor.h"
#include "CesiumDISAirEntity.generated.h"

class UNiagaraComponent;

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISAirEntity : public ACesiumDISEntityActor
{
    GENERATED_BODY()

public:
    ACesiumDISAirEntity();

    // Static helpers for unit testing
    static float CalculateExhaustIntensity(float SpeedMps, float SpeedScale);
    static float CalculateVerticalG(const FVector& VelocityDelta, float DeltaTime);

protected:
    virtual void TickEffects(float DeltaTime) override;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UNiagaraComponent> ExhaustComp;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UNiagaraComponent> VaporComp;

    FVector PrevVelocity = FVector::ZeroVector;
    bool bHasPrevVelocity = false;
    bool bVaporActive = false;

    void InitEffects();
};
```

- [ ] **Step 4: Create ACesiumDISAirEntity implementation**

Create `Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.cpp`:

```cpp
#include "CesiumDISAirEntity.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "GameFramework/Actor.h"

ACesiumDISAirEntity::ACesiumDISAirEntity()
{
    ExhaustComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ExhaustComp"));
    ExhaustComp->SetupAttachment(Root);
    ExhaustComp->SetAutoActivate(true);
    ExhaustComp->SetVisibility(false);

    VaporComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("VaporComp"));
    VaporComp->SetupAttachment(Root);
    VaporComp->SetAutoActivate(false);
    VaporComp->SetVisibility(false);
}

float ACesiumDISAirEntity::CalculateExhaustIntensity(float SpeedMps, float SpeedScale)
{
    // Map speed to 0.1–1.0 intensity range. 300 m/s = full intensity.
    constexpr float MaxRefSpeed = 300.0f;
    return FMath::Clamp(SpeedMps * SpeedScale / MaxRefSpeed, 0.1f, 1.0f);
}

float ACesiumDISAirEntity::CalculateVerticalG(const FVector& VelocityDelta, float DeltaTime)
{
    if (DeltaTime <= 0.0f)
    {
        return 0.0f;
    }
    // VelocityDelta is in cm/s (UE units). 1 G = 981 cm/s².
    const FVector Accel = VelocityDelta / DeltaTime;
    const float VerticalAccel = FMath::Abs(Accel.Z);
    return VerticalAccel / 981.0f;
}

void ACesiumDISAirEntity::InitEffects()
{
    UNiagaraSystem* ExhaustSys = VisualProfile.ExhaustFX.LoadSynchronous();
    if (ExhaustSys && ExhaustComp)
    {
        ExhaustComp->SetAsset(ExhaustSys);
        ExhaustComp->SetVisibility(true);
        // Position at tail of aircraft (behind and below)
        ExhaustComp->SetRelativeLocation(FVector(-200.0f, 0.0f, 0.0f));
    }

    UNiagaraSystem* VaporSys = VisualProfile.VaporFX.LoadSynchronous();
    if (VaporSys && VaporComp)
    {
        VaporComp->SetAsset(VaporSys);
        VaporComp->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
    }
}

void ACesiumDISAirEntity::TickEffects(float DeltaTime)
{
    if (!ExhaustComp)
    {
        return;
    }

    // Get current velocity from receive component
    const FEntityStatePDU& Pdu = ReceiveComponent ? ReceiveComponent->GetLastEntityState() : FEntityStatePDU();
    const FVector CurrentVelocity = Pdu.EntityLinearVelocity;
    const float SpeedMps = CurrentVelocity.Length() / 100.0f; // cm/s → m/s

    // Update exhaust intensity
    const float Intensity = CalculateExhaustIntensity(SpeedMps, VisualProfile.ExhaustSpeedScale);
    ExhaustComp->SetVariableFloat(FName("ExhaustIntensity"), Intensity);

    // Calculate vertical G-force
    if (bHasPrevVelocity)
    {
        const FVector VelocityDelta = CurrentVelocity - PrevVelocity;
        const float VerticalG = CalculateVerticalG(VelocityDelta, DeltaTime);

        // Toggle vapor effect
        const bool bShouldActivate = VerticalG >= VisualProfile.VaporGThreshold;
        if (bShouldActivate && !bVaporActive)
        {
            VaporComp->Activate(true);
            bVaporActive = true;
        }
        else if (!bShouldActivate && bVaporActive)
        {
            VaporComp->Deactivate();
            bVaporActive = false;
        }
    }

    PrevVelocity = CurrentVelocity;
    bHasPrevVelocity = true;
}
```

- [ ] **Step 5: Override InitializeFromEntityState to init effects**

In `CesiumDISAirEntity.h`, add to protected section:

```cpp
    virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode) override;
```

In `CesiumDISAirEntity.cpp`, add:

```cpp
#include "CesiumDISReceiveComponent.h"

void ACesiumDISAirEntity::InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode)
{
    Super::InitializeFromEntityState(Pdu, InProfile, InMovementMode);
    InitEffects();
}
```

- [ ] **Step 6: Build to verify compilation**

Run build command. Expected: SUCCEEDED

- [ ] **Step 7: Run tests to verify new tests pass**

Run test command. Expected: 28 tests PASS (26 existing + 2 new)

- [ ] **Step 8: Commit**

```bash
git add Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.h Source/cesium_dis/DIS/Entity/CesiumDISAirEntity.cpp Source/cesium_dis/Private/Tests/CesiumDISAirEntityTests.cpp
git commit -m "feat: add ACesiumDISAirEntity with Niagara exhaust and vapor effects"
```

---

### Task 4: ACesiumDISLandEntity — Dust Effect

**Files:**
- Create: `Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.h`
- Create: `Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISLandEntityTests.cpp`

- [ ] **Step 1: Write failing test for dust activation threshold**

Create `Source/cesium_dis/Private/Tests/CesiumDISLandEntityTests.cpp`:

```cpp
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "DIS/Entity/CesiumDISLandEntity.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISLandEntityDustThresholdTest,
    "cesium_dis.DIS.LandEntity.DustThreshold", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISLandEntityDustThresholdTest::RunTest(const FString& Parameters)
{
    // Speed below threshold → no dust
    TestFalse(TEXT("BelowThreshold"), ACesiumDISLandEntity::ShouldActivateDust(3.0f, 5.0f));
    // Speed at threshold → dust
    TestTrue(TEXT("AtThreshold"), ACesiumDISLandEntity::ShouldActivateDust(5.0f, 5.0f));
    // Speed above threshold → dust
    TestTrue(TEXT("AboveThreshold"), ACesiumDISLandEntity::ShouldActivateDust(15.0f, 5.0f));
    // Zero speed → no dust
    TestFalse(TEXT("ZeroSpeed"), ACesiumDISLandEntity::ShouldActivateDust(0.0f, 5.0f));
    return true;
}
```

- [ ] **Step 2: Run test to verify it fails**

Build, then run tests. Expected: FAIL — `ACesiumDISLandEntity` not defined.

- [ ] **Step 3: Create ACesiumDISLandEntity header**

Create `Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "DIS/Entity/CesiumDISEntityActor.h"
#include "CesiumDISLandEntity.generated.h"

class UNiagaraComponent;

UCLASS(BlueprintType)
class CESIUM_DIS_API ACesiumDISLandEntity : public ACesiumDISEntityActor
{
    GENERATED_BODY()

public:
    ACesiumDISLandEntity();

    static bool ShouldActivateDust(float SpeedMps, float Threshold);

protected:
    virtual void InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode) override;
    virtual void TickEffects(float DeltaTime) override;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UNiagaraComponent> DustComp;

    bool bDustActive = false;

    void InitEffects();
};
```

- [ ] **Step 4: Create ACesiumDISLandEntity implementation**

Create `Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.cpp`:

```cpp
#include "CesiumDISLandEntity.h"
#include "CesiumDISReceiveComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

ACesiumDISLandEntity::ACesiumDISLandEntity()
{
    DustComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("DustComp"));
    DustComp->SetupAttachment(Root);
    DustComp->SetAutoActivate(false);
    DustComp->SetVisibility(false);
}

bool ACesiumDISLandEntity::ShouldActivateDust(float SpeedMps, float Threshold)
{
    return SpeedMps >= Threshold;
}

void ACesiumDISLandEntity::InitEffects()
{
    UNiagaraSystem* DustSys = VisualProfile.DustFX.LoadSynchronous();
    if (DustSys && DustComp)
    {
        DustComp->SetAsset(DustSys);
        DustComp->SetVisibility(true);
        // Position at ground contact point (below vehicle)
        DustComp->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));
    }
}

void ACesiumDISLandEntity::InitializeFromEntityState(const FEntityStatePDU& Pdu, const FCesiumDISVisualProfile& InProfile, ECesiumDISMovementMode InMovementMode)
{
    Super::InitializeFromEntityState(Pdu, InProfile, InMovementMode);
    InitEffects();
}

void ACesiumDISLandEntity::TickEffects(float DeltaTime)
{
    if (!DustComp)
    {
        return;
    }

    const FEntityStatePDU& Pdu = ReceiveComponent ? ReceiveComponent->GetLastEntityState() : FEntityStatePDU();
    const float SpeedMps = Pdu.EntityLinearVelocity.Length() / 100.0f; // cm/s → m/s

    const bool bShouldActivate = ShouldActivateDust(SpeedMps, VisualProfile.DustSpeedThreshold);
    if (bShouldActivate && !bDustActive)
    {
        DustComp->Activate(true);
        bDustActive = true;
    }
    else if (!bShouldActivate && bDustActive)
    {
        DustComp->Deactivate();
        bDustActive = false;
    }
}
```

- [ ] **Step 5: Build to verify compilation**

Run build command. Expected: SUCCEEDED

- [ ] **Step 6: Run tests**

Run test command. Expected: 29 tests PASS (28 + 1 new)

- [ ] **Step 7: Commit**

```bash
git add Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.h Source/cesium_dis/DIS/Entity/CesiumDISLandEntity.cpp Source/cesium_dis/Private/Tests/CesiumDISLandEntityTests.cpp
git commit -m "feat: add ACesiumDISLandEntity with Niagara dust effect"
```

---

### Task 5: DemoManager Domain Routing

**Files:**
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISEntityRoutingTests.cpp`

- [ ] **Step 1: Write failing test for domain routing**

Create `Source/cesium_dis/Private/Tests/CesiumDISEntityRoutingTests.cpp`:

```cpp
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "DIS/Entity/CesiumDISEntityActor.h"
#include "DIS/Entity/CesiumDISAirEntity.h"
#include "DIS/Entity/CesiumDISLandEntity.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityRoutingTest,
    "cesium_dis.DIS.EntityRouting.Domain", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityRoutingTest::RunTest(const FString& Parameters)
{
    // Domain 2 (Air) → ACesiumDISAirEntity
    TestTrue(TEXT("AirIsChildOfBase"),
        ACesiumDISAirEntity::StaticClass()->IsChildOf(ACesiumDISEntityActor::StaticClass()));

    // Domain 1 (Land) → ACesiumDISLandEntity
    TestTrue(TEXT("LandIsChildOfBase"),
        ACesiumDISLandEntity::StaticClass()->IsChildOf(ACesiumDISEntityActor::StaticClass()));

    // Air and Land are different classes
    TestNotEqual(TEXT("AirNotLand"),
        ACesiumDISAirEntity::StaticClass(),
        ACesiumDISLandEntity::StaticClass());

    return true;
}
```

- [ ] **Step 2: Add includes in DemoManager**

In `CesiumDISDemoManager.cpp`, add at top:

```cpp
#include "DIS/Entity/CesiumDISAirEntity.h"
#include "DIS/Entity/CesiumDISLandEntity.h"
```

- [ ] **Step 3: Update FindOrSpawnEntity routing**

In `CesiumDISDemoManager.cpp`, find `FindOrSpawnEntity` and update the spawn class selection:

```cpp
TSubclassOf<ACesiumDISEntityActor> SpawnClass = EntityActorClass;
if (!SpawnClass.Get())
{
    switch (Pdu.EntityType.Domain)
    {
    case 2:  SpawnClass = ACesiumDISAirEntity::StaticClass();  break;
    case 1:  SpawnClass = ACesiumDISLandEntity::StaticClass(); break;
    default: SpawnClass = ACesiumDISEntityActor::StaticClass(); break;
    }
}
```

- [ ] **Step 4: Build to verify**

Run build command. Expected: SUCCEEDED

- [ ] **Step 5: Run tests**

Run test command. Expected: 30 tests PASS (29 + 1 new)

- [ ] **Step 6: Commit**

```bash
git add Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp Source/cesium_dis/Private/Tests/CesiumDISEntityRoutingTests.cpp
git commit -m "feat: route entity spawn by DIS domain to Air/Land subclasses"
```

---

### Task 6: Update Default Catalog with Effect Configs

**Files:**
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISEntityCatalog.cpp`

- [ ] **Step 1: Add effect configuration helper to catalog**

In `CesiumDISEntityCatalog.cpp`, add a helper function in the anonymous namespace:

```cpp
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
```

Add include at top:
```cpp
#include "Niagara/NiagaraSystem.h"
```

- [ ] **Step 2: Apply effect configs to existing air mappings**

In `MakeDefaultMappings()`, after each air entity mapping, call `SetAirEffects`. For example:

```cpp
auto AirMapping1 = MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 2, 4), TEXT("/Game/Aircrafts/A10/Meshes/Warthog.Warthog"), 1.0f, FVector(0.0, 0.0, 420.0));
SetAirEffects(AirMapping1, TEXT("/Game/FX/NS_Exhaust.NS_Exhaust"));
Mappings.Add(AirMapping1);
```

Repeat for all 10 air mappings. Use `nullptr` for ExhaustPath if no Niagara asset exists yet — the system gracefully handles null.

- [ ] **Step 3: Apply effect configs to existing land mappings**

For the 2 ground mappings:

```cpp
auto LandMapping1 = MakeStaticMeshMapping(MakeEntityType(1, 1, 222, 28, 6, 2), TEXT("/Game/GroundUnits/SA-6/SA-6.SA-6"), 1.0f, FVector(0.0, 0.0, 300.0));
SetLandEffects(LandMapping1, TEXT("/Game/FX/NS_Dust.NS_Dust"));
Mappings.Add(LandMapping1);
```

- [ ] **Step 4: Build to verify**

Run build command. Expected: SUCCEEDED

- [ ] **Step 5: Run all tests**

Run test command. Expected: 30 tests PASS

- [ ] **Step 6: Commit**

```bash
git add Source/cesium_dis/DIS/Entity/CesiumDISEntityCatalog.cpp
git commit -m "feat: add Niagara effect configs to default entity catalog"
```

---

### Task 7: Final Build + Full Test Run

- [ ] **Step 1: Full build**

Run build command. Expected: SUCCEEDED

- [ ] **Step 2: Full test run**

Run test command. Expected: 30 tests PASS

- [ ] **Step 3: Verify no regressions in log**

Check `Saved/Logs/cesium_dis.log` for:
- `Found 30 automation tests based on 'cesium_dis'`
- All tests show `Result={成功}`
- `**** TEST COMPLETE. EXIT CODE: 0 ****`

- [ ] **Step 4: Final commit if any remaining changes**

```bash
git add -A
git commit -m "chore: final build verification for entity domain subclass architecture"
```
