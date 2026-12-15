// Regenerates film.json from the word-by-word transcript and the 25-shot storyboard.
// Run from the film folder: node build_film.mjs
//
// Camera rules for this cut:
//  - only the six track-backed specs the fleet renderer actually has (no 404s);
//  - every shot aims at the character / prop the storyboard describes, in its own zone;
//  - moderate fov (26-36), gentle path / push / orbit moves, no whip eases, no snap zooms,
//    no pulse zooms, no huge rolls: no luma jump larger than the flicker tolerance off a cut;
//  - t0 / t1 are the storyboard times (30 fps) and stay exactly as authored.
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
const pushShot = (t0, t1, from, to) => shot(t0, t1, { move: 'push', t0, t1, ease: 'outCubic', from, to });
const orbitShot = (t0, t1, opts) => shot(t0, t1, { move: 'orbit', t0, t1, ease: 'inOutSine', fov: 30, el: 11, dist: 9, ...opts });

// Only specs with track files in the engine (cartoon/tracks/<spec>/): boss, engineer,
// inspector, passenger, townsperson, tycoon. Roles are told apart by zone, place, facing
// and face beats, never by a spec the renderer cannot load.
const cast = {
  // runway / plane (x 0)
  attendant: { spec: 'passenger',   at: [0, 1.4],     ry: 172 },
  // sky (x 30): captain + two excited passengers
  capt:      { spec: 'inspector',   at: [30, 1.2],    ry: -8 },
  pax1:      { spec: 'townsperson', at: [30.8, 0.6],  ry: -14 },
  pax2:      { spec: 'passenger',   at: [29.2, 0.6],  ry: 12 },
  // ticket hall (x 60): the scrum at the SOLD OUT counter
  crowd1:    { spec: 'townsperson', at: [58.6, 1.4],  ry: -22 },
  crowd2:    { spec: 'boss',        at: [59.8, 2.0],  ry: -12 },
  crowd3:    { spec: 'inspector',   at: [61.0, 1.8],  ry: 18 },
  crowd4:    { spec: 'passenger',   at: [62.2, 1.2],  ry: 24 },
  // design office (x 90)
  engineer:  { spec: 'engineer',    at: [89.2, 1.2],  ry: -8 },
  engineer2: { spec: 'engineer',    at: [88.0, 1.4],  ry: 16 },
  // boardroom (x 120): the warners stand to the LEFT of the lamp at x 120
  engineer3: { spec: 'engineer',    at: [117.6, 1.2], ry: -14 },
  boss:      { spec: 'tycoon',      at: [119.2, 0.2], ry: 12 },
  // cabin (x 150)
  cabin_pax1:{ spec: 'passenger',   at: [150.8, -2.4], ry: -12 },
  cabin_pax2:{ spec: 'townsperson', at: [149.2, -2.4], ry: 14 },
  tired:     { spec: 'inspector',   at: [150, -1.4],  ry: 0 },
  // water tank (x 180): two investigators watching the gauge
  diver1:    { spec: 'inspector',   at: [179.0, 1.4], ry: -12 },
  diver2:    { spec: 'boss',        at: [181.5, 1.4], ry: 14 },
  // press hall (x 210)
  boss2:     { spec: 'tycoon',      at: [210, 0.6],   ry: 0 },
  reporter1: { spec: 'townsperson', at: [208.6, 2.0], ry: 16 },
  reporter2: { spec: 'passenger',   at: [211.4, 2.0], ry: -16 },
};

