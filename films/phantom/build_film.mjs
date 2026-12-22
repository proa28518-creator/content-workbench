// "الشبح" (The Phantom of Heilbronn) — builds film.json from voice/lines.json and the 27-shot storyboard.
// Run from the film folder: node build_film.mjs
//
// One continuous world, eight far-apart places along x (see world.js):
//  0 crime alley · 30 three-countries board · 60 DNA lab · 90 Phantom HQ · 120 CCTV room ·
//  150 asylum office · 180 sterile swab lab · 210 swab packing factory.
// Rules: fov 28-36, continuous gentle moves (path / push), cuts land on storyboard times;
// every cast member is either a track-backed spec (boss, engineer, inspector, passenger, townsperson, tycoon)
// or greta (the innocent swab worker: red polka-dot headscarf, green cardigan).
import fs from 'node:fs';
import path from 'node:path';

const here = path.dirname(new URL(import.meta.url).pathname);
const lines = JSON.parse(fs.readFileSync(path.join(here, 'voice/lines.json'), 'utf8'));

const F = (t, eyes, brow, mouth) => ({ t, eyes, brow, mouth });
const K = (t, pos, target, fov, roll = 0, extra = {}) => ({ t, pos, target, fov, roll, ...extra });
const shot = (t0, t1, camera) => ({ t0, t1, camera });
const pathShot = (t0, t1, keys) => shot(t0, t1, { move: 'path', keys });
const pushShot = (t0, t1, from, to) => shot(t0, t1, { move: 'push', t0, t1, ease: 'outCubic', from, to });

// ---------------------------------------------------------------------------------------
// CAST (25 actors across 8 zones)
// ---------------------------------------------------------------------------------------
const cast = {
  // ZONE 0 — crime alley (x 0)
  inspector_a: { spec: 'inspector', at: [-1.0, 0.8], ry: 8 },
  boss_a:      { spec: 'boss',      at: [0.95, 0.5], ry: -8 },

  // ZONE 30 — three-countries board (x 30): theft / map / murder
  boss_theft:       { spec: 'boss',      at: [27.95, 0.9], ry: 16 },
  inspector_map:    { spec: 'inspector', at: [29.5, 0.6], ry: -8 },
  boss_map:         { spec: 'boss',      at: [30.6, 0.8], ry: -10 },
  inspector_murder: { spec: 'inspector', at: [32.2, 0.8], ry: -14 },

  // ZONE 60 — DNA lab (x 60)
  engineer_dna:  { spec: 'engineer',  at: [59.25, 0.8], ry: 10 },
  inspector_dna: { spec: 'inspector', at: [60.85, 0.5], ry: -8 },

  // ZONE 90 — Phantom HQ press room (x 90)
  reporter_l:       { spec: 'passenger',   at: [88.9, 1.3], ry: -18 },
  boss_hq:          { spec: 'boss',        at: [90.0, 0.7], ry: 0 },
  reporter_r:       { spec: 'townsperson', at: [91.1, 1.3], ry: 18 },
  inspector_reward: { spec: 'inspector',   at: [92.35, 0.6], ry: 12 },
  boss_reward:      { spec: 'tycoon',      at: [94.65, 0.9], ry: -6 },

  // ZONE 120 — CCTV control room (x 120)
  inspector_cctv: { spec: 'inspector', at: [119.25, 0.8], ry: -8 },
  engineer_cctv:  { spec: 'engineer',  at: [120.55, 0.45], ry: 10 },

  // ZONE 150 — asylum office (x 150)
  applicant:        { spec: 'townsperson', at: [148.75, 0.95], ry: 16 },
  inspector_asylum: { spec: 'inspector',   at: [150.4, 0.5], ry: -8 },
  analyst:          { spec: 'engineer',    at: [150.65, 0.9], ry: -14 },
  inspector_match:  { spec: 'inspector',   at: [153.05, 0.6], ry: 14 },

  // ZONE 180 — sterile swab lab (x 180)
  engineer_swab:  { spec: 'engineer',  at: [179.75, 0.8], ry: 8 },
  inspector_swab: { spec: 'inspector', at: [180.65, 0.5], ry: -8 },

  // ZONE 210 — swab packing factory (x 210): the pursuers and the innocent "Phantom"
  boss_factory:      { spec: 'boss',      at: [209.5, 0.8], ry: 10 },
  inspector_factory: { spec: 'inspector', at: [210.45, 0.55], ry: -6 },
  greta:             { spec: 'greta',     at: [212.1, 0.8], ry: -6 },
};

