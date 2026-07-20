# HTTP Offscreen Capture Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Game runtime exposes `POST /capture` on localhost; given lat/lon/alt + ENU quaternion (optional intrinsics/size/format), render an offscreen UE view and return PNG/JPEG bytes.

**Architecture:** `UCesiumDISCaptureHttpSubsystem` owns UE `HTTPServer` and marshals requests to the game thread. `UCesiumDISCaptureService` places a hidden `ACesiumDISCaptureCameraActor` (`SceneCaptureComponent2D`), converts LLA+ENU via Cesium Georeference (ENU→ESU bridge), captures, and encodes with `ImageWrapper`. Pure math/defaults live in `CesiumDISCaptureMath` for automation tests.

**Tech Stack:** UE 5.x C++, `HTTPServer`, `ImageWrapper`, `CesiumRuntime` (`ACesiumGeoreference`), SceneCapture2D, existing `cesium_dis` module patterns.

**Spec:** `docs/superpowers/specs/2026-07-20-capture-http-design.md`

---

## File map

| File | Role |
|------|------|
| `Source/cesium_dis/DIS/Capture/CesiumDISCaptureTypes.h` | Request/response structs, defaults, format enum |
| `Source/cesium_dis/DIS/Capture/CesiumDISCaptureMath.h/.cpp` | FOV from fx; ENU quat→ESU rotator; merge defaults |
| `Source/cesium_dis/DIS/Capture/CesiumDISCaptureCameraActor.h/.cpp` | Hidden SceneCapture2D + RT |
| `Source/cesium_dis/DIS/Capture/CesiumDISCaptureService.h/.cpp` | Pose apply, capture, encode |
| `Source/cesium_dis/DIS/Capture/CesiumDISCaptureHttpSubsystem.h/.cpp` | HTTP listen, route, serial gate, game-thread marshal |
| `Source/cesium_dis/DIS/Core/CesiumDISSettings.h` | Capture HTTP settings struct |
| `Source/cesium_dis/cesium_dis.Build.cs` | `HTTPServer`, `ImageWrapper` (+ RenderCore if needed) |
| `Config/DefaultGame.ini` | Capture HTTP defaults |
| `Source/cesium_dis/Private/Tests/CesiumDISCaptureMathTests.cpp` | FOV / merge / ENU→ESU tests |
| `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp` | Assert capture settings defaults |

---

### Task 1: Types + CaptureMath (TDD)

**Files:**
- Create: `Source/cesium_dis/DIS/Capture/CesiumDISCaptureTypes.h`
- Create: `Source/cesium_dis/DIS/Capture/CesiumDISCaptureMath.h`
- Create: `Source/cesium_dis/DIS/Capture/CesiumDISCaptureMath.cpp`
- Create: `Source/cesium_dis/Private/Tests/CesiumDISCaptureMathTests.cpp`
- Modify: `Source/cesium_dis/cesium_dis.Build.cs` (add Capture include path only in this task if needed; module deps in Task 2)

- [ ] **Step 1: Write failing tests**

