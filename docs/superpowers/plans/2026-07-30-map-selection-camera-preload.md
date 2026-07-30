# Map Selection and Camera Preload Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (- [ ]) syntax for tracking.

**Goal:** Build a Chinese map-selection startup screen, persist editable profiles, isolate game and camera modes, and warm bounded Cesium camera views before captures are accepted.

**Architecture:** A SaveGame-backed repository is the only mutable configuration source. A GameInstance session subsystem carries selected map ID and launch mode through level travel. A shared runtime actor dynamically creates terrain plus exactly one TMS or WMTS overlay; camera mode adds a hidden capture sweep and readiness gate while Main retains the existing DIS experience.

**Tech Stack:** UE 5.7 C++, Slate, USaveGame, GameInstance subsystems, Cesium Runtime, HTTPServer, UE automation tests.

---

## File Map

- Create Source/cesium_dis/DIS/Maps/CesiumDISMapTypes.h/.cpp for reflected profiles, bounds, warmup settings, validation, and Chinese errors.
- Create Source/cesium_dis/DIS/Maps/CesiumDISTmsMetadata.h/.cpp for local XML parsing and TMS base URL conversion.
- Create Source/cesium_dis/DIS/Maps/CesiumDISUserConfigSaveGame.h/.cpp and CesiumDISMapConfigRepository.h/.cpp for versioned persistence and legacy import.
- Create Source/cesium_dis/DIS/Maps/CesiumDISMapSessionSubsystem.h/.cpp for travel state.
- Create Source/cesium_dis/DIS/Maps/CesiumDISMapRuntime.h/.cpp for Cesium tileset and overlay ownership.
- Create Source/cesium_dis/DIS/Maps/CesiumDISMapWarmupController.h/.cpp for hidden-camera warming.
- Create Source/cesium_dis/DIS/UI/SCesiumDISMapSelection.h/.cpp and SCesiumDISCameraWarmupOverlay.h/.cpp for Chinese UI.
- Create Source/cesium_dis/DIS/Core/CesiumDISStartupCoordinator.h/.cpp for level-specific startup.
- Modify Source/cesium_dis/DIS/UI/CesiumDISMainMenuTypes.h/.cpp and SCesiumDISMainMenu.h/.cpp for repository-backed map editing.
- Modify Source/cesium_dis/DIS/Capture/CesiumDISCaptureHttpSubsystem.h/.cpp for status and readiness gate.
- Add focused tests under Source/cesium_dis/Private/Tests.
- Add Content/MapSelection.umap and Content/CameraMode.umap; modify Content/Main.umap and Config/DefaultEngine.ini.

### Task 1: Define profile contracts and validation

**Files:**
- Create: Source/cesium_dis/DIS/Maps/CesiumDISMapTypes.h
- Create: Source/cesium_dis/DIS/Maps/CesiumDISMapTypes.cpp
- Create: Source/cesium_dis/Private/Tests/CesiumDISMapTypesTests.cpp
- Modify: Source/cesium_dis/cesium_dis.Build.cs

- [ ] **Step 1: Write failing automation cases.**

~~~cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMapProfileValidationTest,
  "cesium_dis.Maps.Profile.Validation",
  EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
// Empty name, terrain path, or TMS metadata path fails.
// WMTS fails without BaseUrl, Layer, Format, or TileMatrixSetId.
// Invalid latitude/longitude bounds fail.
~~~

- [ ] **Step 2: Build before implementation.**

Run: Build.bat cesium_disEditor Win64 Development cesium_dis.uproject -NoHotReload

Expected: compilation fails because CesiumDISMapTypes.h is absent.

- [ ] **Step 3: Add USTRUCT types and one validation entry point.**

~~~cpp
UENUM(BlueprintType)
enum class ECesiumDISMapImagerySource : uint8 { Tms, Wmts };

USTRUCT(BlueprintType)
struct FCesiumDISMapWarmupSettings {
  GENERATED_BODY()
  UPROPERTY(EditAnywhere, SaveGame) double TargetScreenSpaceError = 2.0;
  UPROPERTY(EditAnywhere, SaveGame) int32 GridDensity = 3, MaximumSamples = 64;
  UPROPERTY(EditAnywhere, SaveGame) float SettleSeconds = 1.0f, TimeoutSeconds = 120.0f;
  UPROPERTY(EditAnywhere, SaveGame) int32 MaxConcurrentLoads = 20;
  UPROPERTY(EditAnywhere, SaveGame) int64 OverlayCacheBytes = 64 * 1024 * 1024;
};

