// Regenerates film.json from the word-by-word transcript and the 25-shot storyboard.
// Run from the film folder: node build_film.mjs
import fs from 'node:fs';
import path from 'node:path';

const here = path.dirname(new URL(import.meta.url).pathname);
const lines = JSON.parse(fs.readFileSync(path.join(here, 'voice/lines.json'), 'utf8'));

const F = (t, eyes, brow, mouth) => ({ t, eyes, brow, mouth });
const K = (t, pos, target, fov, roll = 0, extra = {}) => ({ t, pos, target, fov, roll, ...extra });
const on = (who, y, x = 0, z = 0) => ({ who, offset: [x, y, z] });
const on2 = (whos, y, x = 0, z = 0) => ({ whos, offset: [x, y, z] });
const shot = (t0, t1, camera) => ({ t0, t1, camera });
const pathShot = (t0, t1, keys) => shot(t0, t1, { move: 'path', keys });
const pushShot = (t0, t1, from, to, ease = 'outCubic') => shot(t0, t1, { move: 'push', t0, t1, ease, from, to });

// 2D cartoon cast (the engine's own specs); three+ places, many camera subjects.
const cast = {
  attendant: { spec: 'nurse',      at: [0, 1.4],    ry: 180 },
  capt:      { spec: 's4_lt',      at: [30, 1.2],   ry: -8 },
  pax1:      { spec: 'passenger',  at: [30.8, 0.6], ry: -14 },
  pax2:      { spec: 'br_w1',      at: [29.2, 0.6], ry: 12 },
  crowd1:    { spec: 'bouncer',    at: [58.4, 1.4], ry: -18 },
  crowd2:    { spec: 'townsperson',at: [59.6, 2.1], ry: -10 },
  crowd3:    { spec: 'br_w2',      at: [61.2, 1.8], ry: 20 },
  crowd4:    { spec: 'br_guy',     at: [62.4, 1.2], ry: 16 },
  engineer:  { spec: 'engineer',   at: [89.2, 1.2], ry: -8 },
  engineer2: { spec: 'engineer',   at: [90.8, 1.4], ry: 14 },
  boss:      { spec: 'tycoon',     at: [120, 0.2],  ry: 0 },
  cabin_pax1:{ spec: 'passenger',  at: [150.8, -2.4], ry: -12 },
  cabin_pax2:{ spec: 'br_w2',      at: [149.2, -2.4], ry: 14 },
  tired:     { spec: 's4_chief',   at: [150, -1.4], ry: 0 },
  diver1:    { spec: 's4_diver1',  at: [178, 1.4],  ry: -10 },
  diver2:    { spec: 's4_diver2',  at: [182, 1.4],  ry: 10 },
  boss2:     { spec: 'boss',       at: [210, 0.6],  ry: 0 },
  reporter1: { spec: 'br_maya',    at: [208.6, 2.0], ry: 16 },
  reporter2: { spec: 'br_guy',     at: [211.4, 2.0], ry: -16 },
};