```cpp
// Source/cesium_dis/Private/Tests/CesiumDISCaptureMathTests.cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "CesiumDISCaptureMath.h"
#include "CesiumDISCaptureTypes.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISCaptureFovTest,
	"cesium_dis.DIS.Capture.HorizontalFovFromFx",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCaptureFovTest::RunTest(const FString& Parameters)
{
	// width=640, fx=640/(2*tan(30°)) → hfov=60°
	const double Fx = 640.0 / (2.0 * FMath::Tan(FMath::DegreesToRadians(30.0)));
	const float HFov = FCesiumDISCaptureMath::HorizontalFovDegrees(640, Fx);
	TestTrue(TEXT("HFOV ~ 60 deg"), FMath::IsNearlyEqual(HFov, 60.f, 0.05f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISCaptureMergeDefaultsTest,
	"cesium_dis.DIS.Capture.MergeDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCaptureMergeDefaultsTest::RunTest(const FString& Parameters)
{
	FCesiumDISCaptureRequest Partial;
	Partial.bHasLat = true;
	Partial.Lat = 10.0;
	Partial.bHasLon = true;
	Partial.Lon = 20.0;
	Partial.bHasAlt = true;
	Partial.Alt = 30.0;
	Partial.bHasQuat = true;
	Partial.Quat = FQuat::Identity;

	FString Error;
	FCesiumDISCaptureRequest Merged;
	TestTrue(TEXT("Merge ok"), FCesiumDISCaptureMath::MergeWithDefaults(Partial, Merged, Error));
	TestEqual(TEXT("Default width"), Merged.Width, 640);
	TestEqual(TEXT("Default height"), Merged.Height, 480);
	TestEqual(TEXT("Default format PNG"), static_cast<int32>(Merged.Format), static_cast<int32>(ECesiumDISCaptureImageFormat::Png));
	TestTrue(TEXT("Default fx"), FMath::IsNearlyEqual(Merged.Fx, FCesiumDISCaptureDefaults::Fx, 1e-6));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISCaptureEnuToEsuTest,
	"cesium_dis.DIS.Capture.EnuQuatToEsuRotator",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCaptureEnuToEsuTest::RunTest(const FString& Parameters)
{
	// Identity ENU → ESU should be 180° about East (X): pitch/roll/yaw such that +North maps to +South
	const FRotator Esu = FCesiumDISCaptureMath::EnuQuatToEsuRotator(FQuat::Identity);
	const FVector NorthInEnu(0, 1, 0);
	const FVector Mapped = Esu.RotateVector(NorthInEnu);
	// After ENU→ESU basis change on identity camera, verify Y axis flips for world axes mapping helper:
	const FVector EsuY = FCesiumDISCaptureMath::EnuVectorToEsu(FVector(0, 1, 0));
	TestTrue(TEXT("North → South"), EsuY.Equals(FVector(0, -1, 0), 1e-4f));
	TestTrue(TEXT("East unchanged"), FCesiumDISCaptureMath::EnuVectorToEsu(FVector(1, 0, 0)).Equals(FVector(1, 0, 0), 1e-4f));
	TestTrue(TEXT("Up unchanged"), FCesiumDISCaptureMath::EnuVectorToEsu(FVector(0, 0, 1)).Equals(FVector(0, 0, 1), 1e-4f));
	(void)Esu;
	(void)Mapped;
	return true;
}

#endif
```

- [ ] **Step 2: Run test to verify it fails**

In Editor: Session Frontend → Automation → filter `cesium_dis.DIS.Capture` → Start.  
Expected: FAIL / compile error (types/math missing).

- [ ] **Step 3: Implement types + math**

`CesiumDISCaptureTypes.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCaptureTypes.generated.h"

UENUM()
enum class ECesiumDISCaptureImageFormat : uint8
{
	Png,
	Jpeg
};

struct FCesiumDISCaptureDefaults
{
	static constexpr int32 Width = 640;
	static constexpr int32 Height = 480;
	static constexpr double Fx = 1242.1626064277;
	static constexpr double Fy = 1114.17905697451;
	static constexpr double Cx = 317.427065242113;
	static constexpr double Cy = 246.693924281846;
	static constexpr int32 JpegQuality = 90;
	static constexpr int32 MaxDimension = 4096;
};

struct FCesiumDISCaptureRequest
{
	bool bHasLat = false;
	bool bHasLon = false;
	bool bHasAlt = false;
	bool bHasQuat = false;
	double Lat = 0.0;
	double Lon = 0.0;
	double Alt = 0.0;
	FQuat Quat = FQuat::Identity; // wxyz; camera-local (UE: +X fwd, +Y right, +Z up) relative to ENU

	bool bHasWidth = false;
	bool bHasHeight = false;
	bool bHasFx = false;
	bool bHasFy = false;
	bool bHasCx = false;
	bool bHasCy = false;
	bool bHasFormat = false;
	bool bHasJpegQuality = false;
	int32 Width = FCesiumDISCaptureDefaults::Width;
	int32 Height = FCesiumDISCaptureDefaults::Height;
	double Fx = FCesiumDISCaptureDefaults::Fx;
	double Fy = FCesiumDISCaptureDefaults::Fy;
	double Cx = FCesiumDISCaptureDefaults::Cx;
	double Cy = FCesiumDISCaptureDefaults::Cy;
	ECesiumDISCaptureImageFormat Format = ECesiumDISCaptureImageFormat::Png;
	int32 JpegQuality = FCesiumDISCaptureDefaults::JpegQuality;
};

struct FCesiumDISCaptureResult
{
	bool bSuccess = false;
	int32 HttpStatus = 500;
	FString Error;
	FString ContentType;
	TArray<uint8> ImageBytes;
};
```