USTRUCT(BlueprintType)
struct FCesiumDISGeoBounds {
  GENERATED_BODY()
  UPROPERTY(EditAnywhere, SaveGame) double West, South, East, North;
  bool IsValid(FString& OutError) const;
};

USTRUCT(BlueprintType)
struct FCesiumDISMapProfile {
  GENERATED_BODY()
  UPROPERTY(EditAnywhere, SaveGame) FGuid Id;
  UPROPERTY(EditAnywhere, SaveGame) FString DisplayName, TerrainLayerJson;
  UPROPERTY(EditAnywhere, SaveGame) bool bEnabled = true;
  UPROPERTY(EditAnywhere, SaveGame) ECesiumDISMapImagerySource ImagerySource;
  UPROPERTY(EditAnywhere, SaveGame) FString TmsMetadataPath;
  UPROPERTY(EditAnywhere, SaveGame) FString WmtsBaseUrl, WmtsLayer, WmtsStyle, WmtsFormat, WmtsTileMatrixSetId;
  UPROPERTY(EditAnywhere, SaveGame) FCesiumDISGeoBounds Coverage;
  UPROPERTY(EditAnywhere, SaveGame) bool bUseCoverageOverride = false;
  UPROPERTY(EditAnywhere, SaveGame) FCesiumDISMapWarmupSettings Warmup;
  bool Validate(FString& OutError) const;
};
~~~

Trim strings, generate missing GUIDs, clamp warmup limits, and emit Chinese validation errors. Add Maps to PublicIncludePaths and XmlParser to PublicDependencyModuleNames.

- [ ] **Step 4: Run focused tests.**

Run: UnrealEditor-Cmd.exe cesium_dis.uproject -ExecCmds="Automation RunTests cesium_dis.Maps.Profile; Quit" -unattended -nop4

Expected: all profile validation cases pass.

- [ ] **Step 5: Commit.**

Run: git add Source/cesium_dis/DIS/Maps/CesiumDISMapTypes.* Source/cesium_dis/Private/Tests/CesiumDISMapTypesTests.cpp Source/cesium_dis/cesium_dis.Build.cs

Run: git commit -m "feat: add map profile contracts"

### Task 2: Parse TMS metadata locally

**Files:**
- Create: Source/cesium_dis/DIS/Maps/CesiumDISTmsMetadata.h
- Create: Source/cesium_dis/DIS/Maps/CesiumDISTmsMetadata.cpp
- Create: Source/cesium_dis/Private/Tests/CesiumDISTmsMetadataTests.cpp

- [ ] **Step 1: Write failing XML fixture tests.**

Use files under Saved/Automation containing Title, BoundingBox, TileFormat, and TileSet order values. Assert title, bounds, max level, and normalized file:/// parent URL. Add negative cases for missing bounds, invalid order, and malformed XML. Delete each fixture during teardown.

- [ ] **Step 2: Implement a no-network parser.**

~~~cpp
struct FCesiumDISTmsMetadata {
  FString Title, ServiceBaseUrl, MimeType;
  FCesiumDISGeoBounds Coverage;
  int32 TileWidth = 0, TileHeight = 0, MaximumLevel = INDEX_NONE;
};
static bool ParseFile(const FString& Path, FCesiumDISTmsMetadata& Out, FString& Error);
~~~

Use FXmlFile, reject anything outside a local file path, calculate the maximum TileSet order, and convert only the normalized metadata parent folder to file:/// URL form.

- [ ] **Step 3: Run test, then commit.**

Run: UnrealEditor-Cmd.exe cesium_dis.uproject -ExecCmds="Automation RunTests cesium_dis.Maps.TmsMetadata; Quit" -unattended -nop4

Expected: parser tests pass.

Run: git add Source/cesium_dis/DIS/Maps/CesiumDISTmsMetadata.* Source/cesium_dis/Private/Tests/CesiumDISTmsMetadataTests.cpp

Run: git commit -m "feat: parse local TMS metadata"

### Task 3: Save user configuration and migrate legacy JSON

