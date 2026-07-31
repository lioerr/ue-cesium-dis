# Timed Taipei Camera Capture Design

## Goal

Provide a standalone Node.js tool that periodically calls the running camera-mode
capture HTTP service and stores each returned image locally.

## Interface

The new `tools/camera_timed_capture.js` script uses only Node.js built-in modules.
It sends `POST http://127.0.0.1:8787/capture` every five seconds after the prior
request has completed. It accepts optional command-line overrides for the service
URL, output directory, interval, image format, camera position, heading, pitch,
and image dimensions.

Default route:

- Initial position: Taipei (`25.0330`, `121.5654`) at an ellipsoid altitude of
  `3000` metres.
- Movement: each successful request advances the next position 500 metres east.
  Latitude remains constant and longitude is incremented using the WGS-84 local
  east-west radius at that latitude.
- Orientation: heading `90` degrees clockwise from north, pitch `-60` degrees,
  and roll `0`. The script converts this heading/pitch/roll value into the ENU
  quaternion required by `/capture`.
- Format: PNG.
- Output directory: `tools/camrea-output` (spelling retained from the requested
  directory name).

## Request And Scheduling

Each request contains the calculated latitude, longitude, altitude, ENU
quaternion, and requested image format. A new cycle begins five seconds after
the previous request resolves or rejects; this deliberately serializes calls,
because the service allows only one capture at a time and otherwise returns
`429 capture busy`.

The filename is `capture_YYYY-MM-DDTHH-mm-ss-SSSZ_index.png`. The sequence index
makes names unique even if clock precision is insufficient.

## Errors And Shutdown

The script writes HTTP status and JSON/text error bodies to stderr, retains the
same position after a failed request, and continues at the next interval. In
particular, `503` while camera-mode tiles are warming up is retried without
skipping a 500m step. `Ctrl+C` stops future scheduling after the active request
settles.

## Testing

Node's built-in `node:test` runner will cover command-line default parsing,
eastward longitude calculation, heading/pitch to quaternion conversion, and the
serialized scheduling rule. Tests will precede the production script.