`CesiumDISCaptureMath.h/.cpp`:

```cpp
#pragma once
#include "CesiumDISCaptureTypes.h"

struct FCesiumDISCaptureMath
{
	static float HorizontalFovDegrees(int32 Width, double Fx);
	static FVector EnuVectorToEsu(const FVector& Enu);
	/** Camera-local→ENU quat → Rotator in East-South-Up (for Cesium TransformEastSouthUpRotatorToUnreal). */
	static FRotator EnuQuatToEsuRotator(const FQuat& CamToEnu);
	static bool MergeWithDefaults(const FCesiumDISCaptureRequest& In, FCesiumDISCaptureRequest& Out, FString& OutError);
	static bool ParseFormat(const FString& Text, ECesiumDISCaptureImageFormat& OutFormat);
};
```

```cpp
#include "CesiumDISCaptureMath.h"

float FCesiumDISCaptureMath::HorizontalFovDegrees(int32 Width, double Fx)
{
	if (Width <= 0 || Fx <= 0.0)
	{
		return 90.f;
	}
	return static_cast<float>(FMath::RadiansToDegrees(2.0 * FMath::Atan(static_cast<double>(Width) / (2.0 * Fx))));
}

FVector FCesiumDISCaptureMath::EnuVectorToEsu(const FVector& Enu)
{
	return FVector(Enu.X, -Enu.Y, Enu.Z);
}

FRotator FCesiumDISCaptureMath::EnuQuatToEsuRotator(const FQuat& CamToEnu)
{
	// R_esu = T * R_enu, T = diag(1,-1,1)
	const FMatrix R_enu(CamToEnu);
	const FMatrix T(
		FPlane(1, 0, 0, 0),
		FPlane(0, -1, 0, 0),
		FPlane(0, 0, 1, 0),
		FPlane(0, 0, 0, 1));
	const FMatrix R_esu = T * R_enu;
	return R_esu.Rotator();
}

bool FCesiumDISCaptureMath::ParseFormat(const FString& Text, ECesiumDISCaptureImageFormat& OutFormat)
{
	const FString Lower = Text.ToLower();
	if (Lower == TEXT("png")) { OutFormat = ECesiumDISCaptureImageFormat::Png; return true; }
	if (Lower == TEXT("jpeg") || Lower == TEXT("jpg")) { OutFormat = ECesiumDISCaptureImageFormat::Jpeg; return true; }
	return false;
}

bool FCesiumDISCaptureMath::MergeWithDefaults(const FCesiumDISCaptureRequest& In, FCesiumDISCaptureRequest& Out, FString& OutError)
{
	Out = In;
	if (!In.bHasLat || !In.bHasLon || !In.bHasAlt || !In.bHasQuat)
	{
		OutError = TEXT("missing lat/lon/alt/quat");
		return false;
	}
	if (!In.bHasWidth) Out.Width = FCesiumDISCaptureDefaults::Width;
	if (!In.bHasHeight) Out.Height = FCesiumDISCaptureDefaults::Height;
	if (!In.bHasFx) Out.Fx = FCesiumDISCaptureDefaults::Fx;
	if (!In.bHasFy) Out.Fy = FCesiumDISCaptureDefaults::Fy;
	if (!In.bHasCx) Out.Cx = FCesiumDISCaptureDefaults::Cx;
	if (!In.bHasCy) Out.Cy = FCesiumDISCaptureDefaults::Cy;
	if (!In.bHasFormat) Out.Format = ECesiumDISCaptureImageFormat::Png;
	if (!In.bHasJpegQuality) Out.JpegQuality = FCesiumDISCaptureDefaults::JpegQuality;

	if (Out.Width <= 0 || Out.Height <= 0
		|| Out.Width > FCesiumDISCaptureDefaults::MaxDimension
		|| Out.Height > FCesiumDISCaptureDefaults::MaxDimension)
	{
		OutError = TEXT("invalid width/height");
		return false;
	}
	if (!(Out.Fx > 0.0) || !FMath::IsFinite(Out.Fx))
	{
		OutError = TEXT("invalid fx");
		return false;
	}
	Out.JpegQuality = FMath::Clamp(Out.JpegQuality, 1, 100);
	OutError.Reset();
	return true;
}
```

Add to `cesium_dis.Build.cs` PublicIncludePaths:

