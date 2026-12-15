// de Havilland Comet — one world, eight far-apart places. Units D (1 D ~ head width).
// Zones: x 0 runway, 30 sky, 60 ticket hall, 90 office, 120 meeting, 150 cabin, 180 water tank, 210 press hall.
// Every prop is built big and put at the character's z (the cameras are tight 9:16 close-ups, so a
// small set piece behind them is simply never in frame). Flat saturated colours, black ink outlines.

export const Z = { runway: 0, sky: 30, tickets: 60, office: 90, meeting: 120, cabin: 150, tank: 180, press: 210 };

const box = (size, at, color, extra = {}) => ({ size, at, color, ...extra });
const bush = (x, z, s, color) => ({ x, z, s, color });

// Runway centre-line + edge paint (stripes lie flat on the ground: at [x, z], size [w, d]).
const runwayPaint = [
  { at: [-5.5, 5], size: [0.35, 30], color: '#eee8d6' },
  { at: [5.5, 5], size: [0.35, 30], color: '#eee8d6' },
  ...[-6, -2, 2, 6, 10, 14].map(z => ({ at: [0, z], size: [0.9, 2.2], color: '#f4efe0' })),
];

export const DESCRIPTION = {
  name: 'comet_eight_places',
  sky: { top: '#4e8fd0', hor: '#c3dcee', low: '#e6dfcc' },
  sun: { dir: [-0.5, 0.72, 0.46], warm: '#fff0d8', cool: '#8fa4cc' },

  // One continuous base at y -0.02 (no beige/blue voids between the eight places), then a
  // distinctly coloured floor over each zone. Water is a thin surface ON the tank floor.
  ground: [
    { kind: 'floor', color: '#bcb5a6', x: [-14, 224], z: [-8, 20], y: -0.02, tile: 8 },
    { kind: 'paving', color: '#b9c1c0', x: [-14, 14], z: [-8, 20], tile: 4 },
    { kind: 'floor', color: '#a8d0ee', x: [16, 44], z: [-8, 20], tile: 4 },
    { kind: 'floor', color: '#e6d8bd', x: [46, 74], z: [-8, 20], tile: 3 },
    { kind: 'floor', color: '#d8c9a8', x: [76, 104], z: [-8, 20], tile: 3 },
    { kind: 'floor', color: '#cdbfa4', x: [104, 136], z: [-8, 20], tile: 3 },
    { kind: 'floor', color: '#c7d2d8', x: [136, 164], z: [-8, 20], tile: 3 },
    { kind: 'paving', color: '#9fb0b8', x: [164, 196], z: [-8, 20], tile: 3 },
    { kind: 'floor', color: '#dfd2b8', x: [196, 224], z: [-8, 20], tile: 3 },
  ],
  water: { x: [171, 190], z0: -7.2, z1: -0.8, y: 0.05, color: '#3f8fc0', tile: 5 },

  walls: [
    // 0 — a sunny 1950s hangar behind the silver jet (kept well behind the wings, z -7).
    { x: 0, z: -7, w: 24, h: 8, th: 6, color: '#cfd6d6', tex: 'plaster',
      sign: { text: 'AIRPORT 1954', y: 4.2, w: 7.2, h: 1.1, bg: '#2f4a5e', fg: '#f2e8cc' },
      windows: [{ x: -8, y: 1.4, w: 3.4, h: 2.2 }, { x: 8, y: 1.4, w: 3.4, h: 2.2 }] },
    // 60 — ticket hall: the SOLD OUT board is huge and directly behind the SCRUM.
    { x: 60, z: -4.4, w: 20, h: 10, th: 6, color: '#e6d8bd', tex: 'plaster',
      sign: { text: 'SOLD OUT', y: 4.8, w: 8.4, h: 1.5, bg: '#b13b30', fg: '#fff3d6' },
      door: { x: -7, h: 3.3, color: '#3c5a4e' },
      windows: [{ x: 6, y: 1.4, w: 4, h: 2.8, shop: true }] },
    // 90 — the design office where the fatal square corner was drawn.
    { x: 90, z: -4.4, w: 20, h: 10, th: 6, color: '#ded8c6', tex: 'plaster',
      sign: { text: 'DESIGN OFFICE', y: 4.8, w: 7.6, h: 1.2, bg: '#35465a', fg: '#f2e8cc' },
      windows: [{ x: 5, y: 1.4, w: 4.2, h: 2.8 }] },
    // 120 — boardroom; plus a short corridor wall at x 105 so the engineer -> boss whip has a background.
    { x: 120, z: -4.4, w: 22, h: 10, th: 6, color: '#d8cdb8', tex: 'plaster',
      sign: { text: 'BOARDROOM', y: 4.8, w: 7, h: 1.2, bg: '#4a3a32', fg: '#f4e6c4' },
      windows: [{ x: -7, y: 1.4, w: 3.4, h: 2.4 }] },
    { x: 105, z: -4.6, w: 10, h: 8, th: 5, color: '#d2c7b0', tex: 'plaster', windows: 0 },
    // 150 — hangar back wall behind the ballooning fuselage section.
    { x: 150, z: -9, w: 22, h: 12, th: 6, color: '#aebac2', tex: 'plaster',
      sign: { text: 'CABIN SECTION', y: 6.4, w: 7, h: 1.1, bg: '#4a5a66', fg: '#f2e8cc' }, windows: 0 },
    // 180 — the floodlit test hangar behind the water tank.
    { x: 180, z: -9, w: 26, h: 13, th: 6, color: '#b9c4c8', tex: 'plaster',
      sign: { text: 'TEST TANK 04', y: 7.2, w: 7.6, h: 1.2, bg: '#3a4a5e', fg: '#f2e8cc' }, windows: 0 },
    // 210 — the 1950s press conference.
    { x: 210, z: -4.4, w: 20, h: 10, th: 6, color: '#dcd2c0', tex: 'plaster',
      sign: { text: 'PRESS CONFERENCE', y: 4.8, w: 8.6, h: 1.2, bg: '#5a3a3a', fg: '#fff0d0' },
      windows: [{ x: 7, y: 1.4, w: 3.6, h: 2.6 }] },
  ],

  counters: [
    { x: 59.2, z: -2.8, w: 2.8, d: 1.4, h: 1.25, color: '#7d8f82', top: '#efe6d2' },
    { x: 61.8, z: -2.8, w: 2.8, d: 1.4, h: 1.25, color: '#7d8f82', top: '#efe6d2' },
    { x: 120, z: -2.8, w: 6, d: 1.5, h: 1.25, color: '#6d523e', top: '#e6d6b8' },
    { x: 210, z: -2.8, w: 6, d: 1.4, h: 1.25, color: '#8a6a52', top: '#efe6d2' },
  ],
  tables: [
    // 0: a low wing-trestle so shot 02 has solid shape under the engines.
    { x: 0, z: -2.0, w: 7.5, d: 1.6, h: 1.15, color: '#8d9aa4' },
    // 90: the tilted drawing board with the fatal blueprint (the camera dives at y ~1.5).
    { x: 89.4, z: 0.6, w: 5.4, d: 3.2, h: 1.15, color: '#a97a4e' },
    // 120: long boardroom table.
    { x: 120, z: 0.6, w: 7.2, d: 2.8, h: 1.15, color: '#8a5f3e' },
    // 180: the recovered cabin section sits half-submerged in the tank.
    { x: 180, z: -3.5, w: 4.2, d: 2.6, h: 1.15, color: '#9aa8b0' },
    // 210: the investigation table that carries the sardine tin.
    { x: 210, z: 0.8, w: 4.6, d: 2.4, h: 1.15, color: '#a87c50' },
  ],

  boxes: [
    // ---- 0 RUNWAY: silver Comet body, tail fin, four screaming engines, heavy door.
    box([2.4, 2.4, 3.2], [0, 0.4, -2.2], '#c2ccd4'),
    box([0.4, 2.8, 1.8], [-0.2, 2.4, -3.6], '#aeb9c2'),
    box([1.6, 2.2, 0.18], [0, 0.5, 0.9], '#d9e0e4'),          // the door the attendant shuts
    box([0.16, 0.16, 0.12], [0.5, 1.5, 1.02], '#3c4650'),
    ...[-3, -1, 1, 3].map(x => box([0.95, 0.95, 0.9], [x, 1.42, -0.7], '#9aa6b0')),
    ...[-3, -1, 1, 3].map(x => box([0.7, 0.7, 0.14], [x, 1.42, -0.2], '#39434d', { ink: 0.02 })),

    // ---- 30 SKY: the old prop plane the jet overtakes (clouds are in `bushes` below).
    box([2.6, 0.8, 0.7], [25.4, 2.2, -2.4], '#9aa8b4'),       // the slower propeller plane
    box([3.6, 0.16, 0.6], [25.4, 2.7, -2.4], '#b6c2ca'),
    box([0.5, 0.5, 0.12], [30, 3.3, 0.6], '#e2483a'),         // the tiny red warning light

    // ---- 60 TICKETS: waved bundles of cash at the scrum (dust clouds are in `bushes`).
    ...[58.8, 59.5, 61.4, 62.1].map((x, i) => box([0.8, 0.22, 0.6], [x, 1.25 + (i % 2) * .22, -2.7], '#7db06a')),

    // ---- 90 OFFICE: blue blueprint with white construction lines + the sharp square corner.
    box([3.8, 0.06, 2.3], [89.2, 1.15, 0.4], '#2f63ad', { ink: 0.012 }),
    ...[-0.3, 0.3, 0.9].map(z => box([3.2, 0.02, 0.06], [89.2, 1.22, z], '#e8f0fa', { ink: 0 })),
    ...[88, 89.4, 90.4].map(x => box([0.06, 0.02, 1.9], [x, 1.22, 0.4], '#e8f0fa', { ink: 0 })),
    box([0.8, 0.02, 0.8], [90.0, 1.23, 0.05], '#173a6e', { ink: 0 }),
    box([0.7, 0.08, 0.7], [88.1, 1.25, -0.3], '#dfe8ee', { shape: 'cyl' }),
    box([0.1, 0.1, 0.7], [87.7, 1.28, -0.3], '#6d523e'),
    box([1.6, 2.6, 1.0], [94, 0, -2.9], '#8c9aa2'),           // filing cabinet

    // ---- 120 MEETING: chairs, a red warning "!", an APPROVED stamp and corridor cabinets.
    ...[117, 119, 121, 123].map(x => box([0.9, 1.2, 0.9], [x, 0, -1.6], '#6d4a34')),
    box([0.9, 1.2, 0.9], [117, 0, 2.3], '#6d4a34'),
    box([0.9, 1.2, 0.9], [123, 0, 2.3], '#6d4a34'),
    box([1.4, 0.5, 1.0], [120, 1.25, -2.6], '#b5483e'),       // the rubber stamp
    ...[104, 106, 108].map(x => box([1.4, 2.6, 1.0], [x, 0, -2.8], '#8c9aa2')),

    // ---- 150 CABIN: dark window frame and red sharp corners (the fuselage blobs are in `bushes`).
    box([3.0, 2.9, 0.12], [150, 0.3, -3.25], '#2b3440', { ink: 0.02 }),
    ...[[148.6, 0.9], [151.4, 0.9], [148.6, 2.5], [151.4, 2.5]]
      .map(([x, y]) => box([0.34, 0.34, 0.2], [x, y, -2.9], '#e2483a')),
    box([0.08, 1.3, 0.1], [151.3, 1.7, -2.88], '#20242c', { ink: 0.01 }), // the hairline crack

    // ---- 180 WATER TANK: yellow crane, cable, suspended cabin, bubbles and a tank rim.
    box([0.7, 9, 0.7], [173, 0, -5.0], '#e0a32e'),
    box([15, 0.5, 0.7], [180.5, 8.6, -5.0], '#e0a32e'),
    box([0.12, 5.6, 0.12], [180, 3.0, -5.0], '#4a4a52', { ink: 0.01 }),
    box([0.5, 0.5, 0.5], [180, 2.8, -5.0], '#5a5a62'),
    box([3.6, 2.6, 2.4], [180, 0.12, -3.5], '#c7d2da'),
    box([0.9, 0.9, 0.14], [180.9, 1.5, -2.25], '#b54338'),
    ...[[178.5, 0.8, -2.5], [181.5, 1.2, -2.8], [180, 2.3, -3.0]]
      .map(([x, y, z]) => box([0.3, 0.3, 0.3], [x, y, z], '#eaf6fb', { shape: 'cyl' })),
    box([20, 0.8, 0.5], [180, 0, -0.8], '#8fa0a8'),
    box([0.5, 1.0, 7], [172, 0, -4.2], '#8fa0a8'),
    box([0.5, 1.0, 7], [190, 0, -4.2], '#8fa0a8'),

    // ---- 210 PRESS: the little model plane on its podium, papers and two camera flashes.
    box([0.6, 0.45, 0.6], [213.5, 1.15, -2.0], '#aeb9c0'),
    box([2.8, 0.14, 0.5], [213.5, 1.6, -2.0], '#c9d2d8'),
    box([0.3, 1.0, 0.3], [213.5, 2.0, -2.0], '#b9c4ca'),
    box([1.2, 0.08, 0.9], [208.6, 1.15, 0.8], '#f0e9d6'),
    ...[207.5, 212.5].map(x => box([0.5, 0.5, 0.5], [x, 1.6, 3.0], '#3a3a42')),
    ...[207.5, 212.5].map(x => box([0.3, 0.3, 0.1], [x, 1.6, 3.28], '#fff6c8', { ink: 0 })),
  ],

  // Rounded clouds (sky), dust (tickets) and the inflating silver fuselage (cabin).
  bushes: [
    // 30 — dense cloud banks BEHIND the passengers so the jet visibly bulldozes through them.
    bush(27, -4.5, 3.2, '#f4f8fb'), bush(30, -6.2, 4.0, '#eaf3fa'),
    bush(33.2, -4.6, 3.4, '#f4f8fb'), bush(30.8, -8, 2.8, '#dbe9f5'),
    bush(25.4, -6.5, 2.6, '#f4f8fb'), bush(35.4, -6.6, 2.6, '#eaf3fa'),
    // 60 — the cartoon dust cloud thrown up by the ticket scrum.
    bush(58.5, 1.6, 1.5, '#d8cbb0'), bush(61.6, 2.0, 1.4, '#e0d3b8'),
    // 150 — the cabin swelling like a balloon; these sit just behind the square window.
    bush(150, -5.6, 4.6, '#dbe3e8'), bush(145.8, -5.2, 2.8, '#cfd9df'),
    bush(154.2, -5.2, 2.8, '#cfd9df'),
  ],

  stripes: runwayPaint,

  // Lamps live at the far LEFT edge of each zone: a lamp in the middle of x 60/90/120/210
  // put a thick green pole straight between the camera and the characters in the old render.
  lamps: [
    { x: -11, z: 3, h: 6.5 }, { x: 52, z: 2, h: 6.5 }, { x: 82, z: 2, h: 6.5 },
    { x: 112, z: 2, h: 6.5 }, { x: 137, z: 2, h: 6.5 }, { x: 166, z: 2, h: 6.5 },
    { x: 202, z: 2, h: 6.5 },
  ],
  signs: [
    { text: 'RUNWAY 09', x: -7, y: 2.6, z: 2.0, w: 3.4, h: 0.7, bg: '#2f4a3a', fg: '#f2e8cc', post: true },
    { text: 'SOLD OUT', x: 60, y: 1.9, z: -1.9, w: 3.6, h: 0.7, bg: '#b13b30', fg: '#fff3d6', post: false },
    { text: '!', x: 120, y: 5.9, z: -4.0, w: 1.2, h: 2.0, bg: '#c8392e', fg: '#fff3d6', post: false },
    { text: 'APPROVED', x: 120, y: 1.3, z: -2.0, w: 2.6, h: 0.6, bg: '#b5483e', fg: '#fff0d8', post: false },
    { text: 'TEST TANK', x: 168, y: 2.8, z: 1.4, w: 3.4, h: 0.7, bg: '#3a4a5e', fg: '#f2e8cc', post: true },
  ],
  marks: {
    attendant: [0, 1.4], capt: [30, 1.2], pax1: [30.8, 0.6], pax2: [29.2, 0.6],
    crowd1: [58.4, 1.4], crowd2: [59.6, 2.1], crowd3: [61.2, 1.8], crowd4: [62.4, 1.2],
    engineer: [89.2, 1.2], engineer2: [90.8, 1.4], boss: [120, 0.2],
    cabin_pax1: [150.8, -2.4], cabin_pax2: [149.2, -2.4], tired: [150, -1.4],
    diver1: [178, 1.4], diver2: [182, 1.4], boss2: [210, 0.6], reporter1: [208.6, 2.0], reporter2: [211.4, 2.0],
  },
  bounds: { x: [-14, 224], z: [-8, 20] },
};

// Blender Forge props (metres -> D). Native sizes: jet 3.2 x .9 x 3.3 D, can 8.5 x 9.5 x 7.2 D,
// window 2.9 x 2.7 x 2.5 D. Scale + offsets below put them at the exact camera targets.
export const FORGE = [
  // Shot 01/02/05 orbit + whip around [0, 2.2, -0.5]: a ~8 D wide silver jet behind the attendant.
  { file: 'comet-jet/model.glb', at: [-0.6, -0.9, -1.0], scale: 2.6, color: '#c9d4dc' },
  // Shot 24 orbit around [210, 1.8, 0.8]: a ~1.9 D tin sitting on the press table (y 1.15).
  { file: 'sardine-can/model.glb', at: [210, 1.15, 0.8], scale: 0.22, color: '#c0c8cc' },
  // Shots 15/16/18/19/25 all push into [150, 2, -3]: a ~3 D frame with red corners around it.
  { file: 'sharp-window/model.glb', at: [150, 0, -3.0], scale: 1.05, color: '#cdd6dc' },
];