**Files:**
- Create: Source/cesium_dis/DIS/Maps/CesiumDISUserConfigSaveGame.h
- Create: Source/cesium_dis/DIS/Maps/CesiumDISUserConfigSaveGame.cpp
- Create: Source/cesium_dis/DIS/Maps/CesiumDISMapConfigRepository.h
- Create: Source/cesium_dis/DIS/Maps/CesiumDISMapConfigRepository.cpp
- Create: Source/cesium_dis/Private/Tests/CesiumDISMapConfigRepositoryTests.cpp

- [ ] **Step 1: Write failing round-trip and migration tests.**

Assert ordered maps and default GUID survive SaveGame load/save. Assert duplicate IDs and invalid updates leave repository state unchanged. Assert deleting default selects first enabled map. Assert first load imports one valid legacy terrain_imagery.json profile, retains the old file, and never imports again after a slot exists.

- [ ] **Step 2: Implement schema and repository.**

~~~cpp
UCLASS()
class UCesiumDISUserConfigSaveGame : public USaveGame {
  GENERATED_BODY()
public:
  UPROPERTY(SaveGame) int32 SchemaVersion = 1;
  UPROPERTY(SaveGame) FCesiumDISPersistedMenuSettings Menu;
  UPROPERTY(SaveGame) TArray<FCesiumDISMapProfile> Maps;
  UPROPERTY(SaveGame) FGuid DefaultMapId;
};

USTRUCT()
struct FCesiumDISPersistedMenuSettings {
  GENERATED_BODY()
  UPROPERTY(SaveGame) FString ListenAddress;
  UPROPERTY(SaveGame) int32 UDPPort, ExerciseID;
  UPROPERTY(SaveGame) float EntityTimeoutSeconds, OrbitSensitivity, ZoomSensitivity, IconDistanceThresholdMeters;
  UPROPERTY(SaveGame) bool bShowIcons;
  UPROPERTY(SaveGame) ECesiumDISMovementMode MovementMode;
  UPROPERTY(SaveGame) FCesiumDISAircraftCameraGlobalSettings AircraftCamera;
};

bool Load(FString& Error);
bool Save(FString& Error) const;
bool AddMap(FCesiumDISMapProfile Profile, FString& Error);
bool UpdateMap(const FCesiumDISMapProfile& Profile, FString& Error);
bool RemoveMap(FGuid Id, FString& Error);
bool MoveMap(int32 From, int32 To);
bool SetDefaultMap(FGuid Id, FString& Error);
~~~

Use one fixed SaveGame slot name, obtain immutable defaults from UCesiumDISSettings, and introduce reflected persisted equivalents of current non-reflected menu types. Unknown future schemas fail without overwriting the slot.

- [ ] **Step 3: Run tests and commit.**

Run: UnrealEditor-Cmd.exe cesium_dis.uproject -ExecCmds="Automation RunTests cesium_dis.Maps.ConfigRepository+cesium_dis.DIS.MainMenu; Quit" -unattended -nop4

Expected: new repository tests and existing menu tests pass.

Run: git add Source/cesium_dis/DIS/Maps/CesiumDISUserConfigSaveGame.* Source/cesium_dis/DIS/Maps/CesiumDISMapConfigRepository.* Source/cesium_dis/Private/Tests/CesiumDISMapConfigRepositoryTests.cpp

Run: git commit -m "feat: persist user map configuration"

### Task 4: Carry launch request through level travel

**Files:**
- Create: Source/cesium_dis/DIS/Maps/CesiumDISMapSessionSubsystem.h
- Create: Source/cesium_dis/DIS/Maps/CesiumDISMapSessionSubsystem.cpp
- Create: Source/cesium_dis/Private/Tests/CesiumDISMapSessionTests.cpp

- [ ] **Step 1: Test BeginLaunch and ConsumeLaunchRequest.**

Verify disabled and unknown maps are rejected, latest request replaces prior request, consume clears the request, and valid ID/mode are preserved.

- [ ] **Step 2: Implement minimal transient state.**

~~~cpp
UENUM(BlueprintType)
enum class ECesiumDISLaunchMode : uint8 { Game, Camera };
USTRUCT()
struct FCesiumDISMapLaunchRequest {
  GENERATED_BODY()
  FGuid MapId;
  ECesiumDISLaunchMode Mode = ECesiumDISLaunchMode::Game;
};
bool BeginLaunch(const FGuid& MapId, ECesiumDISLaunchMode Mode, FString& Error);
bool ConsumeLaunchRequest(FCesiumDISMapLaunchRequest& OutRequest);
void ClearLaunchRequest();
~~~

