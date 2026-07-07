# Cesium DIS Demo Refactor Design

Date: 2026-07-07

## Goal

Refactor the current Unreal/Cesium/DIS project into a Cesium-based DIS visualization demo similar in purpose to the Cesium GRILL article: present a startup DIS Options panel, receive DIS Entity State traffic after the user starts capture, visualize entities on the Cesium globe, use GRILL/OpenDIS dead reckoning for smooth movement, and provide runtime status/configuration feedback.

The first version should prioritize a working article-style demonstration over a full equipment-library system. It should reuse GRILL DIS capabilities as much as practical and avoid rebuilding protocol parsing, dead reckoning, or generic DIS entity lifecycle features already present in the plugin.

## Current Context

The current project uses:

- `CesiumForUnreal`
- `GRILLDISForUnreal`
- Project code under `Source/cesium_dis/DIS`
- Existing `DISVisualizationManager` and `DISSmoothEntityActor`
- `tools/dis_flight_simulator.py`, which sends Entity State PDUs at configurable rates

The current project already references GRILL types such as `UPDUProcessor`, `UUDPSubsystem`, `FEntityStatePDU`, and `FEntityID`. Local parser/type files (`DISTypes.h`, `DISPduParser.h`, `DISPduParser.cpp`) are empty and should not become the foundation for a custom protocol stack.

The reference project at `D:\script\UnrealProject\cesium2` contains useful upper-layer patterns, including equipment actors, runtime GLB loading, equipment factories, orbit camera controls, and a simulator script. Its lower-level custom UDP/DIS parser should not be copied into this project because GRILL already provides that layer.

## GRILL Capabilities To Reuse

The installed GRILL plugin exposes several relevant runtime pieces:

- `UUDPSubsystem` for UDP receive/send sockets.
- `UPDUProcessor` for parsing DIS packets and broadcasting PDU events.
- `ADISGameManager` for level-placed DIS entity management, socket setup, and entity mapping.
- `UDISReceiveComponent` for per-entity PDU handling, dead reckoning, smoothing, timeout, ground clamping, and PDU events.
- `UDeadReckoning_BPFL::DeadReckoning` for DIS-standard dead reckoning algorithms.

Supported dead reckoning algorithms include `Static`, `FPW`, `RPW`, `RVW`, `FVW`, `FPB`, `RPB`, `RVB`, and `FVB`.

GRILL does not appear to provide a full runtime UI/HUD for network configuration or entity monitoring. It has an editor module, Details-panel configuration support, and demo/documentation visuals. The Cesium article states that demo widget visuals are not part of the plugin. This project must therefore provide its own runtime DIS Options panel.

## Selected Approach

Use a GRILL-led protocol and entity-state layer with a Cesium-specific visualization layer.

The project should keep GRILL responsible for UDP, PDU parsing, DIS entity state, dead reckoning, and smoothing. Project code should focus on Cesium placement, actor visuals, model/profile selection, HUD status, camera/demo usability, and project-specific behavior.

This avoids duplicating OpenDIS logic while still giving the project control over Cesium GlobeAnchor placement and presentation.

## Architecture

### `ACesiumDISDemoManager`

Level-placed actor and primary demo entry point.

Responsibilities:

- Configure UDP receive settings, exercise/site/application filters, movement mode, entity timeout, HUD behavior, and visual profiles.
- Open/close GRILL receive sockets through `UUDPSubsystem` or delegate to GRILL manager patterns where appropriate.
- Subscribe to `UPDUProcessor` events for relevant PDU types.
- Maintain `TMap<FEntityID, ACesiumDISEntityActor*>` for active visualized entities.
- Spawn entities on first valid Entity State PDU.
- Forward subsequent Entity State / Entity State Update traffic to the entity's GRILL receive component.
- Remove entities on Remove Entity PDU, deactivated appearance, or timeout.
- Provide HUD data such as port, entity count, last PDU time, movement mode, and selected/focused entity.

It should not implement dead reckoning math, custom packet parsing, or detailed model behavior.

### `ACesiumDISEntityActor`

Single DIS entity visualization actor.

Responsibilities:

- Own a `UCesiumGlobeAnchorComponent` for ECEF placement.
- Own or integrate a `UDISReceiveComponent` for GRILL PDU handling and dead reckoning events.
- Own visual components: model mesh or fallback mesh, label text, and optional debug indicators.
- Initialize from the first `FEntityStatePDU`.
- Apply visual profile settings.
- Listen to `UDISReceiveComponent` events such as `OnReceivedEntityStatePDU`, `OnDeadReckoningUpdate`, and `OnReceivedEntityStateUpdatePDU`.
- Convert the selected PDU state into Cesium GlobeAnchor position and East-South-Up rotation.
- Apply jump protection and invalid-state handling without replacing GRILL dead reckoning.

### `FCesiumDISVisualProfile`

Lightweight mapping structure for display selection.

Fields should include:

- Marking pattern or exact marking.
- Entity type filter.
- Static mesh or GLB path reference.
- Fallback mesh selection.
- Scale.
- Label offset.
- Force color override.

The first version should include a built-in F22/default profile and leave a clear extension point for later integration with `cesium2` equipment assets and runtime GLB loading.

### State Conversion

State conversion may begin inside `ACesiumDISEntityActor`. If it grows, extract it to a small helper or function library.

Responsibilities:

- Validate PDU position/orientation values.
- Convert DIS ECEF location to `UCesiumGlobeAnchorComponent::MoveToEarthCenteredEarthFixedPosition`.
- Convert DIS Psi/Theta/Phi radians into Cesium East-South-Up rotation.
- Detect obviously invalid jumps or non-finite values.

### Runtime DIS Options And Status UI

Provide a startup DIS Options panel because GRILL does not provide a complete runtime configuration UI.

Startup behavior:

- Show the DIS Options panel when Play begins.
- Render the DIS Options panel as a centered, semi-transparent rectangular modal with a subtle dark backdrop so configuration clearly reads as the startup state.
- Do not start UDP receive capture until the user clicks `Start Capture`.
- Use the panel values to configure receive address, receive port, exercise ID, movement mode, entity timeout, and status overlay visibility.
- After `Start Capture`, start the GRILL UDP receive socket, hide or collapse the options panel, and show a compact runtime status overlay.
- Provide an `Open DIS Options` button in the compact runtime status overlay so the user can reopen the centered configuration panel while PIE is running.
- Provide a close button on the modal itself so users can dismiss the panel without changing capture state.

First-version DIS Options fields:

- Receive IP, default `0.0.0.0`.
- Receive Port, default `3001`.
- Exercise ID, default `1`.
- Movement Mode: `RawPDU`, `DeadReckoning`, or `DeadReckoningSmoothed`.
- Entity Timeout seconds.
- Show Status Overlay toggle.

Runtime status fields:

- Receive IP/port.
- Socket/listening status.
- Entity count.
- Last PDU time / simple PDU rate indicator.
- Movement mode.
- Selected/focused entity ID and marking.
- Recent warning state such as fallback visual, invalid PDU, or Cesium not ready.

DIS Entities runtime panel:

- After capture starts, keep a military-style `DIS 实体列表` panel visible in the lower-right corner.
- Use a serious command-terminal visual style: dark gray background, tactical green text, amber selection/warning accents, rectangular borders, compact rows, and Chinese UI labels.
- Runtime panels must be substantially opaque and must consume mouse input over their full bounds so clicks, drags, and wheel events do not pass through to the Cesium globe or viewport controls.
- List active entities with marking, DIS Entity ID, force, platform/domain hint, speed, movement mode, and seconds since last update.
- Keep a selected-entity indicator in the list and provide controls for `选择下一个`, `锁定单位`, `自由视角`, and `聚焦单位`.
- Show `选中单位详情` in the lower-left corner once an entity is selected.
- Detail fields should include DIS Entity ID, Force ID, Marking, Entity Type, position, velocity vector, speed, heading/pitch/roll, dead reckoning mode, ECEF position, and last PDU age.
- Technical DIS field names may appear after Chinese labels when helpful, such as `Entity Type`, `Marking`, `ECEF`, and `PDU`.

Reference-informed behavior from `DISForUnrealExample-ue5`:

- The GRILL example uses project settings / `DefaultGame.ini` `DISClassMappings` to map DIS `EntityType` values to Blueprint entity classes. The first Cesium demo version should keep the current lightweight visual profile system, but the HUD should display the raw `EntityType` tuple so later asset mapping can be aligned with GRILL's example style.
- The example exposes a camera switching input (`SwitchCamera`) largely through Blueprint/game mode setup. This project should provide C++ HUD buttons for equivalent demo behavior: select next entity, lock view to selected entity, return to free view, and focus selected entity.
- Each Cesium DIS entity may own a follow camera so Unreal `SetViewTargetWithBlend` can lock the user view to a moving DIS unit without relying on external Blueprint camera assets.
- HUD panels should behave like the example project's UMG widgets: visible UI areas are interaction boundaries, not transparent overlays that allow accidental map clicks behind them.
- Core behavior should remain C++-owned. Example project UMG/GameMode/PlayerController blueprints are references for behavior and appearance, not the primary implementation path.
- Example project content assets may be reused for models, materials, fonts, images, and entity resources. C++ code should read or mirror the example `DISRuntimeSettings` mappings instead of hard-coding only one F22 fallback.
- Imported example configuration values include `ExerciseID`, `SiteID`, `ApplicationID`, auto send/receive defaults, and `DISClassMappings` for common air and ground entities.

Runtime actions:

- Start capture.
- Start/stop/restart receive socket.
- Change port.
- Clear entities.
- Focus first or selected entity.

The UI should not own protocol behavior. It should call Manager methods and render Manager state. The panel is a demo-level UX layer, not a replacement for GRILL's socket, PDU, or dead reckoning systems.

## Movement Modes

Expose movement behavior as a configurable enum:

- `RawPDU`: use latest PDU directly. Useful for debugging.
- `DeadReckoning`: use GRILL dead reckoning output.
- `DeadReckoningSmoothed`: default. Use GRILL dead reckoning plus GRILL smoothing, with only light Cesium-side jump protection.

The project should not hand-roll a replacement extrapolation algorithm. GRILL/OpenDIS dead reckoning is the protocol-authoritative path.

## Data Flow

1. `ACesiumDISDemoManager` shows the DIS Options panel when Play begins.
2. User configures receive settings and clicks `Start Capture`.
3. `ACesiumDISDemoManager` starts listening through GRILL networking.
4. `UPDUProcessor` parses incoming bytes into PDU structs.
5. Manager receives `FEntityStatePDU` events.
6. Manager finds or spawns the matching `ACesiumDISEntityActor` keyed by `FEntityID`.
7. Manager forwards the PDU to the entity actor.
8. Entity actor uses GRILL/OpenDIS dead reckoning output and applies the resulting ECEF position/orientation to Cesium GlobeAnchor.
9. Runtime status overlay reads Manager/entity state and displays current demo status.

## Error Handling

Network errors:

- Socket failures should be logged and shown in HUD.
- Manager remains alive and allows retry.
- Unknown or malformed PDU handling should rely primarily on GRILL logging, with high-level HUD status if available.

Entity errors:

- Invalid `EntityID` or invalid ECEF values should prevent unsafe movement.
- Unknown `Marking` or `EntityType` should use the default visual profile and mark the entity as fallback.
- Entity deactivation or Remove Entity PDU should destroy and unregister the actor.

Movement errors:

- Unsupported dead reckoning should fall back to latest valid PDU.
- Non-finite values should be ignored.
- Extremely large jumps should be handled according to configuration: discard, clamp/limit, or force reset.

Cesium/model errors:

- Missing Cesium readiness should prevent transform updates and show `CesiumNotReady`.
- Model load failure should fall back to a visible mesh and label.

## Testing And Verification

Verification should include:

1. Compile the Unreal project and ensure module dependencies are correct.
2. Run `tools/dis_flight_simulator.py` at 20Hz and confirm F22 entity spawn, movement, label, and HUD status.
3. Test 1Hz, 5Hz, and 20Hz update rates to confirm dead reckoning fills motion between packets.
4. Stop the simulator and confirm configured timeout or freeze behavior.
5. Send multiple entity IDs and markings to validate multi-entity creation and fallback profiles.
6. Check Unreal logs for repeated errors or per-frame log spam.

## Out Of Scope For First Version

- Full `cesium2` equipment library migration.
- Complete ArmsRoot metadata scanning and model registry.
- Full runtime editor-like networking UI.
- Fire, Detonation, Designator, Electromagnetic Emissions visual effects beyond basic logging/status.
- Replacing GRILL/OpenDIS parsing or dead reckoning.

## Open Implementation Notes

- Prefer reusing `UDISReceiveComponent` directly if it can be cleanly integrated with Cesium GlobeAnchor updates.
- Avoid relying on `ApplyToOwner` if it conflicts with Cesium GlobeAnchor placement; use component events to update GlobeAnchor instead.
- Keep the first profile system small. Add full equipment-library integration only after the demo pipeline is stable.
- Preserve existing user map/content assets unless a later implementation step explicitly requires migration.
