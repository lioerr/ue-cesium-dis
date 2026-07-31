# Timed Taipei Camera Capture Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a Node.js command-line tool that captures a Taipei camera route every five seconds and writes each image to `tools/camrea-output`.

**Architecture:** A dependency-free CommonJS tool exports pure parsing, route, pose, request, and scheduling helpers for `node:test`. Its executable path serializes calls to `/capture`, writes successful image buffers, and advances the route only after saving the image.

**Tech Stack:** Node.js built-in `http`, `fs`, `path`, and `node:test`.

---

### Task 1: Test And Implement Route Defaults

**Files:**
- Create: `tools/camera_timed_capture.test.js`
- Create: `tools/camera_timed_capture.js`

- [ ] **Step 1: Write the failing default-options test**

```js
const test = require('node:test');
const assert = require('node:assert/strict');
const path = require('node:path');
const { parseArgs } = require('./camera_timed_capture');

test('uses the requested Taipei timed capture defaults', () => {
  const options = parseArgs([]);
  assert.deepEqual(options, {
    url: 'http://127.0.0.1:8787/capture', intervalMs: 5000,
    lat: 25.0330, lon: 121.5654, alt: 3000, stepEastMeters: 500,
    heading: 90, pitch: -60, roll: 0, format: 'png',
    out: path.join(__dirname, 'camrea-output'),
  });
});
```

- [ ] **Step 2: Verify it fails**

Run: `node --test tools/camera_timed_capture.test.js`

Expected: FAIL with `Cannot find module './camera_timed_capture'`.

- [ ] **Step 3: Add `parseArgs` and its minimal command-line parser**

```js
function parseArgs(argv) {
  const options = { url: 'http://127.0.0.1:8787/capture', intervalMs: 5000,
    lat: 25.0330, lon: 121.5654, alt: 3000, stepEastMeters: 500,
    heading: 90, pitch: -60, roll: 0, format: 'png',
    out: path.join(__dirname, 'camrea-output') };
  // Parse --url, --interval, --lat, --lon, --alt, --step-east,
  // --heading, --pitch, --roll, --format and --out.
  return options;
}
module.exports = { parseArgs };
```

- [ ] **Step 4: Verify the default test passes**

Run: `node --test tools/camera_timed_capture.test.js`

Expected: PASS with one test.

- [ ] **Step 5: Write, fail, implement, and pass the eastward longitude calculation**

```js
const { longitudeAtEastOffset } = require('./camera_timed_capture');
test('moves 500 metres east by increasing Taipei longitude', () => {
  const longitude = longitudeAtEastOffset(25.0330, 121.5654, 500);
  assert.ok(Math.abs(longitude - 121.57036) < 0.0001);
});
```

Run before implementation: `node --test tools/camera_timed_capture.test.js`

Expected: FAIL because `longitudeAtEastOffset` is unavailable.

Implement:

```js
function longitudeAtEastOffset(latitudeDegrees, longitudeDegrees, eastMeters) {
  const latitude = latitudeDegrees * Math.PI / 180;
  const a = 6378137;
  const e2 = 6.69437999014e-3;
  const sinLatitude = Math.sin(latitude);
  const radius = a / Math.sqrt(1 - e2 * sinLatitude * sinLatitude);
  return longitudeDegrees + eastMeters / (radius * Math.cos(latitude)) * 180 / Math.PI;
}
```

Run after implementation: `node --test tools/camera_timed_capture.test.js`

Expected: PASS with two tests.

### Task 2: Test And Implement Pose And Request Body

**Files:**
- Modify: `tools/camera_timed_capture.js`
- Modify: `tools/camera_timed_capture.test.js`

- [ ] **Step 1: Write the failing pose/body test**

```js
const { buildCaptureBody } = require('./camera_timed_capture');
test('uses a normalized east-heading downward-looking pose at the second step', () => {
  const body = buildCaptureBody(parseArgs([]), 2);
  assert.equal(body.lat, 25.0330);
  assert.equal(body.alt, 3000);
  assert.equal(body.format, 'png');
  assert.ok(Math.abs(body.lon - 121.57532) < 0.0001);
  assert.ok(Math.abs(Math.hypot(body.quat.w, body.quat.x, body.quat.y, body.quat.z) - 1) < 1e-12);
});
```

- [ ] **Step 2: Verify it fails**

Run: `node --test tools/camera_timed_capture.test.js`

Expected: FAIL because `buildCaptureBody` is unavailable.

- [ ] **Step 3: Implement `quaternionFromHeadingPitchRoll` and `buildCaptureBody`**

Use ENU yaw `90 - heading`, convert yaw/pitch/roll to a normalized `{ w, x, y, z }` quaternion, and build a body with `lat`, calculated `lon`, `alt`, `quat`, and `format`.

- [ ] **Step 4: Verify all pure-function tests pass**

Run: `node --test tools/camera_timed_capture.test.js`

Expected: PASS with three tests.

### Task 3: Test And Implement Serialized HTTP Capture

**Files:**
- Modify: `tools/camera_timed_capture.js`
- Modify: `tools/camera_timed_capture.test.js`

- [ ] **Step 1: Write the failing failure-retry test**

```js
const { createCaptureLoop } = require('./camera_timed_capture');
test('does not advance after a failed capture', async () => {
  const loop = createCaptureLoop(parseArgs([]), {
    request: async () => ({ statusCode: 503, headers: {}, body: Buffer.from('{}') }),
    writeFile: () => assert.fail('must not save an error response'),
    error: () => {}, log: () => {},
  });
  await loop.runOnce();
  assert.equal(loop.index, 0);
});
```

- [ ] **Step 2: Verify it fails**

Run: `node --test tools/camera_timed_capture.test.js`

Expected: FAIL because `createCaptureLoop` is unavailable.

- [ ] **Step 3: Implement `postCapture`, image extension selection, and `createCaptureLoop`**

`postCapture` uses `http.request` with a JSON `POST`; `createCaptureLoop.runOnce` logs non-200 bodies, saves successful buffers under `capture_<ISO timestamp>_<index>.<ext>`, and increments `index` only after `writeFile` completes.

- [ ] **Step 4: Add the CLI entry point**

Create `tools/camrea-output` recursively, run a capture, then schedule the next one with `setTimeout` after `intervalMs`. On `SIGINT`, prevent another timer from being created after the active request completes. Add `--help` describing every supported override.

- [ ] **Step 5: Verify tests and CLI help**

Run: `node --test tools/camera_timed_capture.test.js`

Expected: PASS with all tests.

Run: `node tools/camera_timed_capture.js --help`

Expected: exit code `0`, including `--interval`, `--step-east`, `--heading`, and `--pitch`.

- [ ] **Step 6: Commit the tool**

Run: `git add tools/camera_timed_capture.js tools/camera_timed_capture.test.js && git commit -m "feat: add timed camera capture tool"`
