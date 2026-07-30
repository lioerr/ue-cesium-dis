# Map Selection and Camera Preload Design

**Date:** 2026-07-30

## Goal

Replace the startup configuration menu with a map-selection home screen. A user
selects a configured map and then enters either the existing game experience or
a lightweight camera-serving experience. All editable configuration persists
per user. Camera mode must warm the configured map before it accepts capture
requests.

## Scope

- Add a map-selection startup level and retain the current configuration UI as
  a settings panel opened from a top-left button.
- Persist user-editable operational settings and ordered map definitions.
- Support local TMS imagery described by `tilemapresource.xml` and WMTS imagery.
- Support a local Cesium quantized-mesh terrain `layer.json` per map.
- Enter the existing `Main.umap` for game mode; enter a dedicated clean level
  for camera mode.
- Warm camera-mode map coverage and expose readiness and progress through the
  camera HTTP service.

## Non-goals

- No DIS receiver, tactical HUD, entity spawning, or existing game interaction
  starts in camera mode.
- No automatic map thumbnail generation in the first release.
- No generic downloader that exhaustively mirrors a TMS, WMTS, or terrain tree.
- No Cesium ion, URL-template, WMS, or WMTS Capabilities discovery in the first
  release.

## Existing State

The only project map is `Content/Main.umap`. `ACesiumDISDemoManager` currently
creates the full-screen `SCesiumDISMainMenu` at startup and owns DIS, HUD, and
interactive game behavior. The current map-source prototype is
`FCesiumDISTerrainImageryConfig`, which reads and writes a separate JSON file
under `Saved/.../CesiumDIS/terrain_imagery.json`; it is not yet applied to a
Cesium tileset. `UCesiumDISSettings` stores packaged defaults in
`DefaultGame.ini`.

## Architecture

### Levels and session handoff

Create `MapSelection.umap` as the project startup level. It hosts a Slate map
selection widget and does not load map tiles. Selecting a map writes a small,
transient launch request to a `UGameInstanceSubsystem`:

```
MapSelection -> selected map ID + requested mode -> MapSessionSubsystem
    game mode   -> Main.umap       -> map runtime + current DIS/HUD workflow
    camera mode -> CameraMode.umap -> map runtime + camera HTTP + warmer only
```

`Main.umap` remains the game-mode level. `CameraMode.umap` is a new clean level
that contains no `ACesiumDISDemoManager`, DIS receiver, HUD, entity actor, or
game input bindings. Both run levels create a shared `ACesiumDISMapRuntime`
actor from the selected map definition. It owns the runtime
`ACesium3DTileset` and its raster overlay component so map sources are not
duplicated into per-map `.umap` files.

Game mode initializes the map runtime before enabling the existing gameplay
manager. Camera mode initializes the map runtime, camera HTTP subsystem, and
warmer only. A missing or invalid launch request returns to map selection with
a user-visible error.

### Home and settings UI

The home screen lists enabled maps with name, imagery type, coverage summary,
and default marker. No thumbnail is required. Selecting a row reveals the two
commands, Game Mode and Camera Mode, plus Back navigation.

The top-left settings button opens the current `SCesiumDISMainMenu` as an
overlay. Existing Network, Camera, Visual, and Aircraft Camera categories
remain. A Maps category provides add, edit, delete, reorder, enable, and set
default operations. The default map is preselected on first opening the home
screen but never bypasses mode selection. If no enabled map exists, the home
screen opens settings instead of showing an unusable selection list.

All user-visible Slate text is Simplified Chinese, including map selection,
mode commands, settings categories, loading stages, empty states, validation
errors, and cancellation. HTTP paths and JSON field names remain stable English
machine contracts; the optional human-readable error message is Chinese.

## Persistence

Create a versioned `UCesiumDISUserConfigSaveGame`, saved in the standard UE
slot `CesiumDISUserConfig`, producing
`Saved/SaveGames/CesiumDISUserConfig.sav`.

This SaveGame is the source of truth for all runtime-editable configuration. It
contains UPROPERTY-backed serializable structures for:

- network, camera, visualization, and aircraft-camera settings currently
  exposed by the menu;
- an ordered `Maps` array;
- default map ID and schema version.

`UCesiumDISSettings` remains the immutable release default. On first load with
no SaveGame, the repository copies those defaults, imports the legacy
`terrain_imagery.json` into one map when valid, and saves the new slot. The old
file is retained; migration never deletes user data. Unsupported future schema
versions fail closed with an actionable error rather than overwriting the slot.

### Map definition

Each map has a persistent GUID, display name, enabled flag, and optional
default marker. A map requires the following sources:

- Terrain: a local quantized-mesh `layer.json` URL or file path.
- Imagery TMS: local `tilemapresource.xml`. The parser reads title, BoundingBox,
  tile size, format, and available TileSets. Runtime converts the metadata path
  to the TMS base URL used by `UCesiumTileMapServiceRasterOverlay` and leaves
  `bSpecifyZoomLevels` false so Cesium also determines supported zoom levels.