Resolve map validity through repository on BeginLaunch. Store only ID and mode, never a world actor or mutable profile copy.

- [ ] **Step 3: Verify and commit.**

Run: UnrealEditor-Cmd.exe cesium_dis.uproject -ExecCmds="Automation RunTests cesium_dis.Maps.Session; Quit" -unattended -nop4

Run: git add Source/cesium_dis/DIS/Maps/CesiumDISMapSessionSubsystem.* Source/cesium_dis/Private/Tests/CesiumDISMapSessionTests.cpp

Run: git commit -m "feat: add map launch session"

### Task 5: Build a dynamic Cesium runtime from one profile

**Files:**
- Create: Source/cesium_dis/DIS/Maps/CesiumDISMapRuntime.h
- Create: Source/cesium_dis/DIS/Maps/CesiumDISMapRuntime.cpp
- Create: Source/cesium_dis/Private/Tests/CesiumDISMapRuntimeTests.cpp

- [ ] **Step 1: Test pure profile-to-runtime translation.**

Assert TMS creates a spec with parsed base URL and automatic zoom levels. Assert WMTS copies BaseUrl, Layer, Style, Format, matrix-set ID, and labels. Assert invalid profiles produce Chinese errors and no partial spec.

- [ ] **Step 2: Implement spec builder and actor lifecycle.**

~~~cpp
struct FCesiumDISWmtsSpec {
  FString BaseUrl, Layer, Style, Format, TileMatrixSetId, LabelPrefix;
  TArray<FString> ExplicitLabels;
};
struct FCesiumDISMapRuntimeSpec {
  FString TerrainUrl;
  FCesiumDISGeoBounds Coverage;
  TOptional<FCesiumDISTmsMetadata> Tms;
  TOptional<FCesiumDISWmtsSpec> Wmts;
};
bool MakeRuntimeSpec(const FCesiumDISMapProfile&, FCesiumDISMapRuntimeSpec&, FString&);
bool InitializeFromProfile(const FCesiumDISMapProfile&, FString&);
void Shutdown();
ACesium3DTileset* GetTileset() const;
~~~

Set Cesium terrain source URL, create one TMS or WMTS raster component, set every source property before Activate(true), call RefreshTileset, and deactivate/remove overlay before tileset destruction. Make Shutdown idempotent.

- [ ] **Step 3: Add automation-world lifecycle test, verify, commit.**

Run: UnrealEditor-Cmd.exe cesium_dis.uproject -ExecCmds="Automation RunTests cesium_dis.Maps.Runtime; Quit" -unattended -nop4

Run: git add Source/cesium_dis/DIS/Maps/CesiumDISMapRuntime.* Source/cesium_dis/Private/Tests/CesiumDISMapRuntimeTests.cpp

Run: git commit -m "feat: build Cesium maps from profiles"

### Task 6: Implement bounded camera warming

**Files:**
- Create: Source/cesium_dis/DIS/Maps/CesiumDISMapWarmupController.h
- Create: Source/cesium_dis/DIS/Maps/CesiumDISMapWarmupController.cpp
- Create: Source/cesium_dis/Private/Tests/CesiumDISMapWarmupTests.cpp

- [ ] **Step 1: Write state-machine tests with a fake tileset view.**

Verify Initializing to Warming to Settling to Ready; monotonic progress; changed tile-activity serial restarts settling; cancellation reaches Cancelled; timeout reaches Failed with Chinese message; invalid sample count fails before capturing.

- [ ] **Step 2: Implement state, finite sample grid, and Cesium adapter.**

~~~cpp
enum class ECesiumDISMapWarmupState : uint8 { Idle, Initializing, Warming, Settling, Ready, Failed, Cancelled };
void Start(const FCesiumDISMapRuntimeSpec&, const FCesiumDISMapWarmupSettings&);
void Tick(float DeltaSeconds);
void Cancel();
FCesiumDISMapWarmupStatus GetStatus() const;
~~~

Generate overlapping row-major views from configured bounds, capture resolution, FOV, and density. Clamp total view count. Create a hidden USceneCaptureComponent2D. Set PreloadAncestors, PreloadSiblings, screen-space error, concurrent loads, and overlay cache budget before sampling.

