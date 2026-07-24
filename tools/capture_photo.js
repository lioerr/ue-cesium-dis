#!/usr/bin/env node
/**
 * Call Cesium DIS capture HTTP API and save the returned image.
 *
 * Usage:
 *   node tools/capture_photo.js
 *   node tools/capture_photo.js --lat 39.9 --lon 116.4 --alt 500 --out tools/captures
 *   node tools/capture_photo.js --lat 25.033 --lon 121.565 --alt 3000 \
 *     --qw 0.6532814824381883 --qx -0.27059805007309845 \
 *     --qy 0.27059805007309845 --qz 0.6532814824381882
 *   node tools/capture_photo.js --format jpeg --width 800 --height 600
 *
 * Requires the game/PIE to be running with Capture HTTP enabled (default :8787).
 * Server settles ~10s after posing so Cesium can load tiles for the capture view.
 */

const fs = require('fs');
const path = require('path');
const http = require('http');

function parseArgs(argv) {
	const opts = {
		url: 'http://127.0.0.1:8787/capture',
		lat: 39.9,
		lon: 116.4,
		alt: 500.0,
		qw: 1.0,
		qx: 0.0,
		qy: 0.0,
		qz: 0.0,
		format: 'png',
		out: path.join('tools', 'captures'),
		width: undefined,
		height: undefined,
		fx: undefined,
		fy: undefined,
		cx: undefined,
		cy: undefined,
		jpegQuality: undefined,
	};

	for (let i = 0; i < argv.length; i++) {
		const a = argv[i];
		const next = () => {
			const v = argv[++i];
			if (v === undefined) throw new Error(`Missing value for ${a}`);
			return v;
		};
		switch (a) {
			case '--url': opts.url = next(); break;
			case '--lat': opts.lat = Number(next()); break;
			case '--lon': opts.lon = Number(next()); break;
			case '--alt': opts.alt = Number(next()); break;
			case '--qw': opts.qw = Number(next()); break;
			case '--qx': opts.qx = Number(next()); break;
			case '--qy': opts.qy = Number(next()); break;
			case '--qz': opts.qz = Number(next()); break;
			case '--format': opts.format = String(next()).toLowerCase(); break;
			case '--out': opts.out = next(); break;
			case '--width': opts.width = Number(next()); break;
			case '--height': opts.height = Number(next()); break;
			case '--fx': opts.fx = Number(next()); break;
			case '--fy': opts.fy = Number(next()); break;
			case '--cx': opts.cx = Number(next()); break;
			case '--cy': opts.cy = Number(next()); break;
			case '--jpegQuality': opts.jpegQuality = Number(next()); break;
			case '-h':
			case '--help':
				printHelp();
				process.exit(0);
				break;
			default:
				throw new Error(`Unknown argument: ${a}`);
		}
	}
	return opts;
}

function printHelp() {
	console.log(`Capture a photo from the running UE capture HTTP service.

Options:
  --url <url>           Default http://127.0.0.1:8787/capture
  --lat --lon --alt     Degrees / meters (ellipsoid height)
  --qw --qx --qy --qz   ENU quaternion (wxyz), default identity
  --format png|jpeg     Default png
  --out <dir>           Output directory (default tools/captures)
  --width --height      Optional resolution override
  --fx --fy --cx --cy   Optional intrinsics override
  --jpegQuality <1-100> Optional JPEG quality
`);
}

function buildBody(opts) {
	const body = {
		lat: opts.lat,
		lon: opts.lon,
		alt: opts.alt,
		quat: { w: opts.qw, x: opts.qx, y: opts.qy, z: opts.qz },
		format: opts.format,
	};
	if (opts.width !== undefined) body.width = opts.width;
	if (opts.height !== undefined) body.height = opts.height;
	if (opts.fx !== undefined) body.fx = opts.fx;
	if (opts.fy !== undefined) body.fy = opts.fy;
	if (opts.cx !== undefined) body.cx = opts.cx;
	if (opts.cy !== undefined) body.cy = opts.cy;
	if (opts.jpegQuality !== undefined) body.jpegQuality = opts.jpegQuality;
	return body;
}

function extensionFor(format, contentType) {
	const ct = (contentType || '').toLowerCase();
	if (ct.includes('jpeg') || ct.includes('jpg') || format === 'jpeg' || format === 'jpg') {
		return 'jpg';
	}
	return 'png';
}

function postCapture(urlString, bodyObj) {
	const url = new URL(urlString);
	const payload = Buffer.from(JSON.stringify(bodyObj), 'utf8');

	return new Promise((resolve, reject) => {
		const req = http.request(
			{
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
			},
			(res) => {
				const chunks = [];
				res.on('data', (c) => chunks.push(c));
				res.on('end', () => {
					resolve({
						statusCode: res.statusCode || 0,
						headers: res.headers,
						body: Buffer.concat(chunks),
					});
				});
			}
		);
		req.on('timeout', () => {
			req.destroy(new Error('Request timed out'));
		});
		req.on('error', reject);
		req.write(payload);
		req.end();
	});
}

async function main() {
	const opts = parseArgs(process.argv.slice(2));
	const body = buildBody(opts);

	fs.mkdirSync(opts.out, { recursive: true });

	const stamp = new Date().toISOString().replace(/[:.]/g, '-');
	console.log(`POST ${opts.url}`);
	console.log(JSON.stringify(body));

	const res = await postCapture(opts.url, body);
	const contentType = res.headers['content-type'] || '';

	if (res.statusCode !== 200) {
		const text = res.body.toString('utf8');
		console.error(`HTTP ${res.statusCode}: ${text}`);
		process.exit(1);
	}

	const ext = extensionFor(opts.format, contentType);
	const filePath = path.join(opts.out, `capture_${stamp}.${ext}`);
	fs.writeFileSync(filePath, res.body);
	console.log(`Saved ${filePath} (${res.body.length} bytes, ${contentType || 'unknown type'})`);
}

main().catch((err) => {
	console.error(err.message || err);
	process.exit(1);
});