- Imagery WMTS: BaseUrl, Layer, Style, Format, TileMatrixSetID, plus an optional
  matrix-label prefix or explicit labels. WMTS also requires a manually entered
  geographic coverage rectangle in the first release.

TMS-derived bounds and maximum level populate the map's defaults. An optional
explicit coverage rectangle can override those values. Map validation rejects
empty names, duplicate IDs, missing terrain, unreadable or malformed TMS XML,
and incomplete WMTS parameters. Deleting the default map selects the first
remaining enabled map, or clears the default when none remain.

## Camera-mode Warming

### Contract

Camera mode does not promise that every possible source tile at every possible
LOD is permanently resident. Cesium is a streaming renderer with bounded CPU
and GPU caches, and a TMS/WMTS coverage can be arbitrarily large. The supported
promise is:

> Every configured warm-up view has been rendered at the configured target
> screen-space error and remained stable for the configured settle window.

Requests outside that coverage or requiring finer detail may stream additional
tiles normally. Cache eviction can require a later reload. The map definition
therefore stores a coverage rectangle, target screen-space error, sampling grid
density, settle duration, concurrent-load cap, and cache budget.

### Algorithm

1. Create the selected terrain tileset and activate either TMS or WMTS raster
   overlay. Apply cache budgets, `MaximumSimultaneousTileLoads`, target
   `MaximumScreenSpaceError`, and Cesium ancestor/sibling preload settings.
2. Create a hidden capture camera and generate overlapping sample views across
   the coverage rectangle. The camera height, field of view, and grid density
   are derived from the configured target capture resolution.
3. Render each sample view. Wait until `ACesium3DTileset::GetLoadProgress()` is
   100 percent and tile activity is unchanged for the settle window. Render at
   least one additional frame before advancing.
4. Aggregate completed samples into a monotonic progress value with stages:
   initializing, warming, settling, ready. Cancellation tears down the runtime
   map and returns to map selection.
5. Mark the session ready only after every sample passes this predicate.

`ACesium3DTileset::OnTilesetLoaded` is useful as a coarse tileset-ready signal,
but is not the completion criterion because it is not scoped to a particular
camera view. A lifecycle receiver can observe tile load and visibility changes
for diagnostics. It also cannot independently prove that an imagery overlay
texture is ready. The completion predicate intentionally combines the selected
camera, tileset load progress, a no-change settle period, and a final render.

## Camera HTTP Behavior

Camera HTTP starts immediately after the camera-mode map runtime begins.

- `GET /camera/status` returns mode, map ID, map name, stage, progress, and
  optional failure message.
- `POST /capture` returns HTTP 503 with `{ "status": "warming_up", "progress":
  number, "stage": string }` until the warming contract is satisfied.
- Once ready, capture follows the current request handling path. A request that
  moves outside warmed coverage is allowed, but may incur regular Cesium
  streaming delay.
- Invalid map data, terrain failure, imagery failure, cancellation, and timeout
  produce distinct errors in the status response and capture response.

## Error Handling

- Never open a run level for an unknown, disabled, or invalid map ID.
- Keep the selected source configuration unchanged if validation or save fails.
- Display the path or WMTS field that failed validation without exposing
  credentials.
- Treat a load stall as a timeout, not completion. Offer return to selection.
- Preserve the old SaveGame when a migrated or edited document cannot be saved.

## Verification

Automated tests cover SaveGame round trips, schema migration, map validation,
TMS XML parsing, WMTS component translation, default-map behavior, and
warm-up-state transitions. Integration tests verify that game mode starts the
current DIS/HUD flow and camera mode does not. HTTP tests verify status,
warming 503 responses, and ready capture behavior. A manual test uses a local
TMS `tilemapresource.xml` and local terrain `layer.json` to inspect progress,
coverage changes, cancellation, and image sharpness after ready.

## References

- Cesium [ACesium3DTileset API](https://cesium.com/learn/cesium-unreal/ref-doc/classACesium3DTileset.html): load progress, completion delegate, screen-space error, and preload controls.
- Cesium [TMS raster overlay API](https://cesium.com/learn/cesium-unreal/ref-doc/classUCesiumTileMapServiceRasterOverlay.html): base URL and automatic zoom-level detection from `tilemapresource.xml`.
- Cesium [WMTS raster overlay API](https://cesium.com/learn/cesium-unreal/ref-doc/classUCesiumWebMapTileServiceRasterOverlay.html): BaseUrl, Layer, Style, Format, and TileMatrixSet fields.
- Cesium [tileset lifecycle receiver API](https://cesium.com/learn/cesium-unreal/ref-doc/classICesium3DTilesetLifecycleEventReceiver.html): tile load, visibility, and unload callbacks.