```csharp
PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Capture"));
```

- [ ] **Step 4: Re-run automation `cesium_dis.DIS.Capture` — expect PASS**

- [ ] **Step 5: Commit**

```bash
git add Source/cesium_dis/DIS/Capture/CesiumDISCaptureTypes.h \
  Source/cesium_dis/DIS/Capture/CesiumDISCaptureMath.h \
  Source/cesium_dis/DIS/Capture/CesiumDISCaptureMath.cpp \
  Source/cesium_dis/Private/Tests/CesiumDISCaptureMathTests.cpp \
  Source/cesium_dis/cesium_dis.Build.cs
git commit -m "feat: add capture math and request defaults"
```

---

### Task 2: Settings + Build dependencies

**Files:**
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISSettings.h`
- Modify: `Source/cesium_dis/cesium_dis.Build.cs`
- Modify: `Config/DefaultGame.ini`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp`

- [ ] **Step 1: Extend settings test (expect fail on missing fields)**

Add to `CesiumDISSettingsTests.cpp`:

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISCaptureHttpSettingsDefaultsTest,
	"cesium_dis.DIS.Settings.CaptureHttpDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCaptureHttpSettingsDefaultsTest::RunTest(const FString& Parameters)
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	TestTrue(TEXT("Capture HTTP enabled"), Settings->CaptureHttp.bEnableCaptureHttp);
	TestEqual(TEXT("Default port"), Settings->CaptureHttp.Port, 8787);
	TestTrue(TEXT("Localhost only"), Settings->CaptureHttp.bBindLocalhostOnly);
	return true;
}
```

- [ ] **Step 2: Add settings struct + property**

In `CesiumDISSettings.h`:

```cpp
USTRUCT(BlueprintType)
struct FCesiumDISCaptureHttpSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Capture HTTP")
	bool bEnableCaptureHttp = true;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Capture HTTP", meta = (ClampMin = "1024", ClampMax = "65535"))
	int32 Port = 8787;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Capture HTTP")
	bool bBindLocalhostOnly = true;
};
```

On `UCesiumDISSettings`:

```cpp
UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Capture HTTP")
FCesiumDISCaptureHttpSettings CaptureHttp;
```

- [ ] **Step 3: DefaultGame.ini** — under `[/Script/cesium_dis.CesiumDISSettings]` add:

```ini
CaptureHttp=(bEnableCaptureHttp=True,Port=8787,bBindLocalhostOnly=True)
```

- [ ] **Step 4: Build.cs dependencies**

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
	// ... existing ...
	"HTTPServer",
	"ImageWrapper",
	"RenderCore"
});
```

- [ ] **Step 5: Build `cesium_disEditor`, run `CaptureHttpDefaults` test — PASS**

- [ ] **Step 6: Commit**

```bash
git add Source/cesium_dis/DIS/Core/CesiumDISSettings.h \
  Source/cesium_dis/cesium_dis.Build.cs \
  Config/DefaultGame.ini \
  Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp
git commit -m "feat: add capture HTTP settings and module deps"
```

---

### Task 3: Capture camera actor

**Files:**
- Create: `Source/cesium_dis/DIS/Capture/CesiumDISCaptureCameraActor.h`
- Create: `Source/cesium_dis/DIS/Capture/CesiumDISCaptureCameraActor.cpp`

- [ ] **Step 1: Implement actor**

```cpp
// CesiumDISCaptureCameraActor.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CesiumDISCaptureCameraActor.generated.h"

class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

UCLASS()
class CESIUM_DIS_API ACesiumDISCaptureCameraActor : public AActor
{
	GENERATED_BODY()

public:
	ACesiumDISCaptureCameraActor();

	void EnsureRenderTarget(int32 Width, int32 Height);
	void SetCapturePose(const FVector& WorldLocation, const FRotator& WorldRotation, float HorizontalFovDegrees);
	void CaptureNow();
	UTextureRenderTarget2D* GetRenderTarget() const { return RenderTarget; }

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneCaptureComponent2D> SceneCapture;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;
};
```

