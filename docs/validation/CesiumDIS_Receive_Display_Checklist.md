# Cesium DIS Receive/Display PIE Checklist

Use this checklist after a successful `cesium_disEditor` build to validate behavior that automation tests cannot cover reliably in headless mode.

## Setup

- [ ] Open the main Cesium DIS demo level in the editor.
- [ ] Start PIE with the options/status/entity panels visible.
- [ ] Confirm the options panel shows receive address `0.0.0.0`, port `3001`, and exercise ID `1` unless deliberately overridden.
- [ ] Click **Start Capture** and confirm the status panel reports an open receive socket.

## Entity Receive

- [ ] Send or replay Entity State PDUs on UDP `3001` with exercise ID `1`.
- [ ] Confirm a new entity appears for F16, SU33, SA6, M1973, or Soldier EntityType values from `Config/DefaultGame.ini`.
- [ ] Confirm unknown EntityTypes still spawn with the fallback visual and produce a warning instead of failing silently.
- [ ] Stop the sender and confirm entities time out according to `EntityTimeoutSeconds`.

## Panels And Input

- [ ] Click inside each Slate panel and confirm the map/camera does not receive that click.
- [ ] Click outside the panels and confirm map/camera input still works.
- [ ] Confirm the mouse cursor remains visible while any panel is open.
- [ ] Use **Clear Entities** and confirm the list, selected panel, and tracked entities reset cleanly.

## Selection And Camera

- [ ] Use **Select Next Entity** to cycle through multiple tracked entities.
- [ ] Use **Lock Selected Entity** and confirm the selected actor becomes the view target.
- [ ] Cycle through Direct View, Local Orbit, and World Orbit; confirm each produces a distinct camera placement.
- [ ] In Local Orbit, hold right mouse and move the mouse to orbit; use mouse wheel to zoom.
- [ ] Use **Free View** and confirm the camera returns to the previous free-flying view target.
- [ ] Remove or time out the selected entity and confirm the camera state falls back safely.

## HUD Data

- [ ] Confirm selected entity details include DIS ID, Force ID text, EntityType, movement mode, speed, heading/pitch/roll, velocity vector, and ECEF summary.
- [ ] Confirm zero or invalid ECEF displays as `N/A` rather than a misleading coordinate.
- [ ] Confirm `Last PDU` age increases between packets and resets after a new packet.

## Visualization Settings

- [ ] Set `Visualization.bShowLabels=False` in config or defaults and confirm spawned entity labels are hidden.
- [ ] Set `Visualization.bShowLabels=True` and confirm labels are visible again on newly spawned entities.
- [ ] Set `Visualization.bShowTrails=True` and confirm each entity accumulates capped ECEF trail history internally.
- [ ] Set `Visualization.MaxTrailPointsPerEntity` to a small value and confirm trail history is capped.

## Logs

- [ ] Confirm visual mapping validation warnings only report intentional missing assets or duplicate mappings.
- [ ] Confirm no new `CesiumDISDemoManager` warnings appear while receiving valid PDUs.
- [ ] Note any unrelated CesiumRuntime startup warnings separately from DIS receive/display validation.