// ---------------------------------------------------------------------------------------
// ACTS — face beats land on the joke / clue words; a few small arm clips
// ---------------------------------------------------------------------------------------
const acts = {
  inspector_a: {
    face: [F(0, 'open', 'knit', 'flat'), F(0.7, 'half', 'down', 'flat'), F(1.5, 'angry', 'knit', 'grid'),
      F(2.34, 'smug', 'on', 'smirk'), F(3.5, 'wide', 'up', 'o')],
    look: [{ t: 0, at: [0.2, 2.4, 0] }, { t: 2.34, at: [2.6, 3.25, -4.4] }],
    clips: [
      { name: 'akimbo', t0: 0.5, params: { side: 'L' }, in: 2 },
      { name: 'point', t0: 2.5, params: { side: 'R', dir: [0.7, 0.5, 0.15] }, in: 1, hold: 1.5, out: 6 },
    ],
  },
  boss_a: {
    face: [F(0, 'open', 'down', 'flat'), F(1.1, 'angry', 'knit', 'grid'), F(2.6, 'smug', 'on', 'smirk'),
      F(3.9, 'half', 'worried', 'smirk')],
    look: [{ t: 0, at: [-1.0, 2.3, 0.4] }, { t: 2.34, at: [2.6, 3.25, -4.4] }],
    clips: [
      { name: 'akimbo', t0: 0.4, params: { side: 'both' }, in: 2 },
      { name: 'point', t0: 2.7, params: { side: 'R', dir: [0.65, 0.55, 0.15] }, in: 1, hold: 1.2, out: 6 },
    ],
  },

  boss_theft: {
    face: [F(4.56, 'open', 'knit', 'flat'), F(4.95, 'angry', 'knit', 'grid'), F(5.2, 'smug', 'on', 'smirk')],
    look: [{ t: 4.56, at: [27.35, 3.0, -4.3] }, { t: 5.05, at: [27.6, 2.4, 9] }],
    clips: [{ name: 'point', t0: 4.6, params: { side: 'R', dir: [-0.6, 0.6, 0.15] }, in: 1, hold: 0.5, out: 6 }],
  },
  inspector_murder: {
    face: [F(5.34, 'wide', 'up', 'o'), F(5.8, 'smug', 'on', 'smirk'), F(6.2, 'half', 'knit', 'tight')],
    look: [{ t: 5.34, at: [32.75, 3.0, -4.3] }],
    clips: [{ name: 'point', t0: 5.45, params: { side: 'R', dir: [0.4, 0.6, 0.15] }, in: 1, hold: 0.8, out: 6 }],
  },
  boss_map: {
    face: [F(6.66, 'open', 'knit', 'flat'), F(7.2, 'smug', 'on', 'smirk'), F(8.2, 'wide', 'up', 'o')],
    look: [{ t: 6.66, at: [30.05, 3.0, -4.3] }],
    clips: [{ name: 'point', t0: 6.75, params: { side: 'L', dir: [-0.45, 0.7, 0.1] }, in: 1, hold: 1.4, out: 6 }],
  },
  inspector_map: {
    face: [F(6.66, 'open', 'knit', 'flat'), F(7.4, 'half', 'down', 'flat'), F(8.1, 'wide', 'worried', 'o')],
    look: [{ t: 6.66, at: [30.05, 3.0, -4.3] }],
  },

  engineer_dna: {
    face: [F(8.62, 'open', 'knit', 'flat'), F(9.4, 'open', 'up', 'smile'), F(10.5, 'smug', 'on', 'smirk'),
      F(11.42, 'smug', 'on', 'smirk'), F(12.66, 'wide', 'worried', 'o'), F(13.6, 'half', 'worried', 'tight')],
    look: [{ t: 8.62, at: [60.2, 3.15, -4.4] }, { t: 11.42, at: [59.45, 2.4, 9] }, { t: 12.66, at: [60.2, 3.15, -4.4] }],
    clips: [
      { name: 'point', t0: 9.0, params: { side: 'L', dir: [0.5, 0.6, 0.15] }, in: 1, hold: 1.4, out: 6 },
      { name: 'hand_to_temple', t0: 12.9, params: { side: 'R', hold: 28, down: true }, in: 2 },
    ],
  },
  inspector_dna: {
    face: [F(8.62, 'open', 'knit', 'flat'), F(9.6, 'smug', 'on', 'smile'), F(10.9, 'wide', 'up', 'o'),
      F(12.7, 'open', 'worried', 'tight'), F(13.8, 'wide', 'worried', 'o')],
    look: [{ t: 8.62, at: [60.2, 3.15, -4.4] }, { t: 11.0, at: [59.45, 2.4, 0.8] }],
  },

  boss_hq: {
    face: [F(14.7, 'smug', 'on', 'smirk'), F(15.16, 'wide', 'up', 'o'), F(15.7, 'angry', 'knit', 'grid'),
      F(16.6, 'smug', 'on', 'smirk')],
    look: [{ t: 14.7, at: [90.15, 3.4, -4.4] }],
    clips: [{ name: 'point', t0: 15.1, params: { side: 'R', dir: [0.1, 0.8, 0.15] }, in: 1, hold: 1.0, out: 6 }],
  },
  reporter_l: {
    face: [F(14.7, 'wide', 'up', 'o'), F(15.6, 'open', 'up', 'smile'), F(16.6, 'wide', 'up', 'o')],
    look: [{ t: 14.7, at: [90.15, 3.4, -4.4] }],
  },
  reporter_r: {
    face: [F(14.7, 'wide', 'up', 'o'), F(15.8, 'smug', 'on', 'smirk')],
    look: [{ t: 14.7, at: [90.15, 3.4, -4.4] }, { t: 15.8, at: [90.0, 2.4, 0.7] }],
    clips: [{ name: 'point', t0: 15.75, params: { side: 'L', dir: [-0.15, 0.75, 0.1] }, in: 1, hold: 1.1, out: 6 }],
  },
  inspector_reward: {
    face: [F(17.26, 'open', 'knit', 'flat'), F(17.7, 'wide', 'up', 'o'), F(18.4, 'smug', 'on', 'smirk'),
      F(19.2, 'arc', 'up', 'crescent')],
    look: [{ t: 17.26, at: [93.45, 3.45, -4.4] }],
    clips: [{ name: 'point', t0: 17.6, params: { side: 'L', dir: [0.5, 0.55, 0.15] }, in: 1, hold: 1.3, out: 6 }],
  },
  boss_reward: {
    face: [F(17.26, 'smug', 'on', 'smirk'), F(18.4, 'arc', 'up', 'crescent'), F(19.5, 'smug', 'on', 'smirk')],
    look: [{ t: 17.26, at: [93.45, 3.45, -4.4] }],
    clips: [{ name: 'akimbo', t0: 17.5, params: { side: 'both' }, in: 2 }],
  },

  engineer_cctv: {
    face: [F(20.0, 'open', 'knit', 'flat'), F(20.9, 'half', 'down', 'flat'), F(21.94, 'half', 'knit', 'tight'),
      F(22.9, 'wide', 'worried', 'o'), F(23.9, 'smug', 'on', 'smirk')],
    clips: [{ name: 'hand_to_temple', t0: 20.2, params: { side: 'R', hold: 26, down: true }, in: 2 }],
  },
  inspector_cctv: {
    face: [F(20.0, 'open', 'up', 'flat'), F(20.8, 'half', 'down', 'flat'), F(21.94, 'wide', 'worried', 'o'),
      F(23.45, 'angry', 'knit', 'grid'), F(24.1, 'half', 'worried', 'flat')],
    look: [{ t: 21.94, at: [120.92, 4.0, -4.4] }, { t: 23.45, at: [120.55, 2.3, 0.45] }],
    clips: [{ name: 'shrug', t0: 23.45, params: { hold: 12 }, in: 1 }],
  },

  applicant: {
    face: [F(24.46, 'open', 'on', 'rest'), F(25.3, 'open', 'down', 'flat'), F(26.5, 'half', 'worried', 'tight'),
      F(30.32, 'wide', 'up', 'o'), F(30.9, 'half', 'knit', 'tight'), F(31.4, 'wide', 'worried', 'o'),
      F(32.0, 'open', 'up', 'flat'), F(32.8, 'open', 'worried', 'o')],
    clips: [{ name: 'shrug', t0: 30.95, params: { hold: 12 }, in: 1 }],
  },
  inspector_asylum: {
    face: [F(24.46, 'open', 'knit', 'flat'), F(25.4, 'smug', 'on', 'smirk'), F(26.4, 'wide', 'up', 'o')],
    look: [{ t: 24.46, at: [148.9, 3.1, -4.4] }, { t: 25.6, at: [148.75, 2.3, 0.95] }],
    clips: [{ name: 'point', t0: 25.1, params: { side: 'R', dir: [-0.55, 0.6, 0.1] }, in: 1, hold: 0.9, out: 6 }],
  },
  analyst: {
    face: [F(26.88, 'open', 'knit', 'flat'), F(27.68, 'wide', 'up', 'o'), F(29.4, 'smug', 'on', 'smirk'),
      F(30.05, 'wide', 'worried', 'o')],
    look: [{ t: 26.88, at: [151.85, 3.2, -4.4] }],
    clips: [{ name: 'point', t0: 27.6, params: { side: 'L', dir: [0.5, 0.55, 0.15] }, in: 1, hold: 1.5, out: 6 }],
  },
  inspector_match: {
    face: [F(26.88, 'open', 'knit', 'flat'), F(28.0, 'wide', 'up', 'o'), F(29.0, 'smug', 'on', 'smirk'),
      F(29.9, 'wide', 'worried', 'o')],
    look: [{ t: 26.88, at: [151.85, 3.2, -4.4] }, { t: 29.8, at: [150.65, 2.3, 0.9] }],
    clips: [{ name: 'shock_pop', t0: 30.02, params: { body: true, eyes: 'wide' }, in: 1 }],
  },

  engineer_swab: {
    face: [F(35.86, 'open', 'knit', 'flat'), F(36.4, 'smug', 'on', 'flat'), F(37.0, 'smug', 'on', 'smirk'),
      F(38.0, 'open', 'up', 'o'), F(40.0, 'open', 'knit', 'flat')],
    look: [{ t: 35.86, at: [180.65, 2.3, 0.5] }, { t: 37.9, at: [181.6, 4.7, -3.6] }],
    clips: [{ name: 'point', t0: 38.4, params: { side: 'R', dir: [0.35, 0.75, 0.1] }, in: 1, hold: 1.1, out: 6 }],
  },
  inspector_swab: {
    face: [F(35.86, 'open', 'knit', 'flat'), F(36.4, 'wide', 'down', 'flat'), F(37.1, 'smug', 'on', 'smirk'),
      F(38.2, 'wide', 'up', 'o'), F(40.1, 'smug', 'on', 'smirk')],
    look: [{ t: 35.86, at: [179.75, 2.3, 0.8] }, { t: 37.7, at: [181.6, 4.7, -3.6] }],
    clips: [{ name: 'point', t0: 37.7, params: { side: 'R', dir: [0.3, 0.75, 0.1] }, in: 1, hold: 1.4, out: 6 }],
  },

  boss_factory: {
    face: [F(44.24, 'angry', 'knit', 'grid'), F(45.5, 'half', 'down', 'flat'), F(47.2, 'open', 'knit', 'flat'),
      F(49.8, 'angry', 'knit', 'grid'), F(50.45, 'wide', 'up', 'o'), F(51.1, 'half', 'knit', 'tight')],
    look: [{ t: 44.24, at: [212.1, 2.4, 0.8] }, { t: 49.8, at: [212.1, 2.4, 0.8] }],
    clips: [{ name: 'point', t0: 50.0, params: { side: 'L', dir: [0.6, 0.3, 0.2] }, in: 1, hold: 0.8, out: 6 }],
  },
  inspector_factory: {
    face: [F(44.24, 'open', 'knit', 'flat'), F(46.0, 'half', 'down', 'flat'), F(48.6, 'wide', 'up', 'o'),
      F(49.8, 'open', 'knit', 'flat'), F(50.4, 'wide', 'worried', 'o'), F(51.2, 'half', 'worried', 'tight')],
    look: [{ t: 44.24, at: [212.1, 2.4, 0.8] }, { t: 49.8, at: [209.5, 2.3, 0.8] }],
    clips: [{ name: 'hand_to_temple', t0: 50.5, params: { side: 'R', hold: 24, down: true }, in: 2 }],
  },
  greta: {
    face: [F(44.24, 'open', 'on', 'smile'), F(44.96, 'wide', 'up', 'smile'), F(45.56, 'arc', 'up', 'crescent'),
      F(46.3, 'open', 'on', 'smile'), F(47.66, 'arc', 'up', 'crescent'), F(48.2, 'open', 'up', 'smile'),
      F(49.2, 'arc', 'up', 'crescent'), F(51.5, 'open', 'on', 'smile'), F(52.0, 'smug', 'on', 'smirk'),
      F(53.3, 'open', 'up', 'smile'), F(54.0, 'arc', 'up', 'crescent'), F(54.9, 'open', 'on', 'smile')],
    look: [{ t: 44.24, at: [211.42, 3.4, 1.15] }, { t: 46.6, at: [211.2, 1.7, -1.4] },
      { t: 47.66, at: [212.0, 2.5, 9] }, { t: 51.5, at: [211.42, 3.4, 1.15] }, { t: 54.3, at: [212.0, 2.6, 9] }],
    clips: [
      { name: 'wave', t0: 44.65, params: { side: 'R', eyes: 'arc', hold: 10, down: true }, in: 1 },
      { name: 'shrug', t0: 48.55, params: { hold: 12 }, in: 1 },
      { name: 'wave', t0: 53.6, params: { side: 'L', eyes: 'arc', hold: 8, down: true }, in: 1 },
    ],
  },
};

