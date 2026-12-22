// "الشبح" — own set: the KIT description in world.js plus hand-built THREE extras:
// posters, police tape, chalk outlines, DNA helix panels, CCTV wall, spinning clock,
// giant cotton swabs with DNA glow, conveyor belt, carton labels and the little ghost mascot.
// Everything is deterministic (pure in t) so any shard can render any frame.
import { DESCRIPTION } from './world.js';

const D2R = Math.PI / 180;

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

function rrect(g, x, y, w, h, r) {
  const rr = Math.min(r, w / 2, h / 2);
  g.beginPath();
  g.moveTo(x + rr, y); g.lineTo(x + w - rr, y); g.quadraticCurveTo(x + w, y, x + w, y + rr);
  g.lineTo(x + w, y + h - rr); g.quadraticCurveTo(x + w, y + h, x + w - rr, y + h);
  g.lineTo(x + rr, y + h); g.quadraticCurveTo(x, y + h, x, y + h - rr);
  g.lineTo(x, y + rr); g.quadraticCurveTo(x, y, x + rr, y); g.closePath();
}

function addPlane(group, THREE, tex, w, h, x, y, z, o = {}) {
  const mat = new THREE.MeshBasicMaterial({
    map: tex, transparent: o.transparent ?? false, opacity: o.opacity ?? 1,
    side: THREE.DoubleSide, depthWrite: o.depthWrite ?? true,
    blending: o.additive ? THREE.AdditiveBlending : THREE.NormalBlending,
  });
  const m = new THREE.Mesh(new THREE.PlaneGeometry(w, h), mat);
  m.position.set(x, y, z);
  if (o.rx) m.rotation.x = o.rx * D2R;
  if (o.ry) m.rotation.y = o.ry * D2R;
  if (o.rz) m.rotation.z = o.rz * D2R;
  group.add(m);
  return m;
}

function addGlow(group, THREE, glowTex, color, size, x, y, z, opacity = 0.5, halos = null, speed = 2, phase = 0) {
  const sp = new THREE.Sprite(new THREE.SpriteMaterial({ map: glowTex, color, transparent: true, opacity, blending: THREE.AdditiveBlending, depthWrite: false }));
  sp.scale.set(size, size, 1); sp.position.set(x, y, z); group.add(sp);
  if (halos) halos.push({ sp, base: opacity, speed, phase });
  return sp;
}

function makeSwab(THREE, len, tipScale, stickColor = '#e8dcc0') {
  const g = new THREE.Group();
  const stick = new THREE.Mesh(new THREE.CylinderGeometry(0.045 * tipScale, 0.045 * tipScale, len, 8), new THREE.MeshBasicMaterial({ color: stickColor }));
  g.add(stick);
  const white = new THREE.MeshBasicMaterial({ color: '#fbfaf4' });
  const shade = new THREE.MeshBasicMaterial({ color: '#dfe6ea' });
  const tip = new THREE.Group(); tip.position.y = len / 2 + 0.18 * tipScale;
  const a = new THREE.Mesh(new THREE.SphereGeometry(0.34 * tipScale, 12, 10), white); tip.add(a);
  const b = new THREE.Mesh(new THREE.SphereGeometry(0.26 * tipScale, 10, 8), white); b.position.set(-0.2 * tipScale, -0.16 * tipScale, 0.08 * tipScale); tip.add(b);
  const c = new THREE.Mesh(new THREE.SphereGeometry(0.24 * tipScale, 10, 8), white); c.position.set(0.19 * tipScale, 0.15 * tipScale, -0.08 * tipScale); tip.add(c);
  const d = new THREE.Mesh(new THREE.SphereGeometry(0.3 * tipScale, 10, 8), shade); d.position.set(0.06 * tipScale, -0.2 * tipScale, -0.12 * tipScale); tip.add(d);
  g.add(tip);
  return { group: g, tip };
}

