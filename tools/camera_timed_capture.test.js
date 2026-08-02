const test = require('node:test');
const assert = require('node:assert/strict');
const path = require('node:path');

const { buildCaptureBody, createCaptureLoop, parseArgs } = require('./camera_timed_capture');

test('uses the requested Taipei timed capture defaults', () => {
	const options = parseArgs([]);

	assert.deepEqual(options, {
		url: 'http://127.0.0.1:8787/capture',
		intervalMs: 5000,
		lat: 25.0330,
		lon: 121.5654,
		alt: 10000,
		stepEastMeters: 500,
		heading: 0,
		pitch: -90,
		roll: 0,
		format: 'png',
		out: path.join(__dirname, 'camrea-output'),
	});
});

const { longitudeAtEastOffset, quaternionFromHeadingPitchRoll } = require('./camera_timed_capture');

test('moves 500 metres east by increasing Taipei longitude', () => {
	const longitude = longitudeAtEastOffset(25.0330, 121.5654, 500);

	assert.ok(Math.abs(longitude - 121.57036) < 0.0001);
});

test('builds a normalized downward-looking eastward camera request', () => {
	const body = buildCaptureBody(parseArgs([]), 2);

	assert.equal(body.lat, 25.0330);
	assert.equal(body.alt, 10000);
	assert.equal(body.format, 'png');
	assert.ok(Math.abs(body.lon - 121.57532) < 0.0001);
	assert.ok(Math.abs(Math.hypot(body.quat.w, body.quat.x, body.quat.y, body.quat.z) - 1) < 1e-12);
});

test('nadir default (heading 0, pitch -90) maps to straight-down ESU quaternion', () => {
	const q = quaternionFromHeadingPitchRoll(0, -90, 0);
	assert.ok(Math.abs(q.w - 0.5) < 1e-9);
	assert.ok(Math.abs(q.x - 0.5) < 1e-9);
	assert.ok(Math.abs(q.y - 0.5) < 1e-9);
	assert.ok(Math.abs(q.z + 0.5) < 1e-9);
});

test('east-heading downward-looking pose (heading 90, pitch -60) matches DIS reference', () => {
	const q = quaternionFromHeadingPitchRoll(90, -60, 0);
	assert.ok(Math.abs(q.w - Math.sqrt(3) / 2) < 1e-9);
	assert.ok(Math.abs(q.x) < 1e-9);
	assert.ok(Math.abs(q.y - 0.5) < 1e-9);
	assert.ok(Math.abs(q.z) < 1e-9);
});

test('does not advance or save after a failed capture', async () => {
	let requestedUrl;
	const loop = createCaptureLoop(parseArgs([]), {
		request: async (url) => {
			requestedUrl = url;
			return { statusCode: 503, headers: {}, body: Buffer.from('{"status":"warming_up"}') };
		},
		writeFile: () => assert.fail('must not save an error response'),
		error: () => {},
		log: () => {},
	});

	await loop.runOnce();

	assert.equal(loop.index, 0);
	assert.equal(requestedUrl, 'http://127.0.0.1:8787/capture');
});
