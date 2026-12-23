// Patch the fresh CI clone of the cartoon engine for the HD-2D transparent character layer.
// Run from the `fleet` directory: `node hd2d/patch_stage.mjs`
// Deterministic string replacements in cartoon/lib/stage.js only (the engine repo itself is never edited
// by hand; the workflow applies this right after cloning). Every replacement must hit exactly as expected.
import fs from 'node:fs';

const file = 'cartoon/lib/stage.js';
let src = fs.readFileSync(file, 'utf8');

function rep(label, from, to) {
  const n = src.split(from).length - 1;
  if (n !== 1) throw new Error(`patch_stage: "${label}" expected exactly 1 match, found ${n}`);
  src = src.replace(from, () => to);
  console.log(`patched: ${label}`);
}

// 1. WebGL canvas with an alpha channel
rep('renderer alpha',
  'const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, preserveDrawingBuffer: true, alpha: false });',
  'const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, preserveDrawingBuffer: true, alpha: true });');

// 2. no sky colour when the HD-2D host asks for transparency
rep('scene background',
  "scene.background = new THREE.Color(sc.sky || '#a9c9e4');",
  "scene.background = globalThis.__HD2D_TRANSPARENT ? null : new THREE.Color(sc.sky || '#a9c9e4');");

// 3. no default ground plane / set boxes when transparent
rep('skip default ground',
  '    if (!named) {\n      const ground = new THREE.Mesh(new THREE.PlaneGeometry(400, 400)',
  '    if (!named && !globalThis.__HD2D_TRANSPARENT) {\n      const ground = new THREE.Mesh(new THREE.PlaneGeometry(400, 400)');

// 4. softer contact blobs: they land on the Godot floor as grounding shadows under the feet
rep('contact blobs',
  "blobs.push({ feet: [blob(bc, .55 * k), blob(bc, .55 * k)], body: blob(bc, .35 * k) }); }",
  "blobs.push({ feet: [blob(bc, .42 * k), blob(bc, .42 * k)], body: blob(bc, .20 * k) }); }");

fs.writeFileSync(file, src);
console.log('stage.js patched for transparent HD-2D layer');