// Face beats sit on the joke / turn points, i.e. on a cut wherever possible.
const acts = {
  attendant: { face: [F(0, 'open', 'knit', 'flat'), F(0.6, 'wide', 'up', 'o')] },
  capt: { face: [F(3.68, 'open', 'knit', 'rest'), F(4.2, 'wide', 'up', 'o'), F(4.94, 'wide', 'worried', 'o'),
    F(7.24, 'open', 'up', 'smile'), F(9.1, 'smug', 'on', 'smirk')] },
  pax1: { face: [F(2.5, 'wide', 'up', 'smile'), F(4.94, 'wide', 'up', 'o'), F(7.24, 'arc', 'up', 'crescent')] },
  pax2: { face: [F(2.5, 'open', 'up', 'smile'), F(4.94, 'wide', 'worried', 'o')] },
  crowd1: { face: [F(9.1, 'angry', 'knit', 'grid'), F(11.12, 'angry', 'down', 'o')] },
  crowd2: { face: [F(9.1, 'angry', 'knit', 'o'), F(11.12, 'wince', 'worried', 'tight')] },
  crowd3: { face: [F(9.1, 'angry', 'knit', 'grid')] },
  crowd4: { face: [F(9.1, 'wide', 'up', 'o')] },
  engineer: { face: [F(11.52, 'open', 'knit', 'flat'), F(13.5, 'wide', 'worried', 'o'),
    F(14.16, 'angry', 'knit', 'grid'), F(41.56, 'open', 'knit', 'flat')] },
  engineer2: { face: [F(32.96, 'smug', 'on', 'smirk'), F(35.66, 'wince', 'worried', 'tight')] },
  engineer3: { face: [F(14.16, 'angry', 'knit', 'grid'), F(16.56, 'wide', 'worried', 'o'), F(17.74, 'open', 'knit', 'flat')] },
  boss: { face: [F(14.16, 'smug', 'on', 'smirk'), F(16.56, 'half', 'down', 'flat')] },
  cabin_pax1: { face: [F(17.74, 'open', 'knit', 'flat'), F(20.82, 'wide', 'worried', 'o'), F(22.9, 'wince', 'down', 'tight')] },
  cabin_pax2: { face: [F(17.74, 'open', 'on', 'smile'), F(20.82, 'wide', 'worried', 'o')] },
  tired: { face: [F(24.76, 'half', 'down', 'flat'), F(26.5, 'half', 'worried', 'tight'), F(27.86, 'wince', 'knit', 'frown')] },
  diver1: { face: [F(49.56, 'open', 'knit', 'flat'), F(51.5, 'wide', 'worried', 'o')] },
  diver2: { face: [F(49.56, 'open', 'on', 'smile'), F(51.5, 'wide', 'worried', 'o')] },
  boss2: { face: [F(52.04, 'open', 'on', 'smile'), F(53.36, 'wide', 'worried', 'o'), F(55.32, 'wince', 'down', 'frown')] },
  reporter1: { face: [F(52.04, 'wide', 'up', 'o')] },
  reporter2: { face: [F(52.04, 'wide', 'up', 'o')] },
};