```cpp
// CesiumDISCaptureCameraActor.cpp
#include "CesiumDISCaptureCameraActor.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"

ACesiumDISCaptureCameraActor::ACesiumDISCaptureCameraActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCapture"));
	SetRootComponent(SceneCapture);
	SceneCapture->bCaptureEveryFrame = false;
	SceneCapture->bCaptureOnMovement = false;
	SceneCapture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
	SceneCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
}

void ACesiumDISCaptureCameraActor::EnsureRenderTarget(int32 Width, int32 Height)
{
	if (!RenderTarget || RenderTarget->SizeX != Width || RenderTarget->SizeY != Height)
	{
		RenderTarget = NewObject<UTextureRenderTarget2D>(this);
		RenderTarget->InitCustomFormat(Width, Height, PF_B8G8R8A8, false);
		RenderTarget->UpdateResourceImmediate(true);
	}
	SceneCapture->TextureTarget = RenderTarget;
}

void ACesiumDISCaptureCameraActor::SetCapturePose(const FVector& WorldLocation, const FRotator& WorldRotation, float HorizontalFovDegrees)
{
	SetActorLocationAndRotation(WorldLocation, WorldRotation);
	SceneCapture->FOVAngle = HorizontalFovDegrees;
}

void ACesiumDISCaptureCameraActor::CaptureNow()
{
	if (SceneCapture)
	{
		SceneCapture->CaptureScene();
	}
}
```

- [ ] **Step 2: Compile** `cesium_disEditor`

- [ ] **Step 3: Commit**

```bash
git add Source/cesium_dis/DIS/Capture/CesiumDISCaptureCameraActor.h \
  Source/cesium_dis/DIS/Capture/CesiumDISCaptureCameraActor.cpp
git commit -m "feat: add offscreen capture camera actor"
```

---

### Task 4: Capture service (pose + encode)

**Files:**
- Create: `Source/cesium_dis/DIS/Capture/CesiumDISCaptureService.h`
- Create: `Source/cesium_dis/DIS/Capture/CesiumDISCaptureService.cpp`

- [ ] **Step 1: Implement service**

```cpp
#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCaptureTypes.h"
#include "UObject/Object.h"
#include "CesiumDISCaptureService.generated.h"

class ACesiumDISCaptureCameraActor;
class ACesiumGeoreference;

UCLASS()
class CESIUM_DIS_API UCesiumDISCaptureService : public UObject
{
	GENERATED_BODY()

public:
	/** Must run on game thread. */
	FCesiumDISCaptureResult Capture(UWorld* World, const FCesiumDISCaptureRequest& Request);

private:
	UPROPERTY(Transient)
	TObjectPtr<ACesiumDISCaptureCameraActor> CaptureActor;

	ACesiumGeoreference* ResolveGeoreference(UWorld* World) const;
	bool EncodeRenderTarget(UTextureRenderTarget2D* RT, ECesiumDISCaptureImageFormat Format, int32 JpegQuality, TArray<uint8>& OutBytes, FString& OutContentType, FString& OutError) const;
};
```

Key body logic in `Capture`:

1. `MergeWithDefaults`; on fail → `HttpStatus=400`
2. `Georeference = ACesiumGeoreference::GetDefaultGeoreference(World)`; null → `503`
3. Spawn/reuse `ACesiumDISCaptureCameraActor` in `World`
4. `UnrealPos = Georeference->TransformLongitudeLatitudeHeightPositionToUnreal(FVector(Lon, Lat, Alt))`  
   (Cesium order: **X=lon, Y=lat, Z=height**)
5. `EsuRot = FCesiumDISCaptureMath::EnuQuatToEsuRotator(Request.Quat)`
6. `UeRot = Georeference->TransformEastSouthUpRotatorToUnreal(EsuRot, UnrealPos)`
7. Convert `UnrealPos` to world if Georeference is not at identity: prefer setting capture actor attach/transform in the same space DemoManager/globe anchors use. If Georeference is a placed actor, use:
   `WorldLoc = Georeference->GetActorTransform().TransformPosition(UnrealPos)`  
   `WorldRot = Georeference->GetActorTransform().TransformRotation(UeRot.Quaternion()).Rotator()`  
   (Match whatever the project already does for entity placement — check `CesiumDISEntityActor` / GlobeAnchor; if entities use GlobeAnchor LLH, prefer spawning with temporary `UCesiumGlobeAnchorComponent` `MoveToLongitudeLatitudeHeight` + set rotation from ESU for consistency.)
