#!/usr/bin/env node
// Local headless render driver for a 3D Cartoon Shorts project (no app needed).
// usage:
//   node host/render.mjs --times=0,2.5,10 --out=out/pv --project=. --film=scenes/film.js [--q=.92] [--type=image/jpeg] [--quality=full|preview]
//   node host/render.mjs --from=0 --to=300 --fps=30 --out=out/frames [--shard=0 --shards=1] [--prefix=f_] [--digits=5]
//   node host/render.mjs --times-file=times.txt --out=out/pv --names=shot   (names shot_01.jpg ...)
//   optional: --resolved=out/resolved.json  --width=540  --captions=0  --timeout=600
import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import { spawn } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import os from 'node:os';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const args = Object.fromEntries(process.argv.slice(2).map(a => { const m = a.match(/^--([^=]+)(?:=(.*))?$/); return m ? [m[1], m[2] ?? '1'] : [a, '1']; }));
const projectRel = (args.project || '.').replace(/^\/+|\/+$/g, '');
const projectBase = projectRel === '.' || projectRel === '' ? './' : `/${projectRel}/`;
const projectDir = ROOT; // always serve the engine project root (engine.js, engine/, vendor/...)
const outDir = path.resolve(ROOT, args.out || 'out/pv');
fs.mkdirSync(outDir, { recursive: true });
const film = args.film || 'scenes/film.js';
const type = args.type || 'image/jpeg';
const q = args.q != null ? +args.q : 0.92;
const quality = args.quality || 'full';
const fps = +(args.fps || 30);

let frames = [];
if (args.times != null) {
  const ts = String(args.times).split(',').map(Number);
  frames = ts.map((t, i) => ({ t, name: args.names ? `${args.names}_${String(i + 1).padStart(2, '0')}.jpg` : `${args.prefix || 'pv'}_${String(i).padStart(3, '0')}.jpg` }));
} else if (args['times-file']) {
  const ts = fs.readFileSync(path.resolve(ROOT, args['times-file']), 'utf8').split(/\s+/).map(Number).filter(x => !Number.isNaN(x));
  frames = ts.map((t, i) => ({ t, name: args.names ? `${args.names}_${String(i + 1).padStart(2, '0')}.jpg` : `pv_${String(i).padStart(3, '0')}.jpg` }));
} else if (args.from != null) {
  const from = +args.from, to = args.to != null ? +args.to : from + 1;
  const digits = +(args.digits || 5), prefix = args.prefix || 'f_';
  for (let k = from; k < to; k++) frames.push({ t: k / fps, name: `${prefix}${String(k).padStart(digits, '0')}.jpg` });
} else if (args.every) {
  // e.g. --every=15 --fps=30 --from=0 --to=1817 -> frames every N frames
  const from = +(args.from || 0), to = +(args.to || 0), step = +args.every;
  for (let k = from; k < to; k += step) frames.push({ t: k / fps, name: `${args.prefix || 's_'}${String(k).padStart(5, '0')}.jpg` });
}
if (!frames.length) { console.error('no frames requested'); process.exit(2); }

const MIME = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript; charset=utf-8', '.mjs': 'text/javascript; charset=utf-8', '.json': 'application/json', '.wav': 'audio/wav', '.mp3': 'audio/mpeg', '.ogg': 'audio/ogg', '.png': 'image/png', '.jpg': 'image/jpeg', '.jpeg': 'image/jpeg', '.webp': 'image/webp', '.glb': 'model/gltf-binary', '.gltf': 'model/gltf+json', '.bin': 'application/octet-stream', '.ttf': 'font/ttf', '.woff2': 'font/woff2', '.woff': 'font/woff', '.svg': 'image/svg+xml', '.txt': 'text/plain; charset=utf-8', '.css': 'text/css', '.wasm': 'application/wasm' };
const job = { film, projectBase, quality, type, q, frames, width: args.width ? +args.width : null, captions: args.captions !== '0', resolvedOut: args.resolved || null,
  shardEvery: args.shards ? +args.shards : 0, worker: +(args.shard || 0), lang: args.lang || null, debug: !!args.debug };
const harness = fs.readFileSync(path.join(ROOT, 'host/harness.html'), 'utf8')
  .replace('"./vendor/three.module.js"', '"./vendor/three.module.js"').replace("import(job.engine || './engine.js')", "import('./engine.js')");