// ---------------------------------------------------------------------------------------
// SHOTS (27) — cut points are the sentence starts in voice/lines.json
// ---------------------------------------------------------------------------------------
const shots = [
  // 01 — 0.00–2.34 · alley reveal: police tape, "40 TATORTE" and "UNBEKANNT?" posters, officers
  pathShot(0, 2.34, [
    K(0, [-1.2, 3.0, 10.2], [-1.9, 3.0, -3.6], 34),
    K(1.1, [-0.4, 2.85, 9.6], [-0.6, 2.7, -2.5], 33),
    K(2.34, [0.0, 2.65, 8.4], [0.0, 2.4, 0.0], 32),
  ]),
  // 02 — 2.34–4.56 · push to the glowing phantom silhouette ("no one knows what she looks like")
  pathShot(2.34, 4.56, [
    K(2.34, [1.1, 2.75, 9.4], [1.5, 2.75, -2.5], 34),
    K(3.3, [1.7, 3.0, 8.8], [2.3, 3.1, -3.8], 32),
    K(4.56, [2.2, 3.1, 8.3], [2.55, 3.25, -4.4], 29),
  ]),
  // 03 — 4.56–5.34 · theft board on the left, boss points at DIEBSTAHL
  pathShot(4.56, 5.34, [
    K(4.56, [27.6, 2.7, 9.2], [27.7, 2.65, -2.0], 34),
    K(5.34, [27.6, 2.75, 8.4], [27.55, 2.85, -3.6], 32),
  ]),
  // 04 — 5.34–6.66 · murder board on the right, chalk outline, MORD
  pathShot(5.34, 6.66, [
    K(5.34, [32.6, 2.75, 9.2], [32.5, 2.65, -2.0], 34),
    K(6.66, [32.5, 2.8, 8.5], [32.5, 2.9, -3.8], 32),
  ]),
  // 05 — 6.66–8.62 · the three-country map (DE / AT / FR) with both investigators
  pathShot(6.66, 8.62, [
    K(6.66, [30.05, 2.75, 9.8], [30.05, 2.55, -1.5], 34),
    K(7.5, [30.05, 2.85, 8.6], [30.05, 2.85, -3.2], 32),
    K(8.62, [30.05, 2.95, 8.2], [30.05, 3.0, -4.2], 30),
  ]),
  // 06 — 8.62–11.42 · DNA lab: from the two scientists up to the double-helix panel
  pathShot(8.62, 11.42, [
    K(8.62, [59.2, 2.7, 10.2], [59.9, 2.5, -0.5], 34),
    K(10.0, [60.0, 2.95, 9.0], [60.15, 2.95, -3.0], 32),
    K(11.42, [60.2, 3.1, 8.3], [60.2, 3.15, -4.2], 30),
  ]),
  // 07 — 11.42–12.66 · "no mistake": close push on the smug engineer
  pathShot(11.42, 12.66, [
    K(11.42, [59.8, 2.7, 9.2], [59.6, 2.4, 0.4], 33),
    K(12.66, [59.45, 2.55, 7.6], [59.4, 2.35, 0.75], 29),
  ]),
  // 08 — 12.66–14.70 · the doubt: red "?" glitch over the DNA panel, hand to temple
  pathShot(12.66, 14.70, [
    K(12.66, [60.05, 2.85, 8.6], [60.05, 2.85, -2.5], 32),
    K(13.6, [60.1, 3.0, 8.7], [60.15, 3.05, -3.8], 32),
    K(14.7, [60.2, 3.1, 8.9], [60.2, 3.15, -4.2], 31),
  ]),
  // 09 — 14.70–17.26 · Phantom HQ reveal: press room, wanted poster, "DER PHANTOM"
  pathShot(14.70, 17.26, [
    K(14.70, [90.2, 3.0, 12.2], [90.15, 3.0, -2.5], 35),
    K(16.0, [90.15, 3.1, 10.0], [90.15, 3.2, -3.2], 33),
    K(17.26, [90.15, 3.2, 8.6], [90.15, 3.35, -4.3], 31),
  ]),
  // 10 — 17.26–20.00 · the €300,000 reward board with the tycoon and the inspector
  pathShot(17.26, 20.00, [
    K(17.26, [93.55, 3.0, 10.6], [93.45, 2.95, -2.0], 34),
    K(18.6, [93.5, 3.1, 9.2], [93.45, 3.15, -3.2], 32),
    K(20.0, [93.45, 3.25, 8.5], [93.45, 3.3, -4.2], 30),
  ]),
  // 11 — 20.00–21.94 · CCTV room: pan across the camera wall to the ticking clock (thousands of hours)
  pathShot(20.00, 21.94, [
    K(20.0, [118.1, 2.85, 9.4], [118.4, 3.15, -4.2], 33),
    K(20.95, [120.4, 2.85, 9.4], [120.6, 3.2, -4.2], 32),
    K(21.94, [122.7, 2.9, 9.4], [122.9, 3.45, -4.2], 31),
  ]),
  // 12 — 21.94–24.46 · "she never showed up on camera": push to the "?" NO SIGNAL monitor, shrug
  pathShot(21.94, 24.46, [
    K(21.94, [120.2, 3.0, 10.0], [120.5, 3.1, -2.0], 33),
    K(23.1, [120.75, 3.15, 8.6], [120.92, 3.25, -3.6], 30),
    K(24.46, [120.92, 3.25, 8.2], [120.92, 3.3, -4.2], 29),
  ]),
  // 13 — 24.46–26.88 · asylum office: applicant and officer, push to the ASYLANT form + fingerprint
  pathShot(24.46, 26.88, [
    K(24.46, [149.55, 2.75, 10.8], [149.6, 2.6, -1.0], 34),
    K(25.5, [149.1, 2.9, 9.3], [149.2, 2.9, -2.8], 32),
    K(26.88, [148.9, 3.05, 8.2], [148.9, 3.1, -4.2], 30),
  ]),
  // 14 — 26.88–30.32 · "the analysis said: this is the Phantom's DNA!" — MATCH! panel
  pathShot(26.88, 30.32, [
    K(26.88, [151.8, 2.8, 11.0], [151.85, 2.55, -0.5], 34),
    K(28.2, [151.85, 3.05, 9.4], [151.85, 3.05, -3.0], 32),
    K(30.32, [151.85, 3.3, 8.4], [151.85, 3.3, -4.2], 30),
  ]),
  // 15 — 30.32–31.96 · "did the woman turn out to be a man?" — push on the shrugging applicant
  pathShot(30.32, 31.96, [
    K(30.32, [148.9, 2.7, 9.2], [148.85, 2.35, 0.8], 33),
    K(31.96, [148.85, 2.55, 7.4], [148.8, 2.35, 0.85], 29),
  ]),
  // 16 — 31.96–33.96 · "or is the mistake somewhere else?" — cyan "? ANDERSWO?" over the document
  pathShot(31.96, 33.96, [
    K(31.96, [149.1, 2.9, 9.6], [149.05, 3.0, -2.5], 33),
    K(32.9, [148.95, 3.05, 8.4], [148.9, 3.1, -4.0], 30),
    K(33.96, [148.9, 3.1, 8.0], [148.9, 3.12, -4.35], 28),
  ]),
  // 17 — 33.96–35.86 · "look at what repeated everywhere" — sweep over the rows of identical swabs
  pathShot(33.96, 35.86, [
    K(33.96, [177.3, 2.85, 9.2], [178.1, 2.95, -2.8], 34),
    K(34.8, [179.9, 2.95, 9.0], [180.2, 3.1, -3.0], 32),
    K(35.86, [181.7, 3.2, 9.2], [181.4, 3.7, -3.5], 31),
  ]),
  // 18 — 35.86–37.48 · "not the criminal..." — the two investigators shake it off
  pathShot(35.86, 37.48, [
    K(35.86, [180.2, 2.7, 9.4], [180.2, 2.35, 0.65], 33),
    K(37.48, [180.2, 2.6, 7.9], [180.2, 2.35, 0.65], 29),
  ]),
  // 19 — 37.48–39.90 · "...it's the cotton swab used to take the sample" — push to the giant swab tip
  pathShot(37.48, 39.90, [
    K(37.48, [180.6, 3.1, 9.6], [180.9, 3.5, -3.0], 33),
    K(38.7, [180.9, 3.7, 8.6], [181.1, 4.0, -3.3], 31),
    K(39.90, [181.1, 4.2, 7.6], [181.25, 4.35, -3.45], 29),
  ]),
  // 20 — 39.90–41.80 · "the swabs were sterilized from germs" — BAUMWOLLE-TUPFER / STERILE poster
  pathShot(39.90, 41.80, [
    K(39.9, [180.5, 3.0, 9.8], [180.5, 3.05, -3.0], 33),
    K(41.80, [180.5, 3.1, 8.5], [180.5, 3.2, -4.2], 31),
  ]),
  // 21 — 41.80–44.24 · "but sterilization doesn't remove DNA" — close on the glowing swab tip
  pathShot(41.80, 44.24, [
    K(41.80, [181.9, 3.5, 8.8], [181.3, 4.0, -3.4], 32),
    K(43.0, [181.7, 4.1, 8.0], [181.4, 4.35, -3.5], 30),
    K(44.24, [181.55, 4.5, 7.3], [181.45, 4.55, -3.55], 28),
  ]),
  // 22 — 44.24–46.12 · the factory: the Phantom is an innocent worker, the ghost mascot floats by
  pathShot(44.24, 46.12, [
    K(44.24, [210.7, 3.0, 12.4], [210.7, 2.6, -1.8], 35),
    K(45.2, [211.2, 2.85, 10.2], [211.3, 2.65, -0.5], 33),
    K(46.12, [211.6, 2.8, 8.5], [211.65, 2.75, 0.4], 31),
  ]),
  // 23 — 46.12–47.66 · "working in swab packing" — pan along the conveyor of STERILE SWABS boxes
  pathShot(46.12, 47.66, [
    K(46.12, [212.9, 2.9, 9.6], [212.9, 3.05, -2.5], 33),
    K(46.9, [213.4, 2.9, 9.4], [213.4, 3.05, -3.0], 32),
    K(47.66, [213.75, 2.9, 9.3], [213.75, 3.05, -3.4], 31),
  ]),
  // 24 — 47.66–49.80 · "her only crime was going to work" — push on greta (shrug) and the ghost
  pathShot(47.66, 49.80, [
    K(47.66, [211.85, 2.7, 9.4], [211.95, 2.55, 0.55], 32),
    K(49.80, [211.95, 2.7, 7.8], [211.95, 2.65, 0.6], 29),
  ]),
  // 25 — 49.80–51.50 · "for years they hunted her" — the puzzled pursuers
  pathShot(49.80, 51.50, [
    K(49.80, [209.95, 2.75, 9.8], [209.95, 2.45, 0.55], 33),
    K(51.50, [209.95, 2.65, 8.2], [209.95, 2.4, 0.65], 29),
  ]),
  // 26 — 51.50–53.24 · "...while she was packing their swab" — pan right to greta at the belt
  pathShot(51.50, 53.24, [
    K(51.50, [210.5, 2.6, 8.6], [210.6, 2.3, 0.7], 32),
    K(52.4, [211.5, 2.8, 8.4], [211.6, 2.6, 0.7], 31),
    K(53.24, [211.9, 2.95, 8.3], [211.85, 2.8, 0.65], 30),
  ]),
  // 27 — 53.24–55.10 · "so with every new swab they open..." — final push on greta, the ghost and the swabs
  pathShot(53.24, 55.10, [
    K(53.24, [211.75, 2.95, 9.6], [211.8, 2.75, 0.4], 33),
    K(54.2, [211.85, 3.0, 8.4], [211.85, 2.9, 0.5], 31),
    K(55.10, [211.9, 3.05, 7.5], [211.9, 3.0, 0.6], 29),
  ]),
];

const film = {
  _doc: 'الشبح (The Phantom of Heilbronn): 27 لقطة / 8 أماكن / 55 ث. صوت hady-raie، ترجمة كلمة بكلمة، إخراج على طريقة Ricks Clips.',
  fps: 30,
  size: [1080, 1920],
  duration: 55.1,
  endHold: false,
  tail: 0,
  language: 'ar',
  drift: false, gaze: false, endFrame: false, lowCams: false,
  world: { set: 'own' },
  cast,
  voice: {
    file: 'voice/vo_trimmed.wav',
    words: 'voice/words.json',
    lines: lines.map(l => ({ who: null, text: l.text })),
  },
  acts,
  shots,
  captions: false,
};

const out = path.join(here, 'film.json');
fs.writeFileSync(out, JSON.stringify(film, null, 1));
console.log('wrote', out, 'lines:', lines.length, 'shots:', shots.length, 'cast:', Object.keys(cast).length,
  'last shot end:', shots[shots.length - 1].t1);
