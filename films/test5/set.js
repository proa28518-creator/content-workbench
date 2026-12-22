// Test 5s — own set: the KIT description in world.js plus hand-built THREE extras
// (hanging lanterns with glow sprites, lantern strings, bunting, tablecloth, wall tapestry,
// moon, stars and drifting embers). Everything is deterministic (pure in t) so any shard can render any frame.
import { DESCRIPTION } from './world.js';

const PALETTE = [
  { body: '#ffb43c', glow: '#ffb040' },
  { body: '#ff5a3c', glow: '#ff5a32' },
  { body: '#ffd36a', glow: '#ffd67a' },
  { body: '#39c7b8', glow: '#35d6c6' },
  { body: '#ff5f9e', glow: '#ff5a9c' },
  { body: '#7fb8ff', glow: '#7ab6ff' },
];

function rng(seed) {
  let s = seed >>> 0;
  return () => { s = (s * 1664525 + 1013904223) >>> 0; return s / 4294967296; };
}

function canvasTex(THREE, w, h, draw) {
  const c = document.createElement('canvas'); c.width = w; c.height = h;
  draw(c.getContext('2d'), w, h);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.needsUpdate = true;
  return t;
}

function glowTexture(THREE) {
  return canvasTex(THREE, 128, 128, (g, w, h) => {
    const gr = g.createRadialGradient(w / 2, h / 2, 0, w / 2, h / 2, w / 2);
    gr.addColorStop(0, 'rgba(255,255,255,1)');
    gr.addColorStop(0.25, 'rgba(255,240,200,0.7)');
    gr.addColorStop(0.55, 'rgba(255,200,120,0.25)');
    gr.addColorStop(1, 'rgba(255,180,80,0)');
    g.fillStyle = gr; g.fillRect(0, 0, w, h);
  });
}

function clothTexture(THREE) {
  return canvasTex(THREE, 64, 64, (g, w, h) => {
    const cols = ['#8e2f3d', '#e0a04e', '#2f7b84', '#f0d6a4', '#a63c4a', '#e0a04e', '#2f7b84', '#8e2f3d'];
    cols.forEach((c, i) => { g.fillStyle = c; g.fillRect(Math.floor(i * w / cols.length), 0, Math.ceil(w / cols.length) + 1, h); });
    g.fillStyle = 'rgba(40,20,20,0.25)';
    for (let i = 0; i <= cols.length; i++) g.fillRect(Math.floor(i * w / cols.length) - 1, 0, 2, h);
  });
}

function makeLantern(THREE, glowTex, color, glowColor, s = 1, tassel = true) {
  const g = new THREE.Group();
  const bodyMat = new THREE.MeshBasicMaterial({ color });
  const capMat = new THREE.MeshBasicMaterial({ color: '#3a2118' });
  const goldMat = new THREE.MeshBasicMaterial({ color: '#f0c04e' });

  const body = new THREE.Mesh(new THREE.CylinderGeometry(0.22 * s, 0.31 * s, 0.44 * s, 6), bodyMat);
  g.add(body);

  const top = new THREE.Mesh(new THREE.CylinderGeometry(0.10 * s, 0.27 * s, 0.14 * s, 6), capMat);
  top.position.y = 0.29 * s; g.add(top);
  const bottom = new THREE.Mesh(new THREE.CylinderGeometry(0.27 * s, 0.10 * s, 0.12 * s, 6), capMat);
  bottom.position.y = -0.28 * s; g.add(bottom);
  const ringTop = new THREE.Mesh(new THREE.TorusGeometry(0.06 * s, 0.018 * s, 5, 12), goldMat);
  ringTop.rotation.x = Math.PI / 2; ringTop.position.y = 0.39 * s; g.add(ringTop);
  const ringBottom = new THREE.Mesh(new THREE.TorusGeometry(0.06 * s, 0.018 * s, 5, 12), goldMat);
  ringBottom.rotation.x = Math.PI / 2; ringBottom.position.y = -0.36 * s; g.add(ringBottom);

  if (tassel) {
    const tasselMat = new THREE.MeshBasicMaterial({ color: '#c53b37' });
    const cord = new THREE.Mesh(new THREE.CylinderGeometry(0.018 * s, 0.018 * s, 0.18 * s, 5), tasselMat);
    cord.position.y = -0.46 * s; g.add(cord);
    const tuft = new THREE.Mesh(new THREE.ConeGeometry(0.06 * s, 0.2 * s, 6), tasselMat);
    tuft.position.y = -0.64 * s; g.add(tuft);
  }

  const core = new THREE.Mesh(new THREE.SphereGeometry(0.13 * s, 10, 8), new THREE.MeshBasicMaterial({ color: '#fff4c8' }));
  g.add(core);
  // small bright window slits on the 4 visible faces
  for (let i = 0; i < 3; i++) {
    const slit = new THREE.Mesh(new THREE.PlaneGeometry(0.07 * s, 0.2 * s), new THREE.MeshBasicMaterial({ color: '#fff7d6', side: THREE.DoubleSide }));
    const a = (i / 3) * Math.PI * 2 + Math.PI / 6;
    slit.position.set(Math.sin(a) * 0.255 * s, 0, Math.cos(a) * 0.255 * s);
    slit.lookAt(slit.position.clone().multiplyScalar(2));
    g.add(slit);
  }

  const halo = new THREE.Sprite(new THREE.SpriteMaterial({ map: glowTex, color: glowColor, transparent: true, opacity: 0.58, blending: THREE.AdditiveBlending, depthWrite: false }));
  halo.scale.set(1.75 * s, 1.75 * s, 1);
  g.add(halo);

  return { group: g, halo, baseOpacity: 0.58, phase: 0, speed: 0 };
}