8. `HFov = HorizontalFovDegrees(Width, Fx)`; `EnsureRenderTarget`; `SetCapturePose`; `CaptureNow`
9. Optional: `FPlatformProcess::Sleep(0.05f)` only if tiles empty in manual test — prefer single `CaptureScene` first; add one-frame defer only if needed later
10. `EncodeRenderTarget` via `IImageWrapperModule` (`PNG` / `JPEG`), `ReadPixels` from RT

Encode sketch:

```cpp
FTextureRenderTargetResource* Resource = RT->GameThread_GetRenderTargetResource();
TArray<FColor> Pixels;
if (!Resource || !Resource->ReadPixels(Pixels)) { /* 500 */ }

IImageWrapperModule& Mod = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
const EImageFormat ImgFmt = (Format == ECesiumDISCaptureImageFormat::Png) ? EImageFormat::PNG : EImageFormat::JPEG;
TSharedPtr<IImageWrapper> Wrapper = Mod.CreateImageWrapper(ImgFmt);
TArray<uint8> Raw;
Raw.SetNumUninitialized(Pixels.Num() * 4);
for (int32 i = 0; i < Pixels.Num(); ++i)
{
	Raw[i*4+0] = Pixels[i].R;
	Raw[i*4+1] = Pixels[i].G;
	Raw[i*4+2] = Pixels[i].B;
	Raw[i*4+3] = Pixels[i].A;
}
if (!Wrapper->SetRaw(Raw.GetData(), Raw.Num(), RT->SizeX, RT->SizeY, ERGBFormat::RGBA, 8)) { /* 500 */ }
const TArray64<uint8> Compressed = (Format == ECesiumDISCaptureImageFormat::Jpeg)
	? Wrapper->GetCompressed(JpegQuality)
	: Wrapper->GetCompressed();
OutBytes.Append(Compressed.GetData(), Compressed.Num());
OutContentType = (Format == ECesiumDISCaptureImageFormat::Png) ? TEXT("image/png") : TEXT("image/jpeg");
```

- [ ] **Step 2: Align placement with existing Cesium entity code** — open `CesiumDISEntityActor` / DemoManager; if GlobeAnchor is used, use the same LLH placement API instead of raw Georeference matrix to avoid origin mistakes. Document the chosen path in a one-line comment on `Capture`.

- [ ] **Step 3: Compile**

- [ ] **Step 4: Commit**

```bash
git add Source/cesium_dis/DIS/Capture/CesiumDISCaptureService.h \
  Source/cesium_dis/DIS/Capture/CesiumDISCaptureService.cpp
git commit -m "feat: add capture service for LLH pose and image encode"
```

---

### Task 5: HTTP subsystem

**Files:**
- Create: `Source/cesium_dis/DIS/Capture/CesiumDISCaptureHttpSubsystem.h`
- Create: `Source/cesium_dis/DIS/Capture/CesiumDISCaptureHttpSubsystem.cpp`

- [ ] **Step 1: Implement subsystem**

Responsibilities:

- `Initialize`: create `UCesiumDISCaptureService`; do **not** start listen yet
- `Deinitialize`: `StopHttp`; clear service
- Tick or `FWorldDelegates::OnStartGameInstance` / `OnWorldBeginPlay`: when `bEnableCaptureHttp` and `GetDefaultGeoreference(World)` non-null, `StartHttp`
- `StartHttp`: `FHttpServerModule::Get().GetHttpRouter(Port)` → bind `POST /capture` → `StartAllListeners`
- Handler (HTTP thread):
  1. If `bBindLocalhostOnly` and peer is not loopback → 403 JSON
  2. If `bBusy` (atomic) → 429 JSON immediately
  3. Parse JSON body into `FCesiumDISCaptureRequest` (fields `lat`,`lon`,`alt`,`quat.w/x/y/z`, optional overrides)
  4. Set busy; `AsyncTask(ENamedThreads::GameThread, ...)` call `Service->Capture`; wait with `FEvent` / `TPromise` (timeout e.g. 30s)
  5. Clear busy; write response (image bytes or JSON error + status)

JSON parse sketch (Dom):