// Polish: face beats at the joke / turn points.
const acts = {
  attendant: { face: [F(0, 'open', 'knit', 'flat'), F(0.6, 'wide', 'up', 'o')] },
  capt: { face: [F(3.68, 'open', 'knit', 'rest'), F(4.2, 'wide', 'up', 'o'), F(4.94, 'wide', 'worried', 'o'),
    F(7.24, 'open', 'up', 'smile'), F(9.1, 'smug', 'on', 'smirk')] },
  pax1: { face: [F(2.5, 'wide', 'up', 'smile'), F(4.94, 'wide', 'up', 'o'), F(7.24, 'arc', 'up', 'crescent')] },
  pax2: { face: [F(2.5, 'open', 'up', 'smile'), F(4.94, 'wide', 'worried', 'o')] },
  crowd1: { face: [F(9.1, 'angry', 'knit', 'grid'), F(11.12, 'angry', 'down', 'o')] },
  crowd3: { face: [F(9.1, 'angry', 'knit', 'o'), F(11.12, 'wince', 'worried', 'tight')] },
  engineer: { face: [F(11.52, 'open', 'knit', 'flat'), F(13.5, 'wide', 'worried', 'o'),
    F(14.16, 'angry', 'knit', 'grid'), F(17.74, 'open', 'knit', 'flat'),
    F(32.96, 'smug', 'on', 'smirk'), F(35.66, 'wince', 'worried', 'tight'), F(38.26, 'wide', 'worried', 'o')] },
  engineer2: { face: [F(14.16, 'angry', 'knit', 'grid'), F(16.56, 'wide', 'worried', 'o'), F(17.74, 'stare', 'knit', 'flat')] },
  boss: { face: [F(14.16, 'smug', 'on', 'smirk'), F(16.56, 'half', 'down', 'flat')] },
  cabin_pax1: { face: [F(17.74, 'open', 'knit', 'flat'), F(20.82, 'wide', 'worried', 'o'), F(22.9, 'wince', 'down', 'tight')] },
  cabin_pax2: { face: [F(17.74, 'open', 'on', 'smile'), F(20.82, 'wide', 'worried', 'o')] },
  tired: { face: [F(24.76, 'half', 'down', 'flat'), F(26.5, 'half', 'worried', 'tight'), F(27.86, 'wince', 'knit', 'frown')] },
  boss2: { face: [F(52.04, 'open', 'on', 'smile'), F(53.36, 'wide', 'worried', 'o'), F(55.32, 'wince', 'down', 'frown')] },
  reporter1: { face: [F(52.04, 'wide', 'up', 'o')] },
};

