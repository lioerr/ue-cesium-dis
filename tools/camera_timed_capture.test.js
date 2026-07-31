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
		alt: 3000,
		stepEastMeters: 500,
		heading: 90,
		pitch: -60,
		roll: 0,
		format: 'png',
		out: path.join(__dirname, 'camrea-output'),
	});
});

const { longitudeAtEastOffset } = require('./camera_timed_capture');

test('moves 500 metres east by increasing Taipei longitude', () => {
	const longitude = longitudeAtEastOffset(25.0330, 121.5654, 500);

	assert.ok(Math.abs(longitude - 121.57036) < 0.0001);
});

test('builds a normalized downward-looking eastward camera request', () => {
	const body = buildCaptureBody(parseArgs([]), 2);

	assert.equal(body.lat, 25.0330);
	assert.equal(body.alt, 3000);
	assert.equal(body.format, 'png');
	assert.ok(Math.abs(body.lon - 121.57532) < 0.0001);
	assert.ok(Math.abs(Math.hypot(body.quat.w, body.quat.x, body.quat.y, body.quat.z) - 1) < 1e-12);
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