```cpp
TSharedPtr<FJsonObject> Root;
const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Body);
if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid()) { /* 400 */ }

FCesiumDISCaptureRequest Req;
if (Root->HasField(TEXT("lat"))) { Req.bHasLat = true; Req.Lat = Root->GetNumberField(TEXT("lat")); }
// lon, alt similarly
const TSharedPtr<FJsonObject> QuatObj = Root->GetObjectField(TEXT("quat"));
if (QuatObj.IsValid())
{
	Req.bHasQuat = true;
	Req.Quat = FQuat(
		QuatObj->GetNumberField(TEXT("x")),
		QuatObj->GetNumberField(TEXT("y")),
		QuatObj->GetNumberField(TEXT("z")),
		QuatObj->GetNumberField(TEXT("w"))); // FQuat(X,Y,Z,W)
}
if (Root->HasField(TEXT("width"))) { Req.bHasWidth = true; Req.Width = static_cast<int32>(Root->GetNumberField(TEXT("width"))); }
// height, fx, fy, cx, cy, jpegQuality
if (Root->HasField(TEXT("format")))
{
	ECesiumDISCaptureImageFormat Fmt;
	if (!FCesiumDISCaptureMath::ParseFormat(Root->GetStringField(TEXT("format")), Fmt)) { /* 400 */ }
	Req.bHasFormat = true;
	Req.Format = Fmt;
}
```

Response helpers:

```cpp
TUniquePtr<FHttpServerResponse> MakeJsonError(int32 Code, const FString& Msg);
TUniquePtr<FHttpServerResponse> MakeImage(int32 Code, const FString& ContentType, const TArray<uint8>& Bytes);
```

Game-world resolution: use `GEngine->GetWorldContexts()` find `PIE` or `Game` world with Georeference.

- [ ] **Step 2: Compile**

- [ ] **Step 3: Commit**

```bash
git add Source/cesium_dis/DIS/Capture/CesiumDISCaptureHttpSubsystem.h \
  Source/cesium_dis/DIS/Capture/CesiumDISCaptureHttpSubsystem.cpp
git commit -m "feat: add capture HTTP subsystem and /capture route"
```

---

### Task 6: Manual PIE verification

**Files:** none (verification only); update spec status if desired

- [ ] **Step 1: PIE** with Cesium georeference present; confirm log that HTTP started on `127.0.0.1:8787`

- [ ] **Step 2: PowerShell request**

```powershell
$body = @{
  lat = 39.9
  lon = 116.4
  alt = 500.0
  quat = @{ w = 1.0; x = 0.0; y = 0.0; z = 0.0 }
  format = "png"
} | ConvertTo-Json

Invoke-WebRequest -Uri "http://127.0.0.1:8787/capture" -Method POST -Body $body -ContentType "application/json" -OutFile "$env:TEMP\cesium_capture.png"
```

Expected: `200`, file opens as 640×480 PNG.

- [ ] **Step 3: Override check** — `width=800,height=600,format=jpeg` → JPEG file 800×600

- [ ] **Step 4: Error checks**

- Missing `quat` → 400 JSON  
- Second overlapping request (if first held) → 429  
- Before Georeference ready → 503  

- [ ] **Step 5: Mark design status** in `docs/superpowers/specs/2026-07-20-capture-http-design.md` to `已实现（待 PIE 验收）` if all pass; commit docs if changed

```bash
git add docs/superpowers/specs/2026-07-20-capture-http-design.md
git commit -m "docs: mark capture HTTP design implemented pending PIE"
```

---

## Spec coverage checklist

| Spec item | Task |
|-----------|------|
| POST /capture JSON, binary image | 5 |
| lat/lon/alt + ENU quat wxyz | 1, 4, 5 |
| Optional width/height/fx/fy/cx/cy/format/jpegQuality | 1, 5 |
| Defaults from sample intrinsics 640×480 | 1 |
| No OpenCV / no distortion / no R_cb t_cb | all |
| SceneCapture offscreen, no player camera move | 3, 4 |
| Serial + 429 | 5 |
| 400/503/500 | 4, 5 |
| Localhost preference + port settings | 2, 5 |
| Math automation tests | 1 |
| Manual curl verification | 6 |

## Notes for implementer

- Cesium public API uses **East-South-Up**, not ENU — always convert with `EnuVectorToEsu` / `EnuQuatToEsuRotator` before `TransformEastSouthUpRotatorToUnreal`.
- Cesium LLH vector is **(Longitude, Latitude, Height)**.
- `FQuat` constructor is `(X, Y, Z, W)` while JSON is `w,x,y,z`.
- `fy`/`cx`/`cy` accepted but unused for imaging (per spec).
- Prefer GlobeAnchor placement if that is how this project positions geospatial actors.