- [ ] **Step 3: Use the correct completion predicate.**

At each view, issue capture, wait for ACesium3DTileset GetLoadProgress equal to 1.0, require lifecycle activity unchanged through SettleSeconds, and issue one final capture. Do not use OnTilesetLoaded as view completion. Mark ready only after all samples pass.

- [ ] **Step 4: Verify and commit.**

Run: UnrealEditor-Cmd.exe cesium_dis.uproject -ExecCmds="Automation RunTests cesium_dis.Maps.Warmup; Quit" -unattended -nop4

Run: git add Source/cesium_dis/DIS/Maps/CesiumDISMapWarmupController.* Source/cesium_dis/Private/Tests/CesiumDISMapWarmupTests.cpp

Run: git commit -m "feat: warm bounded Cesium camera views"

### Task 7: Add camera readiness HTTP behavior

**Files:**
- Modify: Source/cesium_dis/DIS/Capture/CesiumDISCaptureHttpSubsystem.h
- Modify: Source/cesium_dis/DIS/Capture/CesiumDISCaptureHttpSubsystem.cpp
- Create: Source/cesium_dis/Private/Tests/CesiumDISCaptureReadinessTests.cpp

- [ ] **Step 1: Add failing JSON response tests.**

Assert GET /camera/status returns mode, map_id, map_name, stage, progress, and optional Chinese message. Assert warming capture response is HTTP 503 with status warming_up. Assert absent provider leaves existing capture path unchanged.

- [ ] **Step 2: Implement explicit readiness provider and routes.**

~~~cpp
class ICesiumDISCaptureReadinessProvider {
public:
  virtual bool IsCaptureReady() const = 0;
  virtual FCesiumDISMapWarmupStatus GetWarmupStatus() const = 0;
};
~~~

Register provider only in camera startup. Add GET /camera/status with the existing loopback check. In HandleCaptureRequest, return 503 before parsing or scheduling capture if provider is present and not ready. Keep existing Main behavior unchanged.

- [ ] **Step 3: Verify and commit.**

Run: UnrealEditor-Cmd.exe cesium_dis.uproject -ExecCmds="Automation RunTests cesium_dis.DIS.Capture; Quit" -unattended -nop4

Run: git add Source/cesium_dis/DIS/Capture/CesiumDISCaptureHttpSubsystem.* Source/cesium_dis/Private/Tests/CesiumDISCaptureReadinessTests.cpp

Run: git commit -m "feat: expose camera warmup status"

### Task 8: Build Chinese selection and map-editor UI

**Files:**
- Create: Source/cesium_dis/DIS/UI/SCesiumDISMapSelection.h
- Create: Source/cesium_dis/DIS/UI/SCesiumDISMapSelection.cpp
- Modify: Source/cesium_dis/DIS/UI/CesiumDISMainMenuTypes.h
- Modify: Source/cesium_dis/DIS/UI/SCesiumDISMainMenu.h
- Modify: Source/cesium_dis/DIS/UI/SCesiumDISMainMenu.cpp
- Create: Source/cesium_dis/Private/Tests/CesiumDISMapSelectionTests.cpp

- [ ] **Step 1: Test selection-model behavior and Chinese text.**

Assert disabled maps are hidden; default enabled map is initially selected; delete clears stale selection; visible labels are 设置, 游戏模式, 相机模式, 新增地图, 保存, 取消, 加载中, and 加载失败.

- [ ] **Step 2: Implement map-selection widget.**

Use SListView with stable profile pointers, a top-left gear icon and tooltip 设置, map details, and disabled mode actions until a valid profile is chosen. An empty list presents Chinese guidance and opens settings.

- [ ] **Step 3: Extend existing settings panel.**

Add Maps category and BuildMapsList. Provide add, edit, delete, move, enable, and default controls; show TMS fields only for TMS and WMTS fields only for WMTS. Save through repository. Retain pending edits and show Chinese warning when validation or SaveGame write fails.

- [ ] **Step 4: Verify and commit.**

Run: UnrealEditor-Cmd.exe cesium_dis.uproject -ExecCmds="Automation RunTests cesium_dis.UI.MapSelection; Quit" -unattended -nop4