// 25 shots, exact storyboard timings. Non-stop camera: path / push / orbit / park, whips and shakes.
const shots = [
  // 01 — the heavy door shuts (low-angle shove in)
  pathShot(0, 0.86, [
    K(0, on('attendant', 1.9, 0, 10), on('attendant', 1.8), 33, -6, { shake: 1.2 }),
    K(0.85, on('attendant', 1.8, 0, 5.2), on('attendant', 1.7), 30, -4, { stop: true }),
  ]),
  // 02 — four screaming engines, whip across the wing
  pathShot(0.86, 2.5, [
    K(0.86, [0, 2.6, 11], [4.2, 1.7, -0.6], 31, 0, { stop: true }),
    K(1.7, [0, 2.6, 10.4], [1.6, 1.7, -0.6], 31, 0, { stop: true }),
    K(2.49, [0, 2.6, 10], [-0.6, 1.7, -0.6], 30, 0),
  ]),
  // 03 — the plane bulldozes the cloud, passengers wave
  pathShot(2.5, 3.68, [
    K(2.5, on2(['pax1', 'pax2'], 2.5, 0.5, 13), on2(['pax1', 'pax2'], 2.4), 34, 0, { shake: 0.8 }),
    K(3.67, on2(['pax1', 'pax2'], 2.5, -0.4, 8), on2(['pax1', 'pax2'], 2.4), 29, 0),
  ]),
  // 04 — sudden warning light: snap zoom to the captain
  pushShot(3.68, 4.94,
    { pos: [30, 3.0, 16], target: [30, 2.4, -0.5], fov: 40 },
    { pos: [30, 2.6, 5.6], target: [30, 2.5, 1.2], fov: 24 }, 'whipIn'),
  // 05 — the roof peels back like a sardine tin: orbit
  shot(4.94, 7.24, { move: 'orbit', center: [0, 2.2, -0.5], az0: -48, az1: 52, el: 16, dist: 10.5, fov: 32, t0: 4.94, t1: 7.24 }),
  // 06 — fastest in its day: fast side tracking past the old prop plane
  pathShot(7.24, 9.1, [
    K(7.24, on('capt', 2.5, -4.5, 9), on('capt', 2.4), 30, 0),
    K(8.2, on('capt', 2.5, -1.5, 7), on('capt', 2.4), 28, 0),
    K(9.09, on('capt', 2.5, 2.5, 6), on('capt', 2.4), 26, 0),
  ]),
  // 07 — scramble for tickets, dolly-in with a dutch angle
  pathShot(9.1, 11.12, [
    K(9.1, on2(['crowd1', 'crowd3'], 2.6, 0, 13), on2(['crowd1', 'crowd3'], 2.4), 35, 7, { shake: 0.8 }),
    K(10.5, on2(['crowd1', 'crowd3'], 2.6, 0, 9), on2(['crowd1', 'crowd3'], 2.4), 30, 10, { shake: 1.2 }),
    K(11.11, on('crowd1', 2.5, 0, 6.5), on('crowd1', 2.4), 27, 12, { stop: true }),
  ]),
  // 08 — over the drawing board
  pushShot(11.52, 14.16,
    { pos: [89.2, 4.2, 11], target: [89.2, 1.5, 0.4], fov: 36 },
    { pos: [89.5, 2.4, 5.2], target: [89.2, 1.4, 0.2], fov: 26 }),
  // 09 — warnings ignored: whip from engineer to the boss
  pathShot(14.16, 16.56, [
    K(14.16, on('engineer', 2.5, 0, 8), on('engineer', 2.4), 30, 0, { stop: true }),
    K(15.2, [105, 2.6, 9], [106, 2.4, 0], 32, 0, { stop: true }),
    K(16.55, on('boss', 2.6, 0, 8), on('boss', 2.4), 30, 0),
  ]),
  // 10 — "Why?" snap-in on the engineer
  pushShot(16.56, 17.74,
    { pos: [90.8, 3.2, 14], target: [90.8, 2.4, 1.4], fov: 38 },
    { pos: [90.8, 2.6, 5], target: [90.8, 2.4, 1.4], fov: 22 }, 'whipIn'),
  // 11 — the cabin inflates like a balloon: rise with it, widen
  pathShot(17.74, 20.82, [
    K(17.74, on('cabin_pax1', 2.5, 0, 10), on('cabin_pax1', 2.4), 28),
    K(19.2, on('cabin_pax1', 3.4, 0, 11.5), on('cabin_pax1', 3.2), 36),
    K(20.81, on('cabin_pax1', 4.2, 0, 13), on('cabin_pax1', 3.6), 42),
  ]),
  // 12 — air pushes the walls from inside: 90-degree roll
  pathShot(20.82, 22.9, [
    K(20.82, on('cabin_pax2', 2.8, 0, 8), on('cabin_pax2', 2.3), 40, 0, { shake: 0.6 }),
    K(22.89, on('cabin_pax2', 2.8, 0, 7), on('cabin_pax2', 2.3), 44, 88, { shake: 1.0 }),
  ]),
  // 13 — descent, the balloon deflates
  pathShot(22.9, 24.76, [
    K(22.9, on('cabin_pax1', 5.5, 0, 9), on('cabin_pax1', 2.4), 42),
    K(24.75, on('cabin_pax1', 2.6, 0, 6.5), on('cabin_pax1', 2.4), 28),
  ]),
  // 14 — day/night cycles: pulse zoom in-out
  pathShot(24.76, 27.86, [
    K(24.76, [150, 2.6, 12], [150, 2.2, -1], 34),
    K(25.7, [150, 2.6, 8], [150, 2.2, -1], 22),
    K(26.6, [150, 2.6, 12], [150, 2.2, -1], 34),
    K(27.85, [150, 2.6, 8], [150, 2.2, -1], 22),
  ]),
  // 15 — macro: a hairline crack grows
  pushShot(27.86, 30.3,
    { pos: [151.5, 2.2, 9], target: [150.6, 1.9, -3], fov: 30 },
    { pos: [150.3, 1.9, 4.4], target: [150.15, 1.8, -3], fov: 17 }),
  // 16 — the sharp-cornered roof window
  shot(30.3, 32.96, { move: 'orbit', center: [150, 2.0, -3], az0: -40, az1: 44, el: 12, dist: 7.5, fov: 26, t0: 30.3, t1: 32.96 }),
  // 17 — "just a drawing", the dismissive engineer
  pathShot(32.96, 35.66, [
    K(32.96, on('engineer2', 2.6, -4.5, 10), on('engineer2', 2.4), 30),
    K(35.65, on('engineer2', 2.6, -1.2, 6.5), on('engineer2', 2.4), 25),
  ]),
  // 18 — the sharp corner is a disaster: snap zoom, heavy shake
  pushShot(35.66, 38.26,
    { pos: [152.6, 2.8, 12], target: [152.2, 2.2, -3], fov: 36, shake: 1 },
    { pos: [152.3, 2.2, 5.5], target: [152.1, 2.0, -3], fov: 18, shake: 3 }, 'whipIn'),
  // 19 — stress concentration: smooth push from round to square
  pushShot(38.26, 41.56,
    { pos: [146, 2.4, 9], target: [146, 1.9, -3], fov: 32 },
    { pos: [151.8, 2.2, 5], target: [151.8, 1.9, -3], fov: 24 }),
  // 20 — the plastic bag tears: fast tracking on the cut
  pathShot(41.56, 45.94, [
    K(41.56, [87, 2.4, 9], [89, 1.4, 0.4], 32, 0, { shake: 0.5 }),
    K(43.4, [88.5, 2.2, 6], [89.4, 1.5, 0.4], 26, 0, { stop: true }),
    K(45.93, [90.8, 2.2, 5], [90.4, 1.5, 0.4], 22, 0),
  ]),
  // 21 — a whole cabin dived into the water tank
  pathShot(45.94, 49.56, [
    K(45.94, [180, 8.5, 15], [180, 0, -3.5], 40, 0),
    K(48.2, [180, 4.2, 11], [180, -0.4, -3.5], 34, 0, { shake: 0.8 }),
    K(49.55, [180, 1.2, 7], [180, -0.8, -3.5], 30, 0, { shake: 1.2 }),
  ]),
  // 22 — pumped until it breaks under water
  pathShot(49.56, 52.04, [
    K(49.56, on('diver1', 2.6, 0, 9), on('diver1', 2.4), 34, 0, { shake: 1.2 }),
    K(50.8, on2(['diver1', 'diver2'], 2.6, 0, 10), on2(['diver1', 'diver2'], 2.4), 32, 0, { shake: 2.2 }),
    K(52.03, on2(['diver1', 'diver2'], 2.6, 0, 8), on2(['diver1', 'diver2'], 2.4), 28, 0, { shake: 3, stop: true }),
  ]),
  // 23 — the press conference, the boast collapses: pull back
  pathShot(52.04, 55.32, [
    K(52.04, on('boss2', 2.6, 0, 7), on('boss2', 2.4), 28),
    K(53.4, on2(['boss2', 'reporter1'], 2.6, 0, 10), on2(['boss2', 'reporter1'], 2.4), 32),
    K(55.31, on2(['reporter1', 'reporter2'], 2.6, 0, 14), on2(['reporter1', 'reporter2'], 2.4), 36),
  ]),
  // 24 — the model morphs into an opened sardine tin: slow orbit
  shot(55.32, 58.12, { move: 'orbit', center: [210, 1.8, 0.8], az0: -30, az1: 38, el: 20, dist: 7.5, fov: 28, t0: 55.32, t1: 58.12 }),
  // 25 — extreme push into the crack; the sharp corner becomes a safe round one
  pushShot(58.12, 60.86,
    { pos: [151.4, 2.4, 12], target: [151.4, 2.0, -3], fov: 28 },
    { pos: [151.1, 2.0, 3.2], target: [151.1, 1.9, -3], fov: 14 }, 'outCubic'),
];

const film = {
  _doc: 'de Havilland Comet: 25 لقطة / 8 بيئات / 61 ث. صوت hady-raie، ترجمة كلمة بكلمة، Ricks Clips style.',
  fps: 30,
  size: [1080, 1920],
  endHold: 0.9,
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
console.log('wrote', out, 'lines:', lines.length, 'shots:', shots.length, 'cast:', Object.keys(cast).length);