// 25 shots at the exact storyboard times. Every move is continuous and slow enough that
// a neighbouring frame never crosses the flicker threshold; cuts land on the authored t0.
const shots = [
  // 01 — the attendant shuts the heavy door: low angle, a short calm approach.
  pathShot(0, 0.86, [
    K(0, on('attendant', 1.9, 0, 10), on('attendant', 1.9), 32),
    K(0.85, on('attendant', 2.1, 0, 7.5), on('attendant', 1.9), 30),
  ]),
  // 02 — four screaming engines: a level track along the wing, no whip.
  pathShot(0.86, 2.5, [
    K(0.86, [-3.2, 2.5, 9], [-2.0, 1.5, -0.6], 34),
    K(1.7, [0, 2.5, 9], [0, 1.5, -0.6], 34),
    K(2.49, [3.2, 2.5, 9], [2.0, 1.5, -0.6], 32),
  ]),
  // 03 — the plane bulldozes the cloud: stay with the two waving passengers.
  pathShot(2.5, 3.68, [
    K(2.5, on2(['pax1', 'pax2'], 2.5, 0, 12), on2(['pax1', 'pax2'], 2.3), 34),
    K(3.67, on2(['pax1', 'pax2'], 2.5, 0, 9.5), on2(['pax1', 'pax2'], 2.3), 32),
  ]),
  // 04 — warning light: a gentle push to the captain's face (no snap zoom).
  pushShot(3.68, 4.94,
    { pos: [30, 2.6, 12.5], target: [30, 2.3, 1.2], fov: 34 },
    { pos: [30, 2.5, 8.0], target: [30, 2.3, 1.2], fov: 28 }),
  // 05 — the roof peels back: a slow arc around the passengers, not a whip orbit.
  orbitShot(4.94, 7.24, { whos: ['pax1', 'pax2'], height: 2.2, az0: -26, az1: 26, el: 10, dist: 10, fov: 32 }),
  // 06 — fastest in its day: a level side track past the captain.
  pathShot(7.24, 9.1, [
    K(7.24, [26.5, 2.6, 11], [30, 2.3, 1.2], 32),
    K(8.17, [30, 2.6, 10.5], [30, 2.3, 1.2], 30),
    K(9.09, [33.5, 2.6, 11], [30, 2.3, 1.2], 30),
  ]),
  // 07 — ticket scrum: dolly in from the right so the hall lamp stays behind us.
  pathShot(9.1, 11.12, [
    K(9.1, [62.5, 2.7, 12.5], [61.2, 2.2, 1.8], 36, 4),
    K(11.11, [62.1, 2.6, 9.2], [61.0, 2.2, 1.8], 32, 8),
  ]),
  // 08 — over the drawing board: a measured push-in on the blueprint.
  pushShot(11.52, 14.16,
    { pos: [89.2, 3.6, 11], target: [89.2, 1.5, 0.6], fov: 34 },
    { pos: [89.6, 2.7, 7], target: [89.3, 1.4, 0.4], fov: 28 }),
  // 09 — warning ignored: a short pan from the engineer to the boss, both left of the lamp.
  pathShot(14.16, 16.56, [
    K(14.16, [117.3, 2.6, 9.5], [117.6, 2.3, 1.2], 34),
    K(15.36, [118.4, 2.7, 9.5], [118.4, 2.3, 0.8], 34),
    K(16.55, [119.4, 2.6, 9.5], [119.2, 2.3, 0.2], 32),
  ]),
  // 10 — "Why?" a soft push on the engineer, no snap.
  pathShot(16.56, 17.74, [
    K(16.56, [117.6, 2.7, 11], [117.6, 2.3, 1.2], 32),
    K(17.73, [117.6, 2.6, 8], [117.6, 2.3, 1.2], 28),
  ]),
  // 11 — the cabin inflates: rise gently and open the lens a little (26-36 only).
  pathShot(17.74, 20.82, [
    K(17.74, [150.5, 2.8, 11], [150.5, 2.3, -2.0], 32),
    K(19.3, [150.5, 3.2, 12], [150.5, 2.5, -2.0], 34),
    K(20.81, [150.5, 3.6, 13], [150.5, 2.7, -2.0], 35),
  ]),
  // 12 — air pushes the walls: a modest Dutch tilt that creeps in, no 88-degree roll.
  pathShot(20.82, 22.9, [
    K(20.82, [150.5, 2.9, 10], [150.5, 2.3, -2.2], 34, 0, { shake: 0.4 }),
    K(22.89, [150.5, 2.9, 9.5], [150.5, 2.3, -2.2], 34, 26, { shake: 0.8 }),
  ]),
  // 13 — descent, the balloon deflates: come down with it.
  pathShot(22.9, 24.76, [
    K(22.9, [150.5, 4.2, 11], [150.5, 2.3, -2.2], 34),
    K(24.75, [150.5, 2.8, 8.5], [150.5, 2.3, -2.2], 30),
  ]),
  // 14 — the metal is tired: a slow, even arc instead of a pulse zoom.
  orbitShot(24.76, 27.86, { center: [150, 2, -3], az0: -22, az1: 22, el: 10, dist: 11, fov: 32 }),
  // 15 — macro: a hairline crack grows, a close but calm push.
  pushShot(27.86, 30.3,
    { pos: [150.6, 2.4, 9.5], target: [150.2, 1.9, -3], fov: 32 },
    { pos: [150.3, 2.2, 6.5], target: [150.1, 1.9, -3], fov: 28 }),
  // 16 — the sharp-cornered roof window: a small arc onto the corner.
  orbitShot(30.3, 32.96, { center: [150, 2, -3], az0: -18, az1: 18, el: 8, dist: 8.5, fov: 28 }),
  // 17 — "just a drawing": the dismissive engineer, a short side drift.
  pathShot(32.96, 35.66, [
    K(32.96, [86.6, 2.7, 9.5], [87.8, 2.3, 1.4], 32),
    K(35.65, [87.6, 2.6, 8.5], [88.0, 2.3, 1.4], 28),
  ]),
  // 18 — the sharp corner is a disaster: a gentle push with a little handheld shake.
  pathShot(35.66, 38.26, [
    K(35.66, [151.4, 2.6, 10], [151.2, 2.0, -3], 34, 0, { shake: 0.5 }),
    K(38.25, [151.2, 2.3, 7.2], [151.1, 2.0, -3], 28, 0, { shake: 1.2 }),
  ]),
  // 19 — stress concentration: slide from the round window to the crowded corner.
  pushShot(38.26, 41.56,
    { pos: [147, 2.4, 10], target: [147, 1.9, -3], fov: 32 },
    { pos: [151.5, 2.3, 7.5], target: [151.5, 1.9, -3], fov: 28 }),
  // 20 — the plastic bag tears: a slow approach on the desk, well clear of the lamp.
  pathShot(41.56, 45.94, [
    K(41.56, [87.6, 2.8, 10.5], [89.0, 1.6, 0.6], 34),
    K(43.7, [88.0, 2.7, 8.8], [89.1, 1.6, 0.6], 30),
    K(45.93, [88.4, 2.6, 7.5], [89.2, 1.6, 0.6], 28),
  ]),
  // 21 — a whole cabin goes into the tank: lower from above, stay out of the lamp.
  pathShot(45.94, 49.56, [
    K(45.94, [183, 6.2, 14], [180.5, 0.5, -3.5], 34),
    K(47.7, [183, 4.6, 12], [180.5, 0.0, -3.5], 32),
    K(49.55, [183, 3.2, 10], [180.5, -0.4, -3.5], 30),
  ]),
  // 22 — pumped until it breaks: a quiet pan between the two investigators.
  pathShot(49.56, 52.04, [
    K(49.56, [183.2, 2.8, 9.5], [180.3, 2.2, 1.4], 34, 0, { shake: 0.4 }),
    K(50.8, [183.0, 2.8, 9], [180.3, 2.2, 1.4], 32, 0, { shake: 0.7 }),
    K(52.03, [182.8, 2.8, 9.5], [180.3, 2.2, 1.4], 32, 0, { shake: 1.0 }),
  ]),
  // 23 — the press conference: pull back gently, lamp left of frame.
  pathShot(52.04, 55.32, [
    K(52.04, [212.5, 2.7, 8], [210.6, 2.2, 1.0], 32),
    K(53.6, [212.5, 2.7, 10.5], [210.5, 2.2, 1.2], 33),
    K(55.31, [212.5, 2.7, 13], [210.4, 2.2, 1.4], 34),
  ]),
  // 24 — the sardine tin: a slow sideways drift (no lamp-sweeping orbit).
  pathShot(55.32, 58.12, [
    K(55.32, [212.6, 2.6, 8], [210.5, 1.6, 0.8], 32),
    K(58.11, [212.2, 2.6, 6.8], [210.5, 1.6, 0.8], 30),
  ]),
  // 25 — the hairline crack: one last calm push, fov stays in range.
  pathShot(58.12, 60.86, [
    K(58.12, [150.6, 2.4, 9.5], [150.4, 2.0, -3], 30),
    K(60.85, [150.4, 2.3, 6.5], [150.3, 2.0, -3], 28),
  ]),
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