Run: git add Source/cesium_dis/DIS/UI/SCesiumDISMapSelection.* Source/cesium_dis/DIS/UI/CesiumDISMainMenuTypes.h Source/cesium_dis/DIS/UI/SCesiumDISMainMenu.* Source/cesium_dis/Private/Tests/CesiumDISMapSelectionTests.cpp

Run: git commit -m "feat: add Chinese map selection UI"

### Task 9: Coordinate levels and display warmup progress

**Files:**
- Create: Source/cesium_dis/DIS/UI/SCesiumDISCameraWarmupOverlay.h
- Create: Source/cesium_dis/DIS/UI/SCesiumDISCameraWarmupOverlay.cpp
- Create: Source/cesium_dis/DIS/Core/CesiumDISStartupCoordinator.h
- Create: Source/cesium_dis/DIS/Core/CesiumDISStartupCoordinator.cpp
- Create: Source/cesium_dis/Private/Tests/CesiumDISStartupCoordinatorTests.cpp

- [ ] **Step 1: Test travel and isolation decisions with factories.**

Assert Game opens /Game/Main and enables existing manager only after map runtime success. Assert Camera opens /Game/CameraMode and never creates DIS manager, HUD, entity manager, or game input bindings. Assert invalid request returns /Game/MapSelection.

- [ ] **Step 2: Implement coordinator and progress overlay.**

The selection level creates SCesiumDISMapSelection. Game and camera entries consume the request once, resolve profile, create runtime, then choose game workflow or warmer. Overlay binds Chinese stage, percent, error, cancellation, and 返回地图选择. Cancellation shuts runtime down, unregisters readiness provider, and travels back.

- [ ] **Step 3: Verify and commit.**

Run: UnrealEditor-Cmd.exe cesium_dis.uproject -ExecCmds="Automation RunTests cesium_dis.Core.StartupCoordinator; Quit" -unattended -nop4

Run: git add Source/cesium_dis/DIS/UI/SCesiumDISCameraWarmupOverlay.* Source/cesium_dis/DIS/Core/CesiumDISStartupCoordinator.* Source/cesium_dis/Private/Tests/CesiumDISStartupCoordinatorTests.cpp

Run: git commit -m "feat: launch isolated map modes"

### Task 10: Create levels, change startup map, and run final verification

**Files:**
- Create: Content/MapSelection.umap
- Create: Content/CameraMode.umap
- Modify: Content/Main.umap
- Modify: Config/DefaultEngine.ini

- [ ] **Step 1: Create level assets in Unreal Editor.**

MapSelection contains PlayerStart and only startup coordinator in selection mode. CameraMode contains PlayerStart and coordinator in camera mode; it must contain no ACesiumDISDemoManager, DIS actor, HUD, manually authored Cesium tileset, or entity actor. Main receives coordinator game entry before existing manager starts, and duplicate authored map layers are removed.

- [ ] **Step 2: Change map defaults.**

~~~ini
[/Script/EngineSettings.GameMapsSettings]
GameDefaultMap=/Game/MapSelection.MapSelection
EditorStartupMap=/Game/MapSelection.MapSelection
GlobalDefaultGameMode=/Script/cesium_dis.CesiumDISGameMode
~~~

- [ ] **Step 3: Execute end-to-end checks.**

1. Configure local terrain and TMS, restart editor, and confirm the profile persists.
2. Confirm all user-facing UI is simplified Chinese.
3. Enter game mode and confirm existing DIS/HUD remains available.
4. Enter camera mode and confirm no DIS/HUD/entities appear.
5. Query GET /camera/status during warming.
6. Confirm POST /capture returns 503 warming_up before ready and image bytes after ready.
7. Cancel warming and confirm travel returns to selection without retained runtime actors.

- [ ] **Step 4: Run regression build and suite.**

Run: UnrealEditor-Cmd.exe cesium_dis.uproject -ExecCmds="Automation RunTests cesium_dis; Quit" -unattended -nop4

Expected: zero automation failures.

Run: Build.bat cesium_disEditor Win64 Development cesium_dis.uproject -NoHotReload

Expected: exit code 0 with no compile or link errors.

- [ ] **Step 5: Commit assets and final verified fixes.**

Run: git add Content/MapSelection.umap Content/CameraMode.umap Content/Main.umap Config/DefaultEngine.ini

Run: git commit -m "feat: add map selection and camera levels"

Run: git diff main...HEAD --check

Expected: no whitespace errors and no generated output left unstaged.