export async function buildSet(THREE, scene, opts, kit) {
  const set = await kit(DESCRIPTION, opts);
  const group = set.group || new THREE.Group();
  if (!group.parent) scene.add(group);
  const casters = set.casters || [];
  const glowTex = glowTexture(THREE);
  const rand = rng(20261222);

  const wires = [];
  const halos = [];

  // ---- 1. Tablecloth (striped, with a hanging front drape) -----------------------------
  const clothTex = clothTexture(THREE);
  clothTex.wrapS = clothTex.wrapT = THREE.RepeatWrapping;
  const clothMat = new THREE.MeshBasicMaterial({ map: clothTex, side: THREE.DoubleSide });
  {
    const top = new THREE.Mesh(new THREE.BoxGeometry(3.52, 0.045, 1.52), clothMat);
    top.position.set(0.05, 1.2, 0.55); group.add(top);
    const frontTex = clothTex.clone(); frontTex.needsUpdate = true;
    const drapeMat = new THREE.MeshBasicMaterial({ map: frontTex, side: THREE.DoubleSide });
    const drape = new THREE.Mesh(new THREE.BoxGeometry(3.52, 0.78, 0.04), drapeMat);
    drape.position.set(0.05, 0.81, 1.29); group.add(drape);
    // little gold fringe along the drape's hem
    const hem = new THREE.Mesh(new THREE.BoxGeometry(3.52, 0.08, 0.05), new THREE.MeshBasicMaterial({ color: '#f0c568' }));
    hem.position.set(0.05, 0.42, 1.295); group.add(hem);
    // runner hanging off the two ends
    for (const sx of [-1.71, 1.81]) {
      const side = new THREE.Mesh(new THREE.BoxGeometry(0.04, 0.62, 1.52), new THREE.MeshBasicMaterial({ color: '#8e2f3d' }));
      side.position.set(0.05 + sx, 0.88, 0.55); group.add(side);
    }
  }

  // ---- 2. Wall tapestry pattern (frame box comes from the kit) ---------------------------
  {
    const base = new THREE.Mesh(new THREE.BoxGeometry(1.46, 2.36, 0.05), new THREE.MeshBasicMaterial({ color: '#a3364a' }));
    base.position.set(0, 3.35, -4.42); group.add(base);
    const gold = new THREE.MeshBasicMaterial({ color: '#f0c568' });
    const teal = new THREE.MeshBasicMaterial({ color: '#2f8a8e' });
    for (const y of [2.38, 4.32]) {
      const bar = new THREE.Mesh(new THREE.BoxGeometry(1.3, 0.1, 0.035), gold); bar.position.set(0, y, -4.385); group.add(bar);
    }
    for (const [y, sz, mat] of [[3.35, 0.64, gold], [3.35, 0.44, teal], [2.78, 0.36, teal], [3.92, 0.36, teal], [2.78, 0.18, gold], [3.92, 0.18, gold]]) {
      const d = new THREE.Mesh(new THREE.BoxGeometry(sz, sz, 0.035), mat); d.rotation.z = Math.PI / 4; d.position.set(0, y, -4.38); group.add(d);
    }
    for (const x of [-0.52, 0.52]) {
      const strip = new THREE.Mesh(new THREE.BoxGeometry(0.1, 1.7, 0.035), teal); strip.position.set(x, 3.35, -4.38); group.add(strip);
    }
  }

  // ---- 3. Lantern helper + hanging string ------------------------------------------------
  const wireMat = new THREE.MeshBasicMaterial({ color: '#2a1a16' });
  const lanternMats = new Map();
  function lanternFor(idx, s, tassel) {
    const pal = PALETTE[idx % PALETTE.length];
    const l = makeLantern(THREE, glowTex, pal.body, pal.glow, s, tassel);
    l.halo.material.opacity = l.baseOpacity = 0.5 + rand() * 0.16;
    l.phase = rand() * Math.PI * 2; l.speed = 1.2 + rand() * 1.6;
    halos.push(l);
    return l;
  }

  function addString(A, B, sag, n, { wire = 0.34, minS = 0.72, maxS = 1.02, u0 = 0.1, u1 = 0.9, colorOffset = 0 } = {}) {
    const pts = [];
    for (let i = 0; i <= 24; i++) {
      const u = i / 24;
      pts.push(new THREE.Vector3(A[0] + (B[0] - A[0]) * u, A[1] + (B[1] - A[1]) * u - sag * 4 * u * (1 - u), A[2] + (B[2] - A[2]) * u));
    }
    const curve = new THREE.CatmullRomCurve3(pts);
    const tube = new THREE.Mesh(new THREE.TubeGeometry(curve, 40, 0.022, 5, false), wireMat);
    group.add(tube);
    for (let i = 0; i < n; i++) {
      const u = n === 1 ? 0.5 : u0 + (u1 - u0) * (i / (n - 1));
      const p = curve.getPointAt(u);
      const s = minS + rand() * (maxS - minS);
      const l = lanternFor(i + colorOffset, s, true);
      let cy = p.y - wire - 0.42 * s;
      if (cy < 4.72) cy = 4.72 + rand() * 0.1;                    // keep the canopy above the cast's heads
      const hangLen = Math.max(0.16, p.y - cy - 0.36 * s);
      l.group.position.set(p.x, cy, p.z);
      group.add(l.group);
      const line = new THREE.Mesh(new THREE.CylinderGeometry(0.016, 0.016, hangLen, 5), wireMat);
      line.position.set(p.x, cy + 0.38 * s + hangLen / 2, p.z);
      group.add(line);
    }
  }

  // Canopy strings (ordered back to front).
  addString([-4.5, 7.0, -3.4], [4.5, 6.8, -3.4], 1.55, 8, { colorOffset: 0, u0: 0.08, u1: 0.92 });
  addString([-4.6, 6.9, -1.9], [4.4, 7.1, -1.7], 1.5, 7, { colorOffset: 2, u0: 0.12, u1: 0.9 });
  addString([-4.5, 7.0, 0.2], [4.4, 7.0, 0.2], 1.5, 8, { colorOffset: 3, u0: 0.08, u1: 0.92 });
  addString([-4.1, 6.9, -2.2], [4.2, 7.0, 2.0], 1.35, 7, { colorOffset: 1, u0: 0.12, u1: 0.92 });
  addString([4.1, 7.0, -2.4], [-4.2, 6.8, 2.4], 1.4, 7, { colorOffset: 4, u0: 0.08, u1: 0.9 });
  addString([-4.4, 7.1, 4.0], [3.4, 7.3, 3.6], 1.55, 5, { colorOffset: 5, u0: 0.14, u1: 0.9 });

  // ---- 4. Tabletop lanterns & wall sconces ------------------------------------------------
  const tableLanterns = [
    [-1.08, 0.28, 0.82, 0], [-0.38, 0.82, 0.62, 1], [0.26, 0.2, 0.9, 2],
    [0.86, 0.72, 0.68, 3], [1.36, 0.22, 0.8, 4],
  ];
  for (const [x, z, s, ci] of tableLanterns) {
    const l = lanternFor(ci + 1, s, false);
    l.halo.material.opacity = l.baseOpacity = 0.64;
    l.group.position.set(x, 1.24 + 0.36 * s, z);
    group.add(l.group);
    const base = new THREE.Mesh(new THREE.CylinderGeometry(0.16 * s, 0.22 * s, 0.08 * s, 8), new THREE.MeshBasicMaterial({ color: '#3a2118' }));
    base.position.set(x, 1.23 + 0.04 * s, z); group.add(base);
  }
  for (const [x, y, ci] of [[-1.32, 3.55, 0], [1.32, 3.55, 3]]) {
    const l = lanternFor(ci, 0.86, false);
    l.group.position.set(x, y, -4.05);
    group.add(l.group);
    const arm = new THREE.Mesh(new THREE.BoxGeometry(0.08, 0.08, 0.45), wireMat);
    arm.position.set(x, y + 0.42, -4.28); group.add(arm);
  }

  // ---- 5. Bunting flags -------------------------------------------------------------------
  const buntCols = ['#e5a13c', '#c9443c', '#2e8c8a', '#f2d6a2', '#8a4a9e', '#d9773c'];
  function bunting(A, B, sag, n) {
    const pts = [];
    for (let i = 0; i <= 20; i++) {
      const u = i / 20;
      pts.push(new THREE.Vector3(A[0] + (B[0] - A[0]) * u, A[1] + (B[1] - A[1]) * u - sag * 4 * u * (1 - u), A[2] + (B[2] - A[2]) * u));
    }
    const curve = new THREE.CatmullRomCurve3(pts);
    group.add(new THREE.Mesh(new THREE.TubeGeometry(curve, 30, 0.018, 5, false), wireMat));
    for (let i = 0; i < n; i++) {
      const u = 0.06 + 0.88 * (i / Math.max(1, n - 1));
      const p = curve.getPointAt(u);
      const w = 0.3, h = 0.42;
      const geo = new THREE.BufferGeometry();
      geo.setAttribute('position', new THREE.Float32BufferAttribute([
        -w / 2, 0, 0, w / 2, 0, 0, 0, -h, 0,
      ], 3));
      geo.setIndex([0, 1, 2]); geo.computeVertexNormals();
      const flag = new THREE.Mesh(geo, new THREE.MeshBasicMaterial({ color: buntCols[i % buntCols.length], side: THREE.DoubleSide }));
      flag.position.copy(p);
      flag.rotation.y = (rand() - 0.5) * 0.5;
      group.add(flag);
    }
  }
  bunting([-4.4, 6.55, -2.5], [4.4, 6.7, -2.4], 0.55, 15);
  bunting([-4.2, 6.6, 2.7], [4.1, 6.8, 2.6], 0.6, 14);

  // ---- 6. Moon, stars and drifting embers -------------------------------------------------
  const moon = new THREE.Mesh(new THREE.SphereGeometry(1.05, 24, 16), new THREE.MeshBasicMaterial({ color: '#ffe7b5' }));
  moon.position.set(2.6, 12.6, -16); group.add(moon);
  const moonHalo = new THREE.Sprite(new THREE.SpriteMaterial({ map: glowTex, color: '#ffcf8a', transparent: true, opacity: 0.5, blending: THREE.AdditiveBlending, depthWrite: false }));
  moonHalo.scale.set(5.6, 5.6, 1); moonHalo.position.set(2.6, 12.6, -16); group.add(moonHalo);

  {
    const starRand = rng(7719);
    const pos = [];
    for (let i = 0; i < 170; i++) {
      pos.push(-5.5 + starRand() * 11.5, 9.6 + starRand() * 6.4, -18 + starRand() * 9);
    }
    const geo = new THREE.BufferGeometry();
    geo.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
    const stars = new THREE.Points(geo, new THREE.PointsMaterial({ color: '#fff0c8', size: 0.15, sizeAttenuation: true, transparent: true, opacity: 0.95, depthWrite: false }));
    group.add(stars);
  }

  const motes = [];
  {
    const mRand = rng(31415);
    for (let i = 0; i < 46; i++) {
      const col = PALETTE[Math.floor(mRand() * PALETTE.length)].glow;
      const sp = new THREE.Sprite(new THREE.SpriteMaterial({ map: glowTex, color: col, transparent: true, opacity: 0.6, blending: THREE.AdditiveBlending, depthWrite: false }));
      const sc = 0.16 + mRand() * 0.32;
      sp.scale.set(sc, sc, 1);
      const x0 = -4.4 + mRand() * 8.8, y0 = 1.1 + mRand() * 5.4, z0 = -2.5 + mRand() * 8.0;
      sp.position.set(x0, y0, z0);
      group.add(sp);
      motes.push({ sp, x0, y0, z0, ph: mRand() * Math.PI * 2, a: 0.25 + mRand() * 0.45, sp1: 0.5 + mRand() * 0.9, base: 0.35 + mRand() * 0.3 });
    }
  }

  const prevUpdate = set.update;
  function update(t) {
    prevUpdate?.(t);
    for (const l of halos) {
      l.halo.material.opacity = l.baseOpacity * (0.9 + 0.1 * Math.sin(t * l.speed + l.phase));
    }
    for (const m of motes) {
      m.sp.position.x = m.x0 + Math.sin(t * 0.55 + m.ph) * m.a;
      m.sp.position.y = m.y0 + Math.sin(t * 0.7 + m.ph * 1.7) * 0.32 + 0.04 * Math.sin(t * 1.3 + m.ph);
      m.sp.material.opacity = Math.max(0.08, m.base + 0.24 * Math.sin(t * 1.5 * m.sp1 + m.ph));
    }
  }

  return { ...set, group, casters, update };
}