export async function buildSet(THREE, scene, opts, kit) {
  const set = await kit(DESCRIPTION, opts);
  const group = set.group || new THREE.Group();
  if (!group.parent) scene.add(group);
  const casters = set.casters || [];
  const glowTex = glowTexture(THREE);
  const halos = [];
  const flashes = [];   // pulsing / custom-animated materials
  const anim = [];      // arbitrary per-frame callbacks
  const addHalo = (color, size, x, y, z, op, speed = 2, phase = 0) => addGlow(group, THREE, glowTex, color, size, x, y, z, op, halos, speed, phase);

  // =====================================================================================
  // ZONE 0 (x 0) — CRIME SCENE ALLEY
  // =====================================================================================
  {
    // yellow police tape across the alley, twice
    const tapeTex = canvasTex(THREE, 1024, 96, (g, w, h) => {
      g.fillStyle = '#f2c94a'; g.fillRect(0, 0, w, h);
      g.fillStyle = '#1a1a22'; g.font = '900 58px Arial, sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle';
      for (let i = 0; i < 4; i++) g.fillText('POLIZEI  •  TATORT  •', (i + 0.5) * w / 4, h / 2 + 2);
      g.fillRect(0, 0, w, 5); g.fillRect(0, h - 5, w, 5);
    });
    addPlane(group, THREE, tapeTex, 13.5, 0.55, 0.2, 2.55, -1.75, { rz: 5, transparent: false });
    addPlane(group, THREE, tapeTex, 13.5, 0.48, -0.3, 1.85, -1.55, { rz: -6, transparent: false });

    // "40 TATORTE" poster on the wall (left)
    const p40 = canvasTex(THREE, 512, 560, (g, w, h) => {
      g.fillStyle = '#14203a'; g.fillRect(0, 0, w, h);
      g.strokeStyle = '#ffd36a'; g.lineWidth = 14; g.strokeRect(16, 16, w - 32, h - 32);
      g.textAlign = 'center'; g.textBaseline = 'middle';
      g.fillStyle = '#ffd36a'; g.font = '900 270px Arial, sans-serif'; g.fillText('40', w / 2, 250);
      g.fillStyle = '#f2e8cc'; g.font = '900 58px Arial, sans-serif'; g.fillText('TATORTE', w / 2, 430);
      g.fillStyle = '#8fd6e6'; g.font = 'bold 30px Arial, sans-serif'; g.fillText('DER PHANTOM?', w / 2, 505);
    });
    addPlane(group, THREE, p40, 2.4, 2.65, -2.85, 3.3, -4.47);

    // "UNBEKANNT?" poster: ghostly woman silhouette + big question mark (right)
    const pPhantom = canvasTex(THREE, 600, 680, (g, w, h) => {
      g.fillStyle = '#0d1526'; g.fillRect(0, 0, w, h);
      g.strokeStyle = '#8fd6e6'; g.lineWidth = 10; rrect(g, 16, 16, w - 32, h - 32, 26); g.stroke();
      g.textAlign = 'center'; g.textBaseline = 'middle';
      g.fillStyle = '#8fd6e6'; g.font = '900 46px Arial, sans-serif'; g.fillText('UNBEKANNT', w / 2, 76);
      // glowing woman silhouette
      g.save(); g.shadowColor = '#8fe8ff'; g.shadowBlur = 36;
      const grad = g.createLinearGradient(0, 130, 0, 600); grad.addColorStop(0, '#f2fbff'); grad.addColorStop(1, '#8fc8dc');
      g.fillStyle = grad;
      g.beginPath(); g.ellipse(w / 2, 250, 92, 104, 0, 0, Math.PI * 2); g.fill();           // head
      g.beginPath(); g.moveTo(w / 2 - 120, 600); g.quadraticCurveTo(w / 2 - 118, 400, w / 2 - 68, 330);
      g.lineTo(w / 2 + 68, 330); g.quadraticCurveTo(w / 2 + 118, 400, w / 2 + 120, 600); g.closePath(); g.fill(); // coat
      g.beginPath(); g.ellipse(w / 2 - 92, 330, 34, 96, 12 * D2R, 0, Math.PI * 2); g.fill();  // hair left
      g.beginPath(); g.ellipse(w / 2 + 92, 330, 34, 96, -12 * D2R, 0, Math.PI * 2); g.fill(); // hair right
      g.restore();
      g.fillStyle = '#ffd36a'; g.strokeStyle = '#14203a'; g.lineWidth = 18; g.font = '900 210px Arial, sans-serif';
      g.strokeText('?', w / 2, 270); g.fillText('?', w / 2, 270);
      g.fillStyle = '#f2e8cc'; g.font = 'bold 34px Arial, sans-serif'; g.fillText('WER IST SIE?', w / 2, 634);
    });
    addPlane(group, THREE, pPhantom, 2.6, 2.95, 2.6, 3.25, -4.47);

    // chalk body outline on the cobbles (right of centre)
    const chalk = canvasTex(THREE, 640, 400, (g, w, h) => {
      g.clearRect(0, 0, w, h); g.strokeStyle = 'rgba(244,248,255,0.95)'; g.lineWidth = 10; g.lineCap = 'round'; g.lineJoin = 'round';
      g.beginPath(); g.arc(150, 200, 52, 0, Math.PI * 2); g.stroke();                         // head
      g.beginPath(); g.moveTo(205, 160); g.lineTo(360, 140); g.lineTo(510, 150); g.lineTo(560, 200);
      g.lineTo(510, 242); g.lineTo(360, 250); g.lineTo(205, 238); g.closePath(); g.stroke();   // torso
      g.beginPath(); g.moveTo(300, 150); g.lineTo(250, 70); g.lineTo(180, 40); g.stroke();     // arm 1
      g.beginPath(); g.moveTo(300, 245); g.lineTo(250, 330); g.lineTo(186, 366); g.stroke();   // arm 2
      // yellow markers
      g.fillStyle = '#f2c94a'; g.strokeStyle = '#1a1a22'; g.lineWidth = 5; g.font = '900 30px Arial, sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle';
      for (const [x, y, n] of [[86, 112, '1'], [86, 300, '2'], [590, 110, '3'], [596, 304, '40']]) {
        rrect(g, x - 26, y - 22, 52, 44, 8); g.fill(); g.stroke(); g.fillStyle = '#1a1a22'; g.fillText(n, x, y + 2); g.fillStyle = '#f2c94a';
      }
    });
    addPlane(group, THREE, chalk, 2.7, 1.7, 2.1, 0.045, 1.85, { rx: -90, transparent: true, depthWrite: false });

    // standing numbered evidence tents
    const tent = (n) => canvasTex(THREE, 160, 160, (g, w, h) => {
      g.fillStyle = '#f2c94a'; g.fillRect(0, 0, w, h); g.strokeStyle = '#1a1a22'; g.lineWidth = 10; g.strokeRect(6, 6, w - 12, h - 12);
      g.fillStyle = '#1a1a22'; g.textAlign = 'center'; g.textBaseline = 'middle'; g.font = `900 ${String(n).length > 1 ? 82 : 104}px Arial, sans-serif`; g.fillText(String(n), w / 2, h / 2 + 4);
    });
    for (const [n, x, z, s] of [['7', -2.0, 2.4, 0.5], ['9', 3.3, 2.75, 0.5], ['40', 0.35, 3.05, 0.68]]) {
      const p = addPlane(group, THREE, tent(n), s, s, x, s / 2 - 0.04, z, { rx: -10, transparent: false });
      p.rotation.y = (x < 0 ? 0.16 : -0.12);
    }

    // police beacons blue / red
    const b1 = addHalo('#4b8dff', 3.2, -5.2, 3.4, -1.4, 0.5, 3.4, 0.0);
    const b2 = addHalo('#ff4a5a', 3.0, 5.2, 3.2, -1.8, 0.45, 3.4, Math.PI);
    flashes.push({ sp: b1, phase: 0, kind: 'beacon' }, { sp: b2, phase: Math.PI, kind: 'beacon' });
  }

  // =====================================================================================
  // ZONE 30 — THREE COUNTRIES (theft / murder / map)
  // =====================================================================================
  {
    const theft = canvasTex(THREE, 520, 560, (g, w, h) => {
      g.fillStyle = '#5a2030'; g.fillRect(0, 0, w, h); g.strokeStyle = '#ffd36a'; g.lineWidth = 10; rrect(g, 14, 14, w - 28, h - 28, 20); g.stroke();
      g.textAlign = 'center'; g.textBaseline = 'middle';
      g.fillStyle = '#ffd36a'; g.font = '900 66px Arial, sans-serif'; g.fillText('DIEBSTAHL', w / 2, 82);
      g.fillStyle = '#f2e8cc'; g.font = 'bold 34px Arial, sans-serif'; g.fillText('— THEFT —', w / 2, 140);
      // gold bars
      const bar = (x, y, r) => { g.save(); g.translate(x, y); g.rotate(r * D2R); g.fillStyle = '#ffd45e'; g.strokeStyle = '#7a5310'; g.lineWidth = 6; rrect(g, -95, -26, 190, 52, 8); g.fill(); g.stroke(); g.fillStyle = '#7a5310'; g.font = '900 26px Arial, sans-serif'; g.fillText('999', 0, 2); g.restore(); };
      bar(w / 2 - 40, 250, -4); bar(w / 2 + 34, 305, 4); bar(w / 2 - 26, 360, -2);
      // coins
      g.fillStyle = '#f0c84e'; g.strokeStyle = '#7a5310'; g.lineWidth = 5;
      for (const [x, y, r] of [[130, 470, 34], [190, 488, 30], [242, 466, 26], [400, 474, 30]]) { g.beginPath(); g.arc(x, y, r, 0, Math.PI * 2); g.fill(); g.stroke(); }
      // bag
      g.fillStyle = '#8f3a44'; g.strokeStyle = '#2a1218'; g.lineWidth = 6; rrect(g, 330, 420, 86, 92, 24); g.fill(); g.stroke();
      g.fillStyle = '#ffd36a'; g.font = '900 44px Arial, sans-serif'; g.fillText('$', 373, 470);
    });
    addPlane(group, THREE, theft, 2.4, 2.55, 27.35, 3.0, -4.31);

    const map = canvasTex(THREE, 760, 560, (g, w, h) => {
      g.fillStyle = '#1f4a5a'; g.fillRect(0, 0, w, h);
      g.fillStyle = '#2a5d68'; for (let i = 0; i < 8; i++) { g.beginPath(); g.arc(60 + i * 96, 470 - (i % 3) * 12, 50, 0, Math.PI * 2); g.fill(); }
      g.fillStyle = '#d8cf9f'; g.strokeStyle = '#101a22'; g.lineWidth = 8;
      g.beginPath(); g.moveTo(140, 420); g.bezierCurveTo(120, 320, 190, 250, 260, 230); g.bezierCurveTo(330, 190, 420, 170, 520, 180);
      g.bezierCurveTo(610, 190, 650, 250, 640, 320); g.bezierCurveTo(630, 380, 600, 430, 520, 440); g.bezierCurveTo(430, 460, 340, 420, 270, 440);
      g.bezierCurveTo(220, 455, 170, 450, 140, 420); g.closePath(); g.fill(); g.stroke();
      // three highlighted country panels
      const country = (x, y, cols, label) => {
        const bw = 86, bh = 74;
        for (let i = 0; i < cols.length; i++) { g.fillStyle = cols[i]; g.fillRect(x, y + i * bh / cols.length, bw, bh / cols.length + 1); }
        g.strokeStyle = '#101a22'; g.lineWidth = 6; g.strokeRect(x, y, bw, bh);
        g.fillStyle = '#101a22'; g.strokeStyle = '#101a22'; g.lineWidth = 6; g.font = '900 34px Arial, sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle';
        g.strokeText(label, x + bw / 2, y + bh + 30); g.fillStyle = '#ffd36a'; g.fillText(label, x + bw / 2, y + bh + 30);
        // pin
        g.fillStyle = '#ff4a5a'; g.beginPath(); g.arc(x + bw / 2, y - 16, 14, 0, Math.PI * 2); g.fill();
        g.strokeStyle = '#ff4a5a'; g.lineWidth = 5; g.setLineDash([10, 8]); g.beginPath(); g.moveTo(x + bw / 2, y - 16); g.lineTo(600, 150); g.stroke(); g.setLineDash([]);
      };
      country(250, 300, ['#1a1a22', '#c8392e', '#ffd36a'], 'DE');
      country(370, 330, ['#c8392e', '#f4efe0', '#c8392e'], 'AT');
      country(150, 300, ['#2f5fb0', '#f4efe0', '#c8392e'], 'FR');
      // big question mark target
      g.fillStyle = '#ffd36a'; g.strokeStyle = '#101a22'; g.lineWidth = 12; g.font = '900 170px Arial, sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle';
      g.strokeText('?', 600, 160); g.fillText('?', 600, 160);
      g.fillStyle = '#f2e8cc'; g.font = '900 44px Arial, sans-serif'; g.fillText('3 LÄNDER · 40 TATORTE', w / 2, 58);
    });
    addPlane(group, THREE, map, 3.6, 2.65, 30.05, 3.02, -4.31);

    const murder = canvasTex(THREE, 520, 560, (g, w, h) => {
      g.fillStyle = '#20242e'; g.fillRect(0, 0, w, h); g.strokeStyle = '#ff4a5a'; g.lineWidth = 10; rrect(g, 14, 14, w - 28, h - 28, 20); g.stroke();
      g.textAlign = 'center'; g.textBaseline = 'middle';
      g.fillStyle = '#ff4a5a'; g.font = '900 84px Arial, sans-serif'; g.fillText('MORD', w / 2, 90);
      g.fillStyle = '#f2e8cc'; g.font = 'bold 34px Arial, sans-serif'; g.fillText('— MURDER —', w / 2, 154);
      g.strokeStyle = '#f4f8ff'; g.lineWidth = 12; g.lineCap = 'round'; g.lineJoin = 'round';
      g.beginPath(); g.arc(180, 310, 56, 0, Math.PI * 2); g.stroke();
      g.beginPath(); g.moveTo(240, 270); g.lineTo(350, 262); g.lineTo(430, 300); g.lineTo(360, 352); g.lineTo(240, 350); g.closePath(); g.stroke();
      g.beginPath(); g.moveTo(300, 270); g.lineTo(262, 210); g.stroke();
      g.beginPath(); g.moveTo(300, 352); g.lineTo(260, 420); g.stroke();
      g.fillStyle = '#ffd36a'; g.font = '900 38px Arial, sans-serif'; g.fillText('1', 120, 240); g.fillText('2', 452, 380);
    });
    addPlane(group, THREE, murder, 2.4, 2.55, 32.75, 3.0, -4.31);

    // floor chalk outline on the murder side
    const chalk2 = canvasTex(THREE, 560, 340, (g, w, h) => {
      g.clearRect(0, 0, w, h); g.strokeStyle = 'rgba(244,248,255,0.95)'; g.lineWidth = 11; g.lineCap = 'round'; g.lineJoin = 'round';
      g.beginPath(); g.arc(130, 170, 48, 0, Math.PI * 2); g.stroke();
      g.beginPath(); g.moveTo(182, 138); g.lineTo(320, 122); g.lineTo(452, 136); g.lineTo(490, 176); g.lineTo(452, 214); g.lineTo(320, 220); g.lineTo(182, 206); g.closePath(); g.stroke();
      g.beginPath(); g.moveTo(265, 126); g.lineTo(220, 62); g.stroke();
      g.beginPath(); g.moveTo(265, 216); g.lineTo(220, 292); g.stroke();
      g.fillStyle = '#f2c94a'; g.strokeStyle = '#1a1a22'; g.lineWidth = 5; g.font = '900 30px Arial, sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle';
      for (const [x, y, n] of [[76, 92, '1'], [76, 256, '2'], [514, 92, '3']]) { rrect(g, x - 26, y - 22, 52, 44, 8); g.fill(); g.stroke(); g.fillStyle = '#1a1a22'; g.fillText(n, x, y + 2); g.fillStyle = '#f2c94a'; }
    });
    addPlane(group, THREE, chalk2, 2.6, 1.6, 31.35, 0.045, 1.85, { rx: -90, transparent: true, depthWrite: false });
  }

  // =====================================================================================
  // ZONE 60 — DNA LAB
  // =====================================================================================
  {
    const dnaPanel = canvasTex(THREE, 800, 560, (g, w, h) => {
      g.fillStyle = '#0b1e33'; g.fillRect(0, 0, w, h);
      g.strokeStyle = '#39b8d8'; g.lineWidth = 10; rrect(g, 14, 14, w - 28, h - 28, 22); g.stroke();
      // dot grid
      g.fillStyle = 'rgba(80,170,210,0.18)'; for (let x = 40; x < w; x += 40) for (let y = 40; y < h; y += 40) g.beginPath(), g.arc(x, y, 2.5, 0, 7), g.fill();
      // double helix across
      const strand = (sign, col) => {
        g.save(); g.strokeStyle = col; g.lineWidth = 15; g.lineCap = 'round'; g.shadowColor = col; g.shadowBlur = 24; g.beginPath();
        for (let x = 70; x <= w - 70; x += 6) {
          const ph = (x - 70) * 0.033; const y = 290 + sign * Math.sin(ph) * 125;
          x === 70 ? g.moveTo(x, y) : g.lineTo(x, y);
        }
        g.stroke(); g.restore();
      };
      // rungs
      for (let x = 90; x <= w - 90; x += 34) {
        const ph = (x - 70) * 0.033, y1 = 290 + Math.sin(ph) * 125, y2 = 290 - Math.sin(ph) * 125;
        const gr = g.createLinearGradient(x, y1, x, y2); gr.addColorStop(0, '#5ff0ff'); gr.addColorStop(1, '#ff7ad0');
        g.strokeStyle = gr; g.lineWidth = 7; g.globalAlpha = 0.75; g.beginPath(); g.moveTo(x, y1); g.lineTo(x, y2); g.stroke(); g.globalAlpha = 1;
      }
      strand(1, '#5ff0ff'); strand(-1, '#ff7ad0');
      // nodes
      for (let x = 70; x <= w - 70; x += 120) {
        const ph = (x - 70) * 0.033;
        for (const sg of [1, -1]) { g.fillStyle = sg > 0 ? '#d8fbff' : '#ffe0f4'; g.beginPath(); g.arc(x, 290 + sg * Math.sin(ph) * 125, 10, 0, 7); g.fill(); }
      }
      g.textAlign = 'left'; g.textBaseline = 'middle'; g.fillStyle = '#8fe8ff'; g.font = '900 34px Arial, sans-serif'; g.fillText('DNA-DOPPELHELIX', 44, 62);
      g.textAlign = 'right'; g.fillStyle = '#9dffb0'; g.font = '900 36px Arial, sans-serif'; g.fillText('MATCH 100%', w - 44, h - 58);
    });
    addPlane(group, THREE, dnaPanel, 3.8, 2.66, 60.2, 3.15, -4.47);
    addHalo('#39d6e6', 5.4, 60.2, 3.15, -4.2, 0.22, 1.6, 0.0);
    addHalo('#ff5fae', 3.0, 60.9, 3.6, -4.3, 0.16, 1.9, 1.2);

    // red "FEHLER?" glitch overlay that appears with the turn ("أو ده اللي كانوا فاكرينه")
    const glitch = canvasTex(THREE, 800, 560, (g, w, h) => {
      g.clearRect(0, 0, w, h);
      const r = rng(4117);
      for (let i = 0; i < 16; i++) { g.fillStyle = 'rgba(255,60,80,' + (0.35 + r() * 0.45) + ')'; g.fillRect(40 + r() * 60, 40 + r() * 480, 180 + r() * 480, 4 + r() * 12); }
      g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillStyle = '#ff4a5a'; g.strokeStyle = '#1a0810'; g.lineWidth = 16; g.font = '900 250px Arial, sans-serif';
      g.shadowColor = '#ff4a5a'; g.shadowBlur = 30; g.strokeText('?', w / 2, 250); g.fillText('?', w / 2, 250); g.shadowBlur = 0;
      g.fillStyle = '#ffe0e0'; g.font = '900 54px Arial, sans-serif'; g.fillText('FEHLER?', w / 2, h - 74);
    });
    const glitchMesh = addPlane(group, THREE, glitch, 3.8, 2.66, 60.2, 3.15, -4.36, { transparent: true, opacity: 0, depthWrite: false });
    anim.push((t) => {
      const on = t >= 12.55 && t < 20.0;
      glitchMesh.visible = on;
      glitchMesh.material.opacity = on ? 0.62 + 0.36 * Math.abs(Math.sin(t * 7.5)) : 0;
    });

    // bench analyzer readout
    const dscr = canvasTex(THREE, 360, 200, (g, w, h) => {
      g.fillStyle = '#08202c'; g.fillRect(0, 0, w, h); g.strokeStyle = '#39d6c6'; g.lineWidth = 6; g.strokeRect(5, 5, w - 10, h - 10);
      g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillStyle = '#8ff4ea'; g.font = '900 60px Arial, sans-serif'; g.fillText('DNA 100%', w / 2, 84);
      g.fillStyle = '#39d6c6'; for (let i = 0; i < 10; i++) g.fillRect(42 + i * 28, 142, 20, 26);
      g.fillStyle = '#ff5f9e'; g.fillRect(42, 142, 10 * 28 + 10, 6);
    });
    addPlane(group, THREE, dscr, 1.4, 0.76, 61.1, 1.82, -2.46);

    // floating helix sparkles
    const sp = rng(909);
    for (let i = 0; i < 8; i++) {
      const x = 58.5 + sp() * 3.4, y = 2.0 + sp() * 2.4, ph = sp() * 6.28;
      addHalo(i % 2 ? '#5ff0ff' : '#ff7ad0', 0.35 + sp() * 0.3, x, y, -4.1, 0.5, 1.5 + sp(), ph);
    }
  }

  // =====================================================================================
  // ZONE 90 — PHANTOM HQ / PRESS ROOM
  // =====================================================================================
  {
    // hero wanted poster
    const wanted = canvasTex(THREE, 720, 880, (g, w, h) => {
      g.fillStyle = '#0e121d'; g.fillRect(0, 0, w, h);
      g.strokeStyle = '#ffd36a'; g.lineWidth = 14; g.strokeRect(18, 18, w - 36, h - 36);
      g.strokeStyle = '#b13b30'; g.lineWidth = 5; g.strokeRect(34, 34, w - 68, h - 68);
      g.textAlign = 'center'; g.textBaseline = 'middle';
      g.fillStyle = '#ffd36a'; g.font = '900 58px Arial, sans-serif'; g.fillText('G E S U C H T', w / 2, 88);
      g.fillStyle = '#ff5a5a'; g.strokeStyle = '#1a0810'; g.lineWidth = 10; g.font = '900 86px Arial, sans-serif'; g.strokeText('DER PHANTOM', w / 2, 176); g.fillText('DER PHANTOM', w / 2, 176);
      // glowing woman silhouette
      g.save(); g.shadowColor = '#8fe8ff'; g.shadowBlur = 38;
      const gr = g.createLinearGradient(0, 230, 0, 690); gr.addColorStop(0, '#f4fcff'); gr.addColorStop(1, '#7fbfd6');
      g.fillStyle = gr;
      g.beginPath(); g.ellipse(w / 2, 360, 88, 100, 0, 0, Math.PI * 2); g.fill();
      g.beginPath(); g.moveTo(w / 2 - 124, 700); g.quadraticCurveTo(w / 2 - 120, 500, w / 2 - 66, 438); g.lineTo(w / 2 + 66, 438); g.quadraticCurveTo(w / 2 + 120, 500, w / 2 + 124, 700); g.closePath(); g.fill();
      g.beginPath(); g.ellipse(w / 2 - 90, 446, 32, 92, 14 * D2R, 0, Math.PI * 2); g.fill();
      g.beginPath(); g.ellipse(w / 2 + 90, 446, 32, 92, -14 * D2R, 0, Math.PI * 2); g.fill();
      g.restore();
      g.fillStyle = '#ffd36a'; g.strokeStyle = '#0e121d'; g.lineWidth = 16; g.font = '900 190px Arial, sans-serif'; g.strokeText('?', w / 2, 388); g.fillText('?', w / 2, 388);
      g.fillStyle = '#f2e8cc'; g.font = '900 50px Arial, sans-serif'; g.fillText('40 TATORTE', w / 2, 752);
      g.fillStyle = '#8fb8d0'; g.font = 'bold 30px Arial, sans-serif'; g.fillText('SEIT 1993 · UNBEKANNT', w / 2, 812);
    });
    addPlane(group, THREE, wanted, 3.3, 4.03, 90.15, 3.42, -4.47);
    addHalo('#7fdcf0', 5.0, 90.15, 3.5, -4.2, 0.16, 1.4, 0.4);

    // reward board
    const reward = canvasTex(THREE, 560, 360, (g, w, h) => {
      g.fillStyle = '#7a1e24'; g.fillRect(0, 0, w, h);
      g.strokeStyle = '#ffd36a'; g.lineWidth = 12; g.strokeRect(12, 12, w - 24, h - 24);
      g.textAlign = 'center'; g.textBaseline = 'middle';
      g.fillStyle = '#fff0d0'; g.font = '900 44px Arial, sans-serif'; g.fillText('BELOHNUNG', w / 2, 62);
      g.fillStyle = '#ffd45e'; g.strokeStyle = '#3a1010'; g.lineWidth = 12; g.font = '900 102px Arial, sans-serif'; g.strokeText('€ 300.000', w / 2, 188); g.fillText('€ 300.000', w / 2, 188);
      g.fillStyle = '#fff0d0'; g.font = 'bold 30px Arial, sans-serif'; g.fillText('FÜR HINWEISE ZUR ERMITTLUNG', w / 2, 296);
    });
    addPlane(group, THREE, reward, 2.8, 1.8, 93.45, 3.45, -4.47);
    const rwGlow = addHalo('#ffd45e', 4.6, 93.45, 3.45, -4.25, 0.34, 2.6, 0.8);
    flashes.push({ sp: rwGlow, phase: 0.8, kind: 'pulse' });

    // newspaper collage on the left
    const news = canvasTex(THREE, 520, 660, (g, w, h) => {
      g.fillStyle = '#e8dfc8'; g.fillRect(0, 0, w, h); g.strokeStyle = '#3a3026'; g.lineWidth = 8; g.strokeRect(6, 6, w - 12, h - 12);
      const r = rng(77);
      g.fillStyle = '#1a1a22'; g.textAlign = 'center'; g.textBaseline = 'middle';
      g.font = '900 62px Arial, sans-serif'; g.fillText('PHANTOM JAGT', w / 2, 62);
      g.fillRect(30, 100, w - 60, 6);
      // photo box with silhouette
      g.fillStyle = '#26303c'; g.fillRect(40, 128, w - 80, 230);
      g.fillStyle = '#cfe8f0'; g.beginPath(); g.ellipse(w / 2, 222, 46, 52, 0, 0, Math.PI * 2); g.fill();
      g.beginPath(); g.moveTo(w / 2 - 74, 358); g.quadraticCurveTo(w / 2 - 64, 282, w / 2 - 36, 262); g.lineTo(w / 2 + 36, 262); g.quadraticCurveTo(w / 2 + 64, 282, w / 2 + 74, 358); g.closePath(); g.fill();
      g.fillStyle = '#ffd36a'; g.font = '900 120px Arial, sans-serif'; g.fillText('?', w / 2, 236);
      // text lines
      g.fillStyle = '#6f675a'; for (let i = 0; i < 6; i++) { g.fillRect(40, 392 + i * 20, (w - 80) * (0.7 + r() * 0.3), 8); }
      g.fillStyle = '#b13b30'; g.font = '900 48px Arial, sans-serif'; g.fillText('DNA-SPUR!', w / 2, 548);
      g.fillStyle = '#6f675a'; for (let i = 0; i < 3; i++) { g.fillRect(40, 590 + i * 18, (w - 80) * (0.65 + r() * 0.35), 8); }
    });
    addPlane(group, THREE, news, 2.35, 2.98, 87.35, 3.1, -4.47);

    // camera flashes at the press tripods (flash in update)
    for (const [x, z, ph] of [[87.3, 1.72, 0], [93.0, 1.92, 1.9]]) {
      const sp = addGlow(group, THREE, glowTex, '#fff8dc', 3.4, x, 1.66, z, 0, null);
      sp.scale.set(2.2, 2.2, 1);
      flashes.push({ sp, phase: ph, kind: 'flash', baseScale: 2.2 });
    }

    // police beacons
    flashes.push({ sp: addHalo('#4b8dff', 3.2, 88.0, 4.6, -1.6, 0.4, 3.2, 0.0), phase: 0, kind: 'beacon' });
    flashes.push({ sp: addHalo('#ff4a5a', 3.2, 92.6, 4.6, -1.6, 0.4, 3.2, Math.PI), phase: Math.PI, kind: 'beacon' });
  }

  // =====================================================================================
  // ZONE 120 — CCTV CONTROL ROOM
  // =====================================================================================
  {
    const cctv = canvasTex(THREE, 1200, 600, (g, w, h) => {
      g.fillStyle = '#0a1220'; g.fillRect(0, 0, w, h);
      g.strokeStyle = '#1e3348'; g.lineWidth = 10; g.strokeRect(8, 8, w - 16, h - 16);
      const r = rng(1207);
      const cols = 4, rows = 2, mw = (w - 30) / cols, mh = (h - 30) / rows;
      let idx = 0;
      for (let ry = 0; ry < rows; ry++) for (let cx = 0; cx < cols; cx++) {
        const x = 15 + cx * mw + 10, y = 15 + ry * mh + 10, ww = mw - 20, hh = mh - 20; idx++;
        g.fillStyle = '#182738'; rrect(g, x, y, ww, hh, 10); g.fill();
        // screen
        g.save(); g.beginPath(); g.rect(x + 12, y + 12, ww - 24, hh - 24); g.clip();
        const special = idx === 4, empty = idx === 2 || idx === 5;
        g.fillStyle = special ? '#2a1020' : '#0e2c36'; g.fillRect(x, y, ww, hh);
        if (!special) {
          // perspective corridor / street
          g.strokeStyle = 'rgba(120,220,220,0.35)'; g.lineWidth = 3;
          for (let k = 0; k < 5; k++) { g.beginPath(); g.moveTo(x + ww / 2 + (k - 2) * 22, y + hh * 0.42); g.lineTo(x + ww / 2 + (k - 2) * ww * 0.42, y + hh); g.stroke(); }
          g.beginPath(); g.moveTo(x, y + hh * 0.58); g.lineTo(x + ww, y + hh * 0.58); g.stroke();
          g.fillStyle = 'rgba(10,20,30,0.55)'; g.fillRect(x + ww * 0.15, y + hh * 0.35, ww * 0.16, hh * 0.45); g.fillRect(x + ww * 0.68, y + hh * 0.3, ww * 0.2, hh * 0.5);
          // static scan lines
          g.fillStyle = 'rgba(180,240,240,0.12)'; for (let i = 0; i < 9; i++) g.fillRect(x, y + 10 + r() * (hh - 20), ww, 2);
        }
        if (empty) {
          g.fillStyle = 'rgba(8,14,22,0.78)'; g.fillRect(x, y, ww, hh);
          g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillStyle = '#ff5a5a'; g.font = '900 34px Arial, sans-serif'; g.fillText('NO SIGNAL', x + ww / 2, y + hh / 2 + 14);
          g.fillStyle = 'rgba(255,90,90,0.6)'; for (let i = 0; i < 4; i++) g.fillRect(x + ww * 0.2, y + hh * 0.32 + i * 14, ww * 0.6, 4);
        }
        if (special) {
          g.textAlign = 'center'; g.textBaseline = 'middle';
          g.fillStyle = '#8fe8ff'; g.font = '900 118px Arial, sans-serif'; g.fillText('?', x + ww / 2, y + hh / 2 + 2);
          g.fillStyle = '#ff6a8a'; g.font = '900 26px Arial, sans-serif'; g.fillText('KEIN GESICHT', x + ww / 2, y + hh - 34);
        }
        // label
        g.textAlign = 'left'; g.textBaseline = 'top'; g.fillStyle = '#b8f0e8'; g.font = 'bold 20px Arial, sans-serif'; g.fillText('CAM ' + String(idx).padStart(2, '0'), x + 18, y + 18);
        g.fillStyle = idx % 2 ? '#ff5a5a' : '#6ff0a0'; g.beginPath(); g.arc(x + ww - 26, y + 26, 8, 0, 7); g.fill();
        g.restore();
        g.strokeStyle = '#0a1220'; g.lineWidth = 4; rrect(g, x + 12, y + 12, ww - 24, hh - 24, 6); g.stroke();
      }
    });
    addPlane(group, THREE, cctv, 6.2, 3.1, 118.6, 3.25, -4.47);
    const cctvGlow = addHalo('#4fd6e6', 6.0, 118.6, 3.25, -4.2, 0.18, 1.8, 0.3);
    flashes.push({ sp: cctvGlow, phase: 0.3, kind: 'flicker' });

    // wall clock with spinning hands
    const clockTex = canvasTex(THREE, 512, 512, (g, w, h) => {
      g.clearRect(0, 0, w, h);
      g.beginPath(); g.arc(w / 2, h / 2, 232, 0, Math.PI * 2); g.fillStyle = '#ece6d2'; g.fill(); g.lineWidth = 22; g.strokeStyle = '#0c1626'; g.stroke();
      g.fillStyle = '#1a2230'; g.textAlign = 'center'; g.textBaseline = 'middle'; g.font = '900 52px Arial, sans-serif';
      g.fillText('12', w / 2, 96); g.fillText('3', 420, h / 2); g.fillText('6', w / 2, 422); g.fillText('9', 92, h / 2);
      for (let i = 1; i < 12; i++) { if (i % 3 === 0) continue; const a = (i / 12) * Math.PI * 2; g.fillStyle = '#1a2230'; g.beginPath(); g.arc(w / 2 + Math.sin(a) * 196, h / 2 - Math.cos(a) * 196, i % 1 === 0 ? 9 : 5, 0, 7); g.fill(); }
      g.fillStyle = '#b13b30'; g.font = '900 30px Arial, sans-serif'; g.fillText('ZEIT', w / 2, 300);
    });
    addPlane(group, THREE, clockTex, 2.5, 2.5, 123.55, 3.75, -4.47, { transparent: true });
    const hands = new THREE.Group(); hands.position.set(123.55, 3.75, -4.4); group.add(hands);
    const handMat = new THREE.MeshBasicMaterial({ color: '#141a26' });
    const hourHand = new THREE.Mesh(new THREE.BoxGeometry(0.13, 0.72, 0.04).translate(0, 0.3, 0), handMat);
    const minHand = new THREE.Mesh(new THREE.BoxGeometry(0.1, 1.06, 0.04).translate(0, 0.48, 0), new THREE.MeshBasicMaterial({ color: '#b13b30' }));
    hands.add(hourHand, minHand);
    const pin = new THREE.Mesh(new THREE.CircleGeometry(0.12, 16), new THREE.MeshBasicMaterial({ color: '#ffd36a', side: THREE.DoubleSide })); pin.position.z = 0.03; hands.add(pin);
    anim.push((t) => { minHand.rotation.z = -t * 2.2; hourHand.rotation.z = -t * 0.18 + 1.1; });

    // server rack LEDs
    const lr = rng(555);
    for (let i = 0; i < 10; i++) {
      const x = 114.75 + (i % 2) * 0.34 + Math.floor(i / 6) * 0.55, y = 0.5 + (i % 5) * 0.42, z = -3.13;
      const col = ['#6ff0a0', '#ff5a5a', '#ffd36a'][Math.floor(lr() * 3)];
      flashes.push({ sp: addHalo(col, 0.6, x, y, z, 0.7, 3 + lr() * 3, lr() * 6), phase: lr() * 6, kind: 'blink' });
    }
    // warm desk lamp glow
    addHalo('#ffcf8a', 2.2, 118.4, 2.2, -2.6, 0.32, 2.2, 0.6);
  }

  // =====================================================================================
  // ZONE 150 — ASYLUM OFFICE (twist)
  // =====================================================================================
  {
    const doc = canvasTex(THREE, 640, 760, (g, w, h) => {
      g.fillStyle = '#efe6cf'; g.fillRect(0, 0, w, h); g.strokeStyle = '#b8aa88'; g.lineWidth = 10; g.strokeRect(8, 8, w - 16, h - 16);
      g.textAlign = 'left'; g.textBaseline = 'middle'; g.fillStyle = '#2a3550'; g.font = '900 64px Arial, sans-serif'; g.fillText('ASYLANT', 44, 72);
      g.fillStyle = '#b13b30'; g.font = 'bold 26px Arial, sans-serif'; g.fillText('ANTRAG · FORMULAR 14-B', 46, 122);
      g.fillStyle = '#2a3550'; g.fillRect(40, 146, w - 80, 5);
      // photo box with male silhouette
      g.fillStyle = '#cfd8de'; g.fillRect(48, 178, 210, 250); g.strokeStyle = '#2a3550'; g.lineWidth = 6; g.strokeRect(48, 178, 210, 250);
      g.fillStyle = '#3a4a60'; g.beginPath(); g.ellipse(153, 268, 46, 52, 0, 0, Math.PI * 2); g.fill();
      g.beginPath(); g.moveTo(72, 428); g.quadraticCurveTo(80, 344, 112, 322); g.lineTo(194, 322); g.quadraticCurveTo(226, 344, 234, 428); g.closePath(); g.fill();
      g.fillStyle = '#f2ead2'; g.font = 'bold 20px Arial, sans-serif'; g.textAlign = 'center'; g.fillText('FOTO', 153, 446);
      // text lines
      const r = rng(1502); g.fillStyle = '#8f8468'; for (let i = 0; i < 8; i++) g.fillRect(300, 196 + i * 28, 270 * (0.65 + r() * 0.35), 8);
      // fingerprint
      g.save(); g.translate(430, 500); g.strokeStyle = '#2a2a36'; g.lineWidth = 7; g.lineCap = 'round';
      for (let i = 1; i <= 8; i++) { g.beginPath(); g.ellipse(0, 0, i * 15, i * 20, 0.25, 0.2, Math.PI * 1.85); g.stroke(); }
      g.restore();
      g.strokeStyle = '#c8392e'; g.lineWidth = 8; g.beginPath(); g.arc(430, 500, 148, 0, Math.PI * 2); g.stroke();
      // red stamp
      g.save(); g.translate(w / 2, 668); g.rotate(-0.09); g.strokeStyle = '#c8392e'; g.lineWidth = 8; g.strokeRect(-235, -40, 470, 80);
      g.fillStyle = '#c8392e'; g.textAlign = 'center'; g.font = '900 52px Arial, sans-serif'; g.fillText('DNA-TREFFER', 0, 4); g.restore();
    });
    addPlane(group, THREE, doc, 2.55, 3.03, 148.9, 3.1, -4.47);

    const match = canvasTex(THREE, 760, 520, (g, w, h) => {
      g.fillStyle = '#140b1a'; g.fillRect(0, 0, w, h);
      g.strokeStyle = '#ff4a5a'; g.lineWidth = 12; g.strokeRect(10, 10, w - 20, h - 20);
      // faint double helix behind the text, across the whole board
      for (const [sign, col] of [[1, 'rgba(95,240,255,0.42)'], [-1, 'rgba(255,122,208,0.42)']]) {
        g.save(); g.strokeStyle = col; g.lineWidth = 10; g.lineCap = 'round'; g.shadowColor = col; g.shadowBlur = 14; g.beginPath();
        for (let x = 44; x <= w - 44; x += 5) { const y = 265 + sign * Math.sin((x - 44) * 0.043) * 132; x === 44 ? g.moveTo(x, y) : g.lineTo(x, y); }
        g.stroke(); g.restore();
      }
      g.textAlign = 'center'; g.textBaseline = 'middle';
      g.save(); g.shadowColor = '#ff4a5a'; g.shadowBlur = 24; g.fillStyle = '#ff5a6a'; g.font = '900 122px Arial, sans-serif'; g.fillText('MATCH!', w / 2, 164); g.restore();
      g.fillStyle = '#fff4f4'; g.font = '900 52px Arial, sans-serif'; g.fillText('PHANTOM-DNA', w / 2, 274);
      g.fillStyle = '#ffd36a'; g.font = 'bold 30px Arial, sans-serif'; g.fillText('PROBE: ASYLBEWERBER', w / 2, 352);
      // warning triangle in the bottom-left corner
      g.fillStyle = '#ff4a5a'; g.beginPath(); g.moveTo(92, 412); g.lineTo(128, 478); g.lineTo(56, 478); g.closePath(); g.fill();
      g.fillStyle = '#140b1a'; g.font = '900 46px Arial, sans-serif'; g.fillText('!', 92, 457);
    });
    addPlane(group, THREE, match, 3.35, 2.29, 151.85, 3.22, -4.47);
    flashes.push({ sp: addHalo('#ff4a5a', 4.4, 151.85, 3.22, -4.2, 0.3, 3.6, 0.2), phase: 0.2, kind: 'flicker' });

    // cyan "?" overlay on the document when the doubt starts ("ولا الغلط في حتة تانية خالص؟")
    const twistQ = canvasTex(THREE, 640, 760, (g, w, h) => {
      g.clearRect(0, 0, w, h);
      g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillStyle = '#5ff0ff'; g.strokeStyle = '#0a2030'; g.lineWidth = 18; g.font = '900 270px Arial, sans-serif';
      g.shadowColor = '#5ff0ff'; g.shadowBlur = 28; g.strokeText('?', w / 2, 250); g.fillText('?', w / 2, 250); g.shadowBlur = 0;
      g.strokeStyle = '#0a2030'; g.lineWidth = 14; g.font = '900 54px Arial, sans-serif';
      g.strokeText('ANDERSWO?', w / 2, 440); g.fillStyle = '#ffd36a'; g.fillText('ANDERSWO?', w / 2, 440);
    });
    const twistMesh = addPlane(group, THREE, twistQ, 2.55, 3.03, 148.9, 3.1, -4.36, { transparent: true, opacity: 0, depthWrite: false });
    anim.push((t) => { const on = t >= 31.9 && t < 44.0; twistMesh.visible = on; twistMesh.material.opacity = on ? 0.6 + 0.35 * Math.abs(Math.sin(t * 5.5)) : 0; });

    // small desk readout
    const desk = canvasTex(THREE, 320, 180, (g, w, h) => {
      g.fillStyle = '#08202c'; g.fillRect(0, 0, w, h); g.strokeStyle = '#39d6c6'; g.lineWidth = 6; g.strokeRect(4, 4, w - 8, h - 8);
      g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillStyle = '#8ff4ea'; g.font = 'bold 26px Arial, sans-serif'; g.fillText('DNA-VERGLEICH', w / 2, 44);
      g.fillStyle = '#39d6c6'; g.fillRect(34, 78, 252, 34); g.fillStyle = '#ffd36a'; g.fillRect(34, 78, 252 * 0.98, 34);
      g.fillStyle = '#08202c'; g.font = '900 28px Arial, sans-serif'; g.fillText('100%', w / 2, 97);
      g.fillStyle = '#8ff4ea'; g.font = 'bold 22px Arial, sans-serif'; g.fillText('PROBE 40 / 40', w / 2, 142);
    });
    addPlane(group, THREE, desk, 1.24, 0.7, 152.0, 1.82, -2.46);
  }

  // =====================================================================================
  // ZONE 180 — STERILE SWAB LAB (macro clue)
  // =====================================================================================
  {
    const poster = canvasTex(THREE, 880, 600, (g, w, h) => {
      g.fillStyle = '#0d3440'; g.fillRect(0, 0, w, h); g.strokeStyle = '#5fd6e6'; g.lineWidth = 12; g.strokeRect(12, 12, w - 24, h - 24);
      g.textAlign = 'center'; g.textBaseline = 'middle';
      g.fillStyle = '#eafcff'; g.font = '900 46px Arial, sans-serif'; g.fillText('BAUMWOLLE-TUPFER', w / 2, 60);
      // left: swab drawing
      g.save(); g.translate(230, 330); g.rotate(-0.5);
      g.fillStyle = '#e8dcc0'; g.fillRect(-18, -60, 36, 270);
      g.fillStyle = '#fbfaf4'; g.strokeStyle = '#b9c8cc'; g.lineWidth = 6;
      g.beginPath(); g.ellipse(0, -130, 86, 122, 0, 0, Math.PI * 2); g.fill(); g.stroke();
      g.beginPath(); g.ellipse(-52, -196, 46, 58, 0.4, 0, Math.PI * 2); g.fill(); g.stroke();
      g.beginPath(); g.ellipse(58, -70, 44, 52, -0.4, 0, Math.PI * 2); g.fill(); g.stroke();
      g.restore();
      // right: steril badge + DNA
      g.fillStyle = '#1c7a58'; g.strokeStyle = '#9dffd0'; g.lineWidth = 10; rrect(g, 470, 124, 340, 128, 26); g.fill(); g.stroke();
      g.fillStyle = '#eafff2'; g.font = '900 74px Arial, sans-serif'; g.fillText('STERILE ✓', 640, 190);
      // DNA helix small
      for (const [sign, col] of [[1, '#5ff0ff'], [-1, '#ff7ad0']]) {
        g.save(); g.strokeStyle = col; g.lineWidth = 11; g.lineCap = 'round'; g.shadowColor = col; g.shadowBlur = 18; g.beginPath();
        for (let x = 486; x <= 800; x += 5) { const y = 380 + sign * Math.sin((x - 486) * 0.052) * 62; x === 486 ? g.moveTo(x, y) : g.lineTo(x, y); }
        g.stroke(); g.restore();
      }
      g.fillStyle = '#ffd36a'; g.font = '900 62px Arial, sans-serif'; g.fillText('DNA BLEIBT!', 640, 506);
      g.fillStyle = '#8fe8ff'; g.font = 'bold 32px Arial, sans-serif'; g.fillText('100% STERIL · DNA · ?', w / 2, 562);
    });
    addPlane(group, THREE, poster, 4.4, 3.0, 180.5, 3.12, -4.47);
    flashes.push({ sp: addHalo('#5fe6a0', 3.6, 179.0, 4.8, -4.2, 0.22, 2.0, 0.3), phase: 0.3, kind: 'pulse' });

    // hero giant cotton swab with the glowing DNA helix wrapped around its tip
    {
      const g = new THREE.Group(); g.position.set(180.35, 2.85, -3.65); g.rotation.z = -0.6; group.add(g);
      const { group: sw, tip } = makeSwab(THREE, 3.9, 1.55, '#e8dcc0'); g.add(sw);
      // helix around the tip region (two strands of beads)
      const cyan = new THREE.MeshBasicMaterial({ color: '#6ff4ff' }), pink = new THREE.MeshBasicMaterial({ color: '#ff7ad0' });
      const N = 30;
      for (let i = 0; i < N; i++) {
        const a = i * 0.62, ly = -1.05 + i * 0.038;
        const off = 0.62;
        const s1 = new THREE.Mesh(new THREE.SphereGeometry(0.075, 6, 6), i % 2 ? cyan : pink); s1.position.set(Math.cos(a) * off, ly, Math.sin(a) * off); tip.add(s1);
        const s2 = new THREE.Mesh(new THREE.SphereGeometry(0.075, 6, 6), i % 2 ? pink : cyan); s2.position.set(-Math.cos(a) * off, ly, -Math.sin(a) * off); tip.add(s2);
      }
      // glowing halo at the tip: compute roughly in world space: tip world ~ (180.35 + 2.65*sin(0.6), 2.85 + 2.65*cos(0.6)) = (181.85, 5.04)
      const cy = 4.95, cx = 181.65;
      addHalo('#5ff0ff', 2.6, cx, cy, -3.3, 0.5, 2.4, 0.0);
      addHalo('#ff7ad0', 1.7, cx + 0.1, cy + 0.1, -3.25, 0.35, 2.8, 1.1);
      // sparkles
      const sr = rng(18018);
      for (let i = 0; i < 7; i++) addHalo(i % 2 ? '#5ff0ff' : '#ff9ae0', 0.28 + sr() * 0.25, 180.1 + sr() * 3.2, 2.0 + sr() * 2.5, -3.1 + sr() * 1.2, 0.55, 1.8 + sr(), sr() * 6);
    }

    // row of identical smaller swabs in rack on the bench, every tip has the same cyan DNA glow
    for (const [i, x] of [177.95, 178.65, 182.15, 182.85].entries()) {
      const { group: sw } = makeSwab(THREE, 1.85, 0.62, '#e8dcc0');
      sw.position.set(x, 2.2, -2.8); group.add(sw);
      addHalo('#5ff0ff', 0.95, x, 3.3, -2.55, 0.5, 2.1 + i * 0.2, i * 1.3);
    }

    // UV overhead glows
    flashes.push({ sp: addHalo('#b28cff', 4.4, 180.5, 5.15, -1.4, 0.32, 3.0, 0.0), phase: 0.0, kind: 'flicker' });
    flashes.push({ sp: addHalo('#b28cff', 2.6, 178.4, 4.5, -1.4, 0.22, 2.4, 1.2), phase: 1.2, kind: 'pulse' });
    flashes.push({ sp: addHalo('#b28cff', 2.6, 182.6, 4.5, -1.4, 0.22, 2.4, 2.4), phase: 2.4, kind: 'pulse' });
  }

  // =====================================================================================
  // ZONE 210 — SWAB PACKING FACTORY (the Phantom at work)
  // =====================================================================================
  {
    // conveyor belt on top of the kit counter (top y 1.05)
    const belt = new THREE.Mesh(new THREE.BoxGeometry(7.6, 0.14, 1.42), new THREE.MeshBasicMaterial({ color: '#2f3a3c' }));
    belt.position.set(211.0, 1.13, -1.7); group.add(belt);
    for (const z of [-0.95, -2.45]) {
      const rail = new THREE.Mesh(new THREE.BoxGeometry(7.7, 0.22, 0.12), new THREE.MeshBasicMaterial({ color: '#47605b' }));
      rail.position.set(211.0, 1.17, z); group.add(rail);
    }
    for (let i = 0; i < 9; i++) {
      const st = new THREE.Mesh(new THREE.BoxGeometry(0.1, 0.02, 1.36), new THREE.MeshBasicMaterial({ color: i % 2 ? '#3a4648' : '#283234' }));
      st.position.set(207.5 + i * 0.86, 1.205, -1.7); group.add(st);
    }
    // small swabs lying on the belt front
    for (let i = 0; i < 12; i++) {
      const x = 207.65 + i * 0.57, z = -1.08, y = 1.3;
      const stick = new THREE.Mesh(new THREE.CylinderGeometry(0.025, 0.025, 0.86, 6), new THREE.MeshBasicMaterial({ color: '#e8dcc0' }));
      stick.rotation.z = Math.PI / 2; stick.position.set(x, y, z); group.add(stick);
      const tipM = new THREE.Mesh(new THREE.SphereGeometry(0.1, 8, 6), new THREE.MeshBasicMaterial({ color: '#fbfaf4' }));
      tipM.position.set(x + 0.46, y, z); group.add(tipM);
      if (i % 3 === 0) addHalo('#5ff0ff', 0.42, x + 0.46, y, z + 0.05, 0.5, 2.0 + i * 0.13, i * 0.7);
    }
    // labels on the swab boxes on the belt
    const labelTex = canvasTex(THREE, 256, 96, (g, w, h) => {
      g.fillStyle = '#f6faf8'; g.fillRect(0, 0, w, h); g.strokeStyle = '#1c5548'; g.lineWidth = 6; g.strokeRect(3, 3, w - 6, h - 6);
      g.fillStyle = '#1c6a4e'; g.fillRect(0, 0, w, 20);
      g.fillStyle = '#173e34'; g.textAlign = 'center'; g.textBaseline = 'middle'; g.font = '900 27px Arial, sans-serif'; g.fillText('STERILE SWABS', w / 2, 58);
    });
    for (const x of [207.9, 209.2, 210.5, 211.8, 213.1, 214.4]) addPlane(group, THREE, labelTex, 0.82, 0.3, x, 1.27, -1.24);

    // packing infographic poster on the wall
    const pack = canvasTex(THREE, 760, 700, (g, w, h) => {
      g.fillStyle = '#f0ead6'; g.fillRect(0, 0, w, h); g.strokeStyle = '#1c5548'; g.lineWidth = 14; g.strokeRect(12, 12, w - 24, h - 24);
      g.textAlign = 'center'; g.textBaseline = 'middle';
      g.fillStyle = '#1c5548'; g.font = '900 62px Arial, sans-serif'; g.fillText('SWAB PACKING', w / 2, 70);
      // three stations
      const station = (cx, label, draw) => {
        g.fillStyle = '#ffffff'; g.strokeStyle = '#1c5548'; g.lineWidth = 7; rrect(g, cx - 104, 130, 208, 250, 22); g.fill(); g.stroke(); draw(cx);
        g.fillStyle = '#1c5548'; g.font = '900 28px Arial, sans-serif'; g.fillText(label, cx, 418);
      };
      station(140, '1 · TUPFER', (cx) => { g.save(); g.translate(cx, 270); g.rotate(-0.4); g.fillStyle = '#e8dcc0'; g.fillRect(-9, -30, 18, 140); g.fillStyle = '#fbfaf4'; g.strokeStyle = '#b9c8cc'; g.lineWidth = 5; g.beginPath(); g.ellipse(0, -66, 42, 60, 0, 0, 7); g.fill(); g.stroke(); g.restore(); });
      station(380, '2 · VERPACKEN', (cx) => { g.fillStyle = '#d2a66a'; g.strokeStyle = '#7a5310'; g.lineWidth = 6; rrect(g, cx - 66, 214, 132, 104, 12); g.fill(); g.stroke(); g.fillStyle = '#f6faf8'; g.fillRect(cx - 44, 244, 88, 38); g.fillStyle = '#1c6a4e'; g.font = '900 17px Arial, sans-serif'; g.fillText('STERILE', cx, 264); });
      station(620, '3 · VERSAND', (cx) => { g.fillStyle = '#d2a66a'; g.strokeStyle = '#7a5310'; g.lineWidth = 6; rrect(g, cx - 72, 222, 100, 80, 10); g.fill(); g.stroke(); g.fillStyle = '#2f5a8a'; rrect(g, cx - 4, 236, 76, 66, 8); g.fill(); g.fillStyle = '#16202a'; g.beginPath(); g.arc(cx - 38, 314, 18, 0, 7); g.fill(); g.beginPath(); g.arc(cx + 36, 314, 18, 0, 7); g.fill(); });
      // arrows between stations
      g.strokeStyle = '#c8392e'; g.lineWidth = 12; g.lineCap = 'round';
      for (const [x1, x2] of [[262, 276], [502, 516]]) { g.beginPath(); g.moveTo(x1, 255); g.lineTo(x2, 255); g.stroke(); }
      // sterile stamp
      g.fillStyle = '#1c7a58'; g.strokeStyle = '#9dffd0'; g.lineWidth = 8; rrect(g, 160, 474, 440, 120, 24); g.fill(); g.stroke();
      g.fillStyle = '#eafff2'; g.font = '900 66px Arial, sans-serif'; g.fillText('100% STERIL ✓', w / 2, 535);
      g.fillStyle = '#1c5548'; g.font = 'bold 30px Arial, sans-serif'; g.fillText('JEDE TÜTE · JEDER TUPFER', w / 2, 646);
    });
    addPlane(group, THREE, pack, 3.7, 3.4, 213.1, 3.25, -4.72);

    // carton labels on the floor boxes
    for (const [x, y, z] of [[207.5, 0.42, -0.06], [214.8, 0.45, 0.67]]) addPlane(group, THREE, labelTex, 0.62, 0.32, x, y, z);

    // the little Phantom mascot (winking ghost) floating beside the innocent worker
    const ghostTex = canvasTex(THREE, 360, 460, (g, w, h) => {
      g.clearRect(0, 0, w, h);
      g.save(); g.shadowColor = '#8fe8ff'; g.shadowBlur = 22;
      const gr = g.createLinearGradient(0, 40, 0, 440); gr.addColorStop(0, '#ffffff'); gr.addColorStop(1, '#c8f2ff');
      g.fillStyle = gr; g.strokeStyle = '#3aa8cc'; g.lineWidth = 10; g.lineJoin = 'round';
      g.beginPath();
      g.moveTo(60, 230);
      g.quadraticCurveTo(60, 40, 180, 40);
      g.quadraticCurveTo(300, 40, 300, 230);
      g.lineTo(300, 372);
      g.quadraticCurveTo(280, 416, 250, 386);
      g.quadraticCurveTo(220, 430, 190, 388);
      g.quadraticCurveTo(160, 430, 130, 388);
      g.quadraticCurveTo(100, 424, 72, 380);
      g.lineTo(60, 230); g.closePath(); g.fill(); g.stroke();
      // arms
      g.beginPath(); g.ellipse(44, 260, 26, 46, -0.5, 0, Math.PI * 2); g.fill(); g.stroke();
      g.beginPath(); g.ellipse(316, 260, 26, 46, 0.5, 0, Math.PI * 2); g.fill(); g.stroke();
      g.restore();
      // eyes: left open, right winking
      g.fillStyle = '#1a2a3a'; g.beginPath(); g.ellipse(132, 200, 22, 30, 0, 0, Math.PI * 2); g.fill();
      g.fillStyle = '#ffffff'; g.beginPath(); g.arc(124, 190, 8, 0, 7); g.fill();
      g.strokeStyle = '#1a2a3a'; g.lineWidth = 12; g.lineCap = 'round'; g.beginPath(); g.moveTo(210, 202); g.quadraticCurveTo(230, 180, 250, 202); g.stroke();
      // smile
      g.beginPath(); g.moveTo(168, 258); g.quadraticCurveTo(190, 282, 212, 258); g.stroke();
      // cheeks
      g.fillStyle = 'rgba(255,140,170,0.55)'; g.beginPath(); g.ellipse(106, 246, 22, 13, 0, 0, 7); g.fill(); g.beginPath(); g.ellipse(262, 246, 22, 13, 0, 0, 7); g.fill();
    });
    const ghostMat = new THREE.MeshBasicMaterial({ map: ghostTex, transparent: true, depthWrite: false });
    const ghost = new THREE.Mesh(new THREE.PlaneGeometry(0.95, 1.21), ghostMat);
    ghost.position.set(211.42, 3.4, 1.15); group.add(ghost);
    const ghostGlow = addHalo('#7fe6ff', 2.0, 211.42, 3.4, 1.02, 0.4, 2.2, 0.0);
    flashes.push({ sp: ghostGlow, phase: 0.0, kind: 'pulse' });
    anim.push((t) => { ghost.position.y = 3.4 + Math.sin(t * 2.1) * 0.11; ghost.rotation.z = Math.sin(t * 1.6) * 0.055; ghostGlow.position.y = ghost.position.y; });

    // warm overhead lamp glows
    flashes.push({ sp: addHalo('#ffe0a0', 3.4, 209.4, 5.0, -1.3, 0.26, 2.2, 0.0), phase: 0.0, kind: 'pulse' });
    flashes.push({ sp: addHalo('#ffe0a0', 3.4, 212.4, 5.0, -1.3, 0.26, 2.2, 1.5), phase: 1.5, kind: 'pulse' });
  }

  // =====================================================================================
  // per-frame animation (pure in t)
  // =====================================================================================
  const prevUpdate = set.update;
  function update(t) {
    prevUpdate?.(t);
    for (const h of halos) h.sp.material.opacity = h.base * (0.88 + 0.12 * Math.sin(t * h.speed + h.phase));
    for (const f of flashes) {
      if (f.kind === 'beacon') f.sp.material.opacity = 0.16 + 0.52 * Math.pow(Math.max(0, Math.sin(t * 5.2 + f.phase)), 2);
      else if (f.kind === 'flash') {
        const s = Math.sin(t * 7.3 + f.phase); const k = s > 0.94 ? (s - 0.94) / 0.06 : 0;
        f.sp.material.opacity = k * 0.95; const sc = f.baseScale * (0.7 + k * 0.6); f.sp.scale.set(sc, sc, 1);
      }
      else if (f.kind === 'flicker') f.sp.material.opacity = f.sp.material.opacity ? Math.max(0.07, 0.2 + 0.1 * Math.sin(t * 9 + f.phase) + 0.04 * Math.sin(t * 23)) : 0;
      // pulse keeps the halo loop value
    }
    for (const fn of anim) fn(t);
  }

  return { ...set, group, casters, update };
}