let doneResolve; const doneP = new Promise(r => doneResolve = r);
let client = null; const logs = [];
const server = http.createServer((req, res) => {
  const u = new URL(req.url, 'http://x');
  if (req.method === 'POST') {
    const chunks = [];
    req.on('data', c => chunks.push(c));
    req.on('end', () => {
      const body = Buffer.concat(chunks);
      if (u.pathname === '/__log') { const s = body.toString(); logs.push(s); if (!args.quiet) console.log(s); res.writeHead(204).end(); }
      else if (u.pathname === '/__done') { res.writeHead(204).end(); doneResolve(body.toString() || 'ok'); }
      else if (u.pathname === '/__put') {
        const name = u.searchParams.get('name') || 'x.bin';
        const dst = path.join(outDir, name);
        fs.mkdirSync(path.dirname(dst), { recursive: true });
        fs.writeFileSync(dst, body); res.writeHead(204).end();
      } else { res.writeHead(404).end(); }
    });
    return;
  }
  if (u.pathname === '/__harness.html') { res.writeHead(200, { 'content-type': MIME['.html'] }); return res.end(harness); }
  if (u.pathname === '/__job.json') { res.writeHead(200, { 'content-type': 'application/json', 'cache-control': 'no-store' }); return res.end(JSON.stringify(job)); }
  // static under projectDir
  let p = decodeURIComponent(u.pathname); let f = path.join(projectDir, p);
  if (!f.startsWith(projectDir)) { res.writeHead(403).end(); return; }
  fs.stat(f, (err, st) => {
    if (!err && st.isDirectory()) f = path.join(f, 'index.html');
    fs.readFile(f, (e2, data) => {
      if (e2) { console.error('[404] ' + p); res.writeHead(404, { 'content-type': 'text/plain' }); return res.end('not found ' + p); }
      res.writeHead(200, { 'content-type': MIME[path.extname(f).toLowerCase()] || 'application/octet-stream', 'cache-control': 'no-store' }); res.end(data);
    });
  });
});
await new Promise(r => server.listen(0, '127.0.0.1', r));
const port = server.address().port;
const chrome = args.chrome || process.env.CHROME_BIN || process.env.CHROME || (args.hs ? '/data/user/0/ai.antigem/files/usr/bin/headless_shell' : fs.existsSync('/data/user/0/ai.antigem/files/usr/bin/chromium-browser') ? '/data/user/0/ai.antigem/files/usr/bin/chromium-browser' : 'chromium-browser');
const profBase = fs.existsSync('/data/user/0/ai.antigem/files/usr/tmp/opencode') ? '/data/user/0/ai.antigem/files/usr/tmp/opencode' : os.tmpdir();
const profile = fs.mkdtempSync(path.join(profBase, 'cprof-'));
const cflags = ['--headless=new', '--no-sandbox', ...(args.hw ? [] : ['--enable-unsafe-swiftshader', '--ignore-gpu-blocklist']),
  '--disable-dev-shm-usage', '--hide-scrollbars', '--mute-audio', '--autoplay-policy=no-user-gesture-required', '--disable-background-timer-throttling', '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows',
  '--window-size=1200,2000', '--user-data-dir=' + profile, '--no-first-run', '--disable-extensions', '--enable-logging=stderr', '--v=0',
  ...(args.chrome_args ? String(args.chrome_args).split(' ') : []),
  `http://127.0.0.1:${port}/__harness.html`];
const cp = spawn(chrome, cflags, { stdio: ['ignore', 'pipe', 'pipe'] });
cp.stderr.on('data', d => { const s = d.toString(); if (args.verbose || /FATAL|Uncaught|SyntaxError|failed to load/i.test(s)) process.stderr.write('[chrome] ' + s); });
cp.stdout.on('data', () => {});
const timeout = +(args.timeout || 900) * 1000;
const timer = setTimeout(() => doneResolve('timeout'), timeout);
const why = await doneP;
clearTimeout(timer);
try { cp.kill('SIGKILL'); } catch {}
server.close();
setTimeout(() => { try { fs.rmSync(profile, { recursive: true, force: true }); } catch {} process.exit(why === 'ok' ? 0 : 1); }, 300);
