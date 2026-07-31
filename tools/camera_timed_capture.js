#!/usr/bin/env node

const fs = require('node:fs');
const http = require('node:http');
const path = require('node:path');

function parseArgs(argv) {
	const options = {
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
	};

	for (let index = 0; index < argv.length; index += 1) {
		const argument = argv[index];
		const next = () => {
			const value = argv[++index];
			if (value === undefined) throw new Error(`Missing value for ${argument}`);
			return value;
		};

		switch (argument) {
			case '--url': options.url = next(); break;
			case '--interval': options.intervalMs = Number(next()) * 1000; break;
			case '--lat': options.lat = Number(next()); break;
			case '--lon': options.lon = Number(next()); break;
			case '--alt': options.alt = Number(next()); break;
			case '--step-east': options.stepEastMeters = Number(next()); break;
			case '--heading': options.heading = Number(next()); break;
			case '--pitch': options.pitch = Number(next()); break;
			case '--roll': options.roll = Number(next()); break;
			case '--format': options.format = next().toLowerCase(); break;
			case '--out': options.out = next(); break;
			default: throw new Error(`Unknown argument: ${argument}`);
		}
	}

	return options;
}

function longitudeAtEastOffset(latitudeDegrees, longitudeDegrees, eastMeters) {
	const latitudeRadians = latitudeDegrees * Math.PI / 180;
	const semiMajorAxis = 6378137;
	const eccentricitySquared = 6.69437999014e-3;
	const sinLatitude = Math.sin(latitudeRadians);
	const primeVerticalRadius = semiMajorAxis /
		Math.sqrt(1 - eccentricitySquared * sinLatitude * sinLatitude);

	return longitudeDegrees + eastMeters /
		(primeVerticalRadius * Math.cos(latitudeRadians)) * 180 / Math.PI;
}

function quaternionFromHeadingPitchRoll(headingDegrees, pitchDegrees, rollDegrees) {
	const radians = Math.PI / 180;
	const halfYaw = (90 - headingDegrees) * radians / 2;
	const halfPitch = pitchDegrees * radians / 2;
	const halfRoll = rollDegrees * radians / 2;
	const cy = Math.cos(halfYaw);
	const sy = Math.sin(halfYaw);
	const cp = Math.cos(halfPitch);
	const sp = Math.sin(halfPitch);
	const cr = Math.cos(halfRoll);
	const sr = Math.sin(halfRoll);

	return {
		w: cy * cp * cr + sy * sp * sr,
		x: cy * cp * sr - sy * sp * cr,
		y: cy * sp * cr + sy * cp * sr,
		z: sy * cp * cr - cy * sp * sr,
	};
}

function buildCaptureBody(options, captureIndex) {
	return {
		lat: options.lat,
		lon: longitudeAtEastOffset(options.lat, options.lon, options.stepEastMeters * captureIndex),
		alt: options.alt,
		quat: quaternionFromHeadingPitchRoll(options.heading, options.pitch, options.roll),
		format: options.format,
	};
}

function extensionFor(format, contentType) {
	const normalizedContentType = (contentType || '').toLowerCase();
	return normalizedContentType.includes('jpeg') || format === 'jpeg' || format === 'jpg'
		? 'jpg'
		: 'png';
}

function postCapture(urlString, body) {
	const url = new URL(urlString);
	const payload = Buffer.from(JSON.stringify(body), 'utf8');

	return new Promise((resolve, reject) => {
		const request = http.request({
			protocol: url.protocol,
			hostname: url.hostname,
			port: url.port || 80,
			path: url.pathname + url.search,
			method: 'POST',
			headers: {
				'Content-Type': 'application/json',
				'Content-Length': payload.length,
			},
			timeout: 60000,
		}, (response) => {
			const chunks = [];
			response.on('data', (chunk) => chunks.push(chunk));
			response.on('end', () => resolve({
				statusCode: response.statusCode || 0,
				headers: response.headers,
				body: Buffer.concat(chunks),
			}));
		});

		request.on('timeout', () => request.destroy(new Error('Request timed out')));
		request.on('error', reject);
		request.write(payload);
		request.end();
	});
}

function createCaptureLoop(options, dependencies) {
	let index = 0;

	return {
		get index() {
			return index;
		},
		async runOnce() {
			const body = buildCaptureBody(options, index);
			let response;
			try {
				response = await dependencies.request(options.url, body);
			} catch (error) {
				dependencies.error(error.message || String(error));
				return false;
			}

			if (response.statusCode !== 200) {
				dependencies.error(`HTTP ${response.statusCode}: ${response.body.toString('utf8')}`);
				return false;
			}

			const stamp = new Date().toISOString().replace(/[:.]/g, '-');
			const extension = extensionFor(options.format, response.headers['content-type']);
			const filePath = path.join(options.out, `capture_${stamp}_${index}.${extension}`);
			dependencies.writeFile(filePath, response.body);
			dependencies.log(`Saved ${filePath} (${response.body.length} bytes)`);
			index += 1;
			return true;
		},
	};
}

function printHelp() {
	console.log(`Periodically capture the running Cesium DIS camera service.

Defaults: Taipei (25.0330, 121.5654), 3000m, heading 90, pitch -60;
each successful capture moves 500m east and saves PNG files every 5 seconds.

Options:
  --url <url>          Capture API URL (default http://127.0.0.1:8787/capture)
  --interval <seconds> Delay after each completed request (default 5)
  --lat --lon --alt    Start location in degrees / ellipsoid metres
  --step-east <metres> Eastward movement after each saved image (default 500)
  --heading <degrees>  Heading clockwise from north (default 90)
  --pitch <degrees>    Downward/upward pitch (default -60)
  --roll <degrees>     Camera roll (default 0)
  --format png|jpeg    Image format (default png)
  --out <directory>    Output directory (default tools/camrea-output)
  -h, --help           Show this help
`);
}

function runCli() {
	if (process.argv.slice(2).includes('-h') || process.argv.slice(2).includes('--help')) {
		printHelp();
		return;
	}

	const options = parseArgs(process.argv.slice(2));
	fs.mkdirSync(options.out, { recursive: true });
	const loop = createCaptureLoop(options, {
		request: postCapture,
		writeFile: fs.writeFileSync,
		log: console.log,
		error: console.error,
	});
	let stopping = false;
	process.on('SIGINT', () => {
		stopping = true;
		console.log('Stopping after the current capture finishes.');
	});

	const run = async () => {
		await loop.runOnce();
		if (!stopping) setTimeout(run, options.intervalMs);
	};
	run();
}

module.exports = {
	buildCaptureBody,
	createCaptureLoop,
	extensionFor,
	longitudeAtEastOffset,
	parseArgs,
	postCapture,
	quaternionFromHeadingPitchRoll,
};

if (require.main === module) {
	runCli();
}
