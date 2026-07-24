# Distant Entity Icons Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Far from camera, hide 3D meshes and show per-type screen-space icons; near or Focus show meshes. Labels stay independent. Threshold and toggle are runtime-configurable.

**Architecture:** Extend `FCesiumDISVisualizationSettings` + `FCesiumDISVisualProfile`; add `UCesiumDISEntityIconWidget` + `IconWidgetComponent` on `ACesiumDISEntityActor`; distance-driven visibility in `UpdateDistantVisuals()` with hysteresis; Options panel wires settings through DemoManager.

**Tech Stack:** UE 5.7 C++, Slate/UMG (`UUserWidget`/`UImage`), `UWidgetComponent` Screen space, `UCesiumDISSettings` (Config=Game).

---

## File map

| File | Role |
|------|------|
| `Source/cesium_dis/DIS/Core/CesiumDISSettings.h` | `bShowIcons`, threshold, default icon |
| `Source/cesium_dis/DIS/Entity/CesiumDISVisualProfile.h` | per-type `EntityIcon` |
| `Source/cesium_dis/DIS/Entity/CesiumDISEntityIconWidget.h/.cpp` | Screen icon widget |
| `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h/.cpp` | Icon component + distance logic |
| `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp/.h` | Options UI + broadcast settings |
| `Config/DefaultGame.ini` | defaults |
| `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp` | assert new defaults |

---

### Task 1: Settings + VisualProfile fields

**Files:**
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISSettings.h`
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISVisualProfile.h`
- Modify: `Config/DefaultGame.ini`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp`

- [ ] **Step 1: Add visualization fields**

In `FCesiumDISVisualizationSettings`:

```cpp
UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
bool bShowIcons = true;

UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization", meta = (ClampMin = "10.0", ClampMax = "1000000.0"))
float IconDistanceThresholdMeters = 1000.0f;

UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visualization")
TSoftObjectPtr<UTexture2D> DefaultEntityIcon;
```

In `FCesiumDISVisualProfile`:

```cpp
UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
TSoftObjectPtr<UTexture2D> EntityIcon;
```

Add `#include "Engine/Texture2D.h"` where needed.

- [ ] **Step 2: Update DefaultGame.ini Visualization line** to include `bShowIcons=True,IconDistanceThresholdMeters=1000.000000` (keep existing keys).

- [ ] **Step 3: Extend settings test** — assert `bShowIcons` default true and threshold ~= 1000.

- [ ] **Step 4: Build** `cesium_disEditor` and confirm compile.

---

### Task 2: Icon widget

**Files:**
- Create: `Source/cesium_dis/DIS/Entity/CesiumDISEntityIconWidget.h`
- Create: `Source/cesium_dis/DIS/Entity/CesiumDISEntityIconWidget.cpp`

- [ ] **Step 1: Implement `UCesiumDISEntityIconWidget`**

Mirror `UCesiumDISEntityLabelWidget` pattern: `UUserWidget` with `UImage`, methods `SetIconTexture(UTexture2D*)`, `SetForceID(uint8)` (optional tint), fixed draw size ~32x32.

- [ ] **Step 2: Build** to ensure widget compiles.

---

### Task 3: Entity actor distance switching

**Files:**
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h`
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.cpp`

- [ ] **Step 1: Add `IconWidgetComponent`**, create in ctor like Label (Screen space, `UCesiumDISEntityIconWidget`).

- [ ] **Step 2: Extend `SetVisualizationOptions`**

```cpp
void SetVisualizationOptions(bool bInShowLabels, bool bInShowTrails, int32 MaxTrailPoints,
	bool bInShowIcons, float InIconDistanceThresholdMeters);
```

Store `bShowIcons`, `IconDistanceThresholdMeters`.

- [ ] **Step 3: In `ApplyVisualProfile`**, resolve `EntityIcon` or settings `DefaultEntityIcon`, load soft ptr, call icon widget `SetIconTexture`.

- [ ] **Step 4: Implement `UpdateDistantVisuals()`**

```
DistanceM = |CameraLoc - ActorLoc| / 100
if Focus: show mesh, hide icon
else if !bShowIcons: show mesh, hide icon
else if !bShowingIcon && DistanceM >= Threshold: hide mesh, show icon
else if bShowingIcon && DistanceM < Threshold * 0.9: show mesh, hide icon
```

Call from `Tick` (throttle ~0.1s) and from `ApplyCameraViewMode`.

Mesh visibility must respect whether static vs skeletal is the active visual (same as `ApplyVisualProfile`).

- [ ] **Step 5: Update all call sites** of `SetVisualizationOptions` (BeginPlay path in EntityActor, DemoManager).

- [ ] **Step 6: Build**.

---

### Task 4: DemoManager Options + broadcast

**Files:**
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h`
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp`

- [ ] **Step 1: Options UI** — checkbox “远距图标”, editable threshold meters; on Apply write to `GetMutableDefault<UCesiumDISSettings>()->Visualization` + `SaveConfig()`.

- [ ] **Step 2: Helper `ApplyVisualizationSettingsToEntities()`** loops `EntityActors` and calls extended `SetVisualizationOptions`.

- [ ] **Step 3: Call helper** after spawn entity and after Options apply.

- [ ] **Step 4: Build + PIE check** against acceptance in design §6.

---

### Task 5: Default icon asset note

**Files:**
- Optional Content texture (if project already has an icon under `Content/`, point `DefaultEntityIcon` at it; otherwise leave soft ptr empty and document that user assigns in Project Settings → Cesium DIS).

- [ ] **Step 1:** If `Content/Images` or similar exists, set default soft path in settings CDO ctor or ini. Else skip (runtime: no texture → icon widget hidden, mesh still distance-hidden only when texture valid — **spec:** if no texture, keep mesh visible to avoid invisible entities).

Rule when icon texture missing: **do not hide mesh** (fail-safe).

---

## Spec coverage check

| Spec item | Task |
|-----------|------|
| Far icon / near model / Focus model | Task 3 |
| Labels independent | Task 3 (don't change label rules) |
| All entities | Task 3–4 |
| Runtime config | Task 1 + 4 |
| Per-type icon + default | Task 1 + 3 |
| Hysteresis | Task 3 |
| Fail-safe no texture | Task 5 |

---

## Execution

Plan saved. Choose:

1. **Subagent-Driven** — fresh subagent per task  
2. **Inline Execution** — implement in this session  

Which approach?
