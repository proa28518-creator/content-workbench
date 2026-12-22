// "الشبح" (The Phantom of Heilbronn) — one world, eight far-apart places. Units D (head diameter).
// Zones along x: 0 crime alley, 30 three-countries board, 60 DNA lab, 90 Phantom HQ, 120 CCTV room,
// 150 asylum office, 180 sterile swab lab, 210 swab packing factory.
// Flat saturated colours, ink outlines, warm-lit/cool-shadow kit + hand-built THREE extras in set.js.

export const Z = { alley: 0, board: 30, dna: 60, hq: 90, cctv: 120, asylum: 150, swab: 180, factory: 210 };

const box = (size, at, color, extra = {}) => ({ size, at, color, ...extra });
const bush = (x, z, s, color) => ({ x, z, s, color });

export const DESCRIPTION = {
  name: 'phantom_eight_places',
  sky: { top: '#121a30', hor: '#3d3752', low: '#c98a6a' },
  sun: { dir: [-0.5, 0.68, 0.5], warm: '#ffe2bd', cool: '#8f9dd0' },

  // One continuous base at y -0.02, then a distinct floor per zone.
  ground: [
    { kind: 'floor', color: '#70808a', x: [-14, 224], z: [-9, 22], y: -0.02, tile: 8 },
    { kind: 'paving', color: '#4f5a70', x: [-15, 15], z: [-9, 22], tile: 3.4 },     // 0 night alley
    { kind: 'floor', color: '#c9b68f', x: [16, 44], z: [-9, 22], tile: 3 },         // 30 case board
    { kind: 'floor', color: '#bfd8e0', x: [46, 74], z: [-9, 22], tile: 3 },         // 60 DNA lab
    { kind: 'floor', color: '#564250', x: [76, 104], z: [-9, 22], tile: 3 },        // 90 phantom HQ
    { kind: 'floor', color: '#28344c', x: [106, 134], z: [-9, 22], tile: 3 },       // 120 CCTV room
    { kind: 'floor', color: '#b4ad94', x: [136, 164], z: [-9, 22], tile: 3 },       // 150 asylum office
    { kind: 'floor', color: '#c9e2e4', x: [166, 194], z: [-9, 22], tile: 3 },       // 180 swab lab
    { kind: 'floor', color: '#d1deca', x: [196, 224], z: [-9, 22], tile: 3 },       // 210 packing hall
  ],

  walls: [
    // ---- 0 CRIME ALLEY: night blue plaster, POLIZEI / TATORT sign.
    { x: 0, z: -4.6, w: 24, h: 10, th: 6, color: '#34415c', tex: 'plaster',
      sign: { text: 'TATORT', y: 5.05, w: 5.6, h: 1.1, bg: '#14203a', fg: '#ffd36a' },
      door: { x: -7.2, h: 3.3, color: '#22304a' },
      windows: [{ x: 7.4, y: 1.6, w: 3.6, h: 2.6 }] },
    { x: -11.2, z: 1.8, w: 9, h: 9.4, th: 5, ry: 72, color: '#2c3950', tex: 'plaster', windows: 0 },
    { x: 11.2, z: 1.8, w: 9, h: 9.2, th: 5, ry: -72, color: '#2f3c54', tex: 'plaster', windows: 0 },

    // ---- 30 THREE COUNTRIES: warm investigation room.
    { x: 30, z: -4.4, w: 24, h: 10, th: 6, color: '#d8c9a8', tex: 'plaster',
      sign: { text: '3 COUNTRIES', y: 4.9, w: 6.2, h: 1.15, bg: '#2f4a3a', fg: '#f2e8cc' },
      windows: [{ x: -8.2, y: 1.6, w: 2.8, h: 2.3 }, { x: 8.2, y: 1.6, w: 2.8, h: 2.3 }] },

    // ---- 60 DNA LAB: clean pale cyan lab.
    { x: 60, z: -4.6, w: 24, h: 10.5, th: 6, color: '#dbe6ec', tex: 'plaster',
      sign: { text: 'DNA-LABOR', y: 5.1, w: 6.0, h: 1.15, bg: '#17385a', fg: '#e8f8ff' },
      windows: [{ x: -8.4, y: 1.6, w: 2.8, h: 2.4 }, { x: 8.4, y: 1.6, w: 2.8, h: 2.4 }] },

    // ---- 90 PHANTOM HQ: dark plum press/war room.
    { x: 90, z: -4.6, w: 24, h: 11, th: 6, color: '#3c3348', tex: 'plaster',
      sign: { text: 'PHANTOM HQ', y: 6.55, w: 6.4, h: 1.25, bg: '#15121c', fg: '#ff6a6a' },
      windows: [{ x: -8.5, y: 1.8, w: 2.6, h: 2.3 }, { x: 8.5, y: 1.8, w: 2.6, h: 2.3 }] },

    // ---- 120 CCTV: deep navy control room.
    { x: 120, z: -4.6, w: 24, h: 11, th: 6, color: '#1f2b40', tex: 'plaster',
      sign: { text: 'CCTV', y: 6.35, w: 4.2, h: 1.2, bg: '#0c1626', fg: '#6ff0e6' }, windows: 0 },

    // ---- 150 ASYLUM OFFICE: olive-cream government office.
    { x: 150, z: -4.6, w: 24, h: 11, th: 6, color: '#d7cfb8', tex: 'plaster',
      sign: { text: 'ASYLBEHÖRDE', y: 5.4, w: 6.8, h: 1.15, bg: '#353b55', fg: '#f2e8cc' },
      windows: [{ x: -8.4, y: 1.7, w: 2.8, h: 2.4 }, { x: 8.4, y: 1.7, w: 2.8, h: 2.4 }] },

    // ---- 180 STERILE SWAB LAB: mint cleanroom.
    { x: 180, z: -4.6, w: 24, h: 11, th: 6, color: '#cfe3e8', tex: 'plaster',
      sign: { text: 'STERIL-LABOR', y: 5.35, w: 6.4, h: 1.15, bg: '#1c4a5a', fg: '#eafcff' },
      windows: [{ x: -8.4, y: 1.7, w: 2.8, h: 2.4 }, { x: 8.4, y: 1.7, w: 2.8, h: 2.4 }] },

    // ---- 210 SWAB PACKING FACTORY: pale green packing hall.
    { x: 210, z: -4.8, w: 24, h: 11, th: 6, color: '#cfe0cf', tex: 'plaster',
      sign: { text: 'SWAB PACKING', y: 5.5, w: 6.6, h: 1.15, bg: '#1c5548', fg: '#fff3c8' },
      windows: [{ x: -7.8, y: 1.6, w: 3.4, h: 2.6, shop: true }, { x: 7.8, y: 1.6, w: 3.4, h: 2.6, shop: true }] },
  ],

  counters: [
    // 30 — theft table on the left, evidence table center
    { x: 27.7, z: -2.6, w: 4.0, d: 1.3, h: 1.25, color: '#6d523e', top: '#e6d6b8' },
    { x: 30.2, z: -2.9, w: 3.2, d: 1.2, h: 1.15, color: '#8a6a52', top: '#e8dcc4' },
    // 60 — DNA lab bench
    { x: 59.6, z: -2.9, w: 6.4, d: 1.3, h: 1.3, color: '#9fb3bd', top: '#eef6f8' },
    { x: 63.9, z: -2.8, w: 2.4, d: 1.2, h: 1.3, color: '#8aa0ab', top: '#eef6f8' },
    // 90 — HQ press desk
    { x: 90.2, z: -2.7, w: 7.2, d: 1.5, h: 1.2, color: '#59414e', top: '#e8d8c0' },
    { x: 94.2, z: -2.5, w: 3.2, d: 1.3, h: 1.25, color: '#4f3a45', top: '#e8d8c0' },
    // 120 — CCTV console
    { x: 120.2, z: -2.9, w: 7.4, d: 1.4, h: 1.25, color: '#2f3c54', top: '#8fa3b8' },
    { x: 124.2, z: -2.5, w: 2.8, d: 1.2, h: 1.2, color: '#2a364c', top: '#8fa3b8' },
    // 150 — asylum office desk
    { x: 150.2, z: -2.7, w: 6.6, d: 1.4, h: 1.25, color: '#7c6a50', top: '#e8dfc8' },
    { x: 154.0, z: -2.7, w: 2.4, d: 1.2, h: 1.25, color: '#6d7a6a', top: '#e8dfc8' },
    // 180 — sterile swab lab bench
    { x: 180.6, z: -2.9, w: 5.4, d: 1.5, h: 1.3, color: '#8fb0ba', top: '#eef8fa' },
    { x: 184.2, z: -2.8, w: 2.6, d: 1.3, h: 1.3, color: '#8fb0ba', top: '#eef8fa' },
    // 210 — swab packing conveyor base
    { x: 211.4, z: -1.7, w: 8.6, d: 1.6, h: 1.05, color: '#5f7d78', top: '#9fb3ad' },
    { x: 216.0, z: -2.6, w: 2.6, d: 1.3, h: 1.2, color: '#6d8a7e', top: '#c9d6cc' },
  ],

  boxes: [
    // ================= 0 CRIME ALLEY =================
    box([2.3, 1.7, 1.35], [-3.8, 0, -1.8], '#2e5a4e'),            // police dumpster
    box([2.4, 0.16, 1.45], [-3.8, 1.7, -1.8], '#24483f'),
    box([1.1, 0.9, 0.9], [3.5, 0, -1.9], '#8a6a4a', { tex: 'planks' }),
    box([0.8, 0.7, 0.75], [3.7, 0.9, -1.95], '#a87f56', { tex: 'planks', ry: 16 }),
    box([0.9, 0.8, 0.9], [4.6, 0, -1.2], '#7c5a3c', { tex: 'planks', ry: -12 }),
    box([0.8, 1.3, 0.8], [5.4, 0, -0.6], '#8f6c48', { shape: 'cyl' }),
    // street kerb stripe
    box([10.5, 0.05, 0.35], [0.4, 0.0, 3.6], '#c9b468', { ink: 0.012 }),
    box([10.5, 0.05, 0.35], [0.4, 0.0, 5.6], '#c9b468', { ink: 0.012 }),

    // ================= 30 THREE COUNTRIES =================
    // loot on the theft table (y 1.25)
    box([0.9, 0.24, 0.42], [26.7, 1.25, -2.5], '#e6b83a'),
    box([0.8, 0.22, 0.4], [26.8, 1.49, -2.55], '#f0c84e', { ry: 8 }),
    box([0.72, 0.2, 0.38], [26.9, 1.71, -2.5], '#ffd45e', { ry: -6 }),
    box([0.42, 0.34, 0.42], [28.0, 1.25, -2.4], '#f0c84e', { shape: 'cyl' }),
    box([0.36, 0.3, 0.36], [28.0, 1.59, -2.4], '#ffd45e', { shape: 'cyl' }),
    box([0.7, 0.5, 0.4], [28.9, 1.25, -2.6], '#b84a4a', { ry: -10 }),
    box([0.14, 0.14, 0.7], [29.35, 1.25, -2.55], '#e8dfc8'),
    // evidence boxes & folders on center table (y 1.15)
    box([1.1, 0.36, 0.8], [29.4, 1.15, -2.9], '#b98c4a', { tex: 'planks' }),
    box([0.95, 0.3, 0.7], [30.5, 1.15, -2.85], '#a87c44', { tex: 'planks', ry: 8 }),
    box([0.8, 0.06, 0.55], [30.2, 1.45, -2.9], '#f4efe0', { ry: -6 }),
    box([0.42, 0.1, 0.42], [30.9, 1.45, -2.7], '#d8d2c0', { shape: 'cyl' }),
    // filing cabinets
    box([1.6, 2.5, 1.0], [37.2, 0, -3.7], '#8c9aa2'),
    box([1.6, 2.0, 1.0], [22.6, 0, -3.7], '#8c9aa2'),
    box([0.9, 1.2, 0.9], [21.8, 0, -1.2], '#6d4a34'),

    // ================= 60 DNA LAB =================
    // vial racks on bench (top y 1.3)
    box([0.3, 0.62, 0.3], [57.9, 1.3, -2.9], '#39c7d8', { shape: 'cyl' }),
    box([0.3, 0.62, 0.3], [58.35, 1.3, -2.85], '#ff5f9e', { shape: 'cyl' }),
    box([0.3, 0.62, 0.3], [58.8, 1.3, -2.9], '#ffd36a', { shape: 'cyl' }),
    box([0.3, 0.62, 0.3], [59.25, 1.3, -2.85], '#7fb8ff', { shape: 'cyl' }),
    box([1.6, 0.16, 0.6], [58.6, 1.3, -2.88], '#b9d2dc'),
    // microscope
    box([0.7, 0.18, 0.6], [58.8, 1.3, -2.3], '#3a4a5e'),
    box([0.2, 0.8, 0.22], [59.02, 1.48, -2.35], '#3a4a5e'),
    box([0.16, 0.16, 0.5], [59.02, 2.0, -2.2], '#2d3b4d'),
    box([0.22, 0.14, 0.22], [58.8, 1.62, -2.3], '#8fd6e6', { shape: 'cyl' }),
    // analyzer/terminal box
    box([1.7, 1.05, 0.55], [61.1, 1.3, -2.8], '#2c3e55'),
    box([1.44, 0.78, 0.06], [61.1, 1.43, -2.5], '#39d6c6', { ink: 0.01 }),
    // centrifuge + racks
    box([1.0, 0.8, 1.0], [62.6, 1.3, -2.85], '#d9e3e8', { shape: 'cyl' }),
    box([0.8, 0.5, 0.8], [62.6, 2.1, -2.85], '#b7c9d1', { shape: 'cyl' }),
    box([1.3, 0.14, 0.7], [64.0, 1.3, -2.75], '#a7bfca'),
    box([0.26, 0.5, 0.26], [63.6, 1.44, -2.75], '#39c7d8', { shape: 'cyl' }),
    box([0.26, 0.5, 0.26], [63.95, 1.44, -2.75], '#ff5f9e', { shape: 'cyl' }),
    box([0.26, 0.5, 0.26], [64.3, 1.44, -2.75], '#ffd36a', { shape: 'cyl' }),
    // filing cabinet far right
    box([1.6, 2.5, 1.0], [65.5, 0, -3.7], '#8c9aa2'),

    // ================= 90 PHANTOM HQ =================
    // stacks of case files on tables (table top y 1.2)
    box([1.0, 0.16, 0.72], [87.6, 1.2, -2.6], '#f0e9d6'),
    box([0.95, 0.14, 0.68], [87.65, 1.36, -2.62], '#e6dcc4', { ry: 5 }),
    box([0.9, 0.14, 0.66], [87.6, 1.5, -2.6], '#f4efe0', { ry: -4 }),
    box([1.0, 0.18, 0.72], [89.0, 1.2, -2.5], '#e2d6bc'),
    box([0.9, 0.14, 0.68], [89.05, 1.38, -2.52], '#f0e9d6', { ry: 6 }),
    box([0.95, 0.16, 0.7], [91.2, 1.2, -2.55], '#f0e9d6', { ry: -5 }),
    box([0.9, 0.14, 0.66], [91.35, 1.36, -2.5], '#e6dcc4'),
    box([0.55, 0.4, 0.4], [90.2, 1.2, -2.55], '#5a3a3a'),              // radio/recorder
    box([0.22, 0.24, 0.22], [90.2, 1.6, -2.4], '#c0c8cc', { shape: 'cyl' }), // mic
    // boxes/crates on the floor left & right
    box([1.3, 1.0, 1.0], [86.4, 0, -1.4], '#8a6a52', { tex: 'planks' }),
    box([1.0, 0.8, 0.9], [86.6, 1.0, -1.45], '#a07a58', { tex: 'planks', ry: 14 }),
    box([1.3, 1.1, 1.0], [94.4, 0, -0.8], '#7a5a46', { tex: 'planks' }),
    box([1.0, 0.8, 0.9], [94.2, 1.1, -0.85], '#9a7452', { tex: 'planks', ry: -12 }),
    // press camera tripods (simple boxes) left & right
    box([0.5, 1.3, 0.5], [87.3, 0, 2.0], '#2a2a34'),
    box([0.65, 0.45, 0.45], [87.3, 1.3, 2.0], '#3a3a46'),
    box([0.5, 1.3, 0.5], [93.0, 0, 2.2], '#2a2a34'),
    box([0.65, 0.45, 0.45], [93.0, 1.3, 2.2], '#3a3a46'),

    // ================= 120 CCTV CONTROL ROOM =================
    // coffee mugs on console (top y 1.25)
    box([0.28, 0.36, 0.28], [117.6, 1.25, -2.6], '#f0e6d2', { shape: 'cyl' }),
    box([0.28, 0.36, 0.28], [118.15, 1.25, -2.8], '#e0b48a', { shape: 'cyl' }),
    box([0.28, 0.36, 0.28], [118.65, 1.25, -2.55], '#f0e6d2', { shape: 'cyl' }),
    box([0.28, 0.36, 0.28], [119.1, 0, -2.4], '#c9d6e0', { shape: 'cyl' }),
    // file stacks / keyboards on console
    box([1.0, 0.5, 0.7], [121.2, 1.25, -2.8], '#d8c9a8'),
    box([0.95, 0.44, 0.66], [122.0, 1.25, -2.85], '#cdbf9c', { ry: 6 }),
    box([1.2, 0.14, 0.55], [120.6, 1.25, -2.55], '#e6e0d2'),
    box([0.9, 0.12, 0.5], [122.9, 1.25, -2.55], '#dcd6c8', { ry: -4 }),
    // server racks with LEDs are built in set.js; cabinet far right
    box([1.6, 2.8, 0.9], [125.4, 0, -3.6], '#17233a'),
    box([1.6, 2.4, 0.9], [114.4, 0, -3.6], '#17233a'),

    // ================= 150 ASYLUM OFFICE =================
    // document trays, phone, stamp on desk (top y 1.25)
    box([1.05, 0.06, 0.74], [148.5, 1.25, -2.55], '#f6f2e6', { ry: 6 }),
    box([1.0, 0.05, 0.7], [148.7, 1.31, -2.62], '#efe9da', { ry: -4 }),
    box([0.9, 0.14, 0.62], [149.3, 1.25, -2.7], '#d8c9a8'),
    box([0.34, 0.28, 0.34], [150.1, 1.25, -2.6], '#3a3a46'),          // phone base
    box([0.3, 0.1, 0.5], [150.14, 1.53, -2.62], '#2c2c36'),
    box([0.4, 0.24, 0.4], [151.4, 1.25, -2.5], '#b5483e'),           // stamp
    box([0.14, 0.3, 0.14], [151.4, 1.49, -2.5], '#6d4a34'),
    // computer terminal on desk
    box([1.5, 1.0, 0.5], [152.0, 1.25, -2.8], '#2c3e55'),
    box([1.26, 0.72, 0.06], [152.0, 1.39, -2.52], '#39d6c6', { ink: 0.01 }),
    box([1.2, 0.1, 0.5], [152.0, 1.25, -2.35], '#dfe4e8'),
    // filing shelves both sides
    box([1.6, 2.6, 1.0], [146.2, 0, -3.7], '#8c9aa2'),
    box([1.6, 2.6, 1.0], [153.8, 0, -3.7], '#8c9aa2'),
    box([1.2, 0.9, 0.9], [145.3, 0, -1.2], '#7d8a7a', { tex: 'planks' }),
    box([1.1, 0.8, 0.85], [154.8, 0, -1.0], '#7d8a7a', { tex: 'planks' }),

    // ================= 180 STERILE SWAB LAB =================
    // trays & racks on bench (top y 1.3)
    box([1.6, 0.16, 1.0], [178.3, 1.3, -2.85], '#d8ecf0'),
    box([1.6, 0.16, 1.0], [181.6, 1.3, -2.85], '#d8ecf0'),
    box([0.26, 0.62, 0.26], [177.7, 1.3, -2.7], '#7fd6e6', { shape: 'cyl' }),
    box([0.26, 0.62, 0.26], [183.4, 1.3, -2.7], '#ff8ac0', { shape: 'cyl' }),
    box([0.26, 0.62, 0.26], [183.8, 1.3, -2.72], '#ffd36a', { shape: 'cyl' }),
    box([1.4, 0.14, 0.75], [185.3, 1.3, -2.75], '#a7c4cc'),
    box([0.3, 0.6, 0.3], [184.9, 1.44, -2.75], '#39c7d8', { shape: 'cyl' }),
    box([0.3, 0.6, 0.3], [185.35, 1.44, -2.75], '#b9f0e6', { shape: 'cyl' }),
    // overhead UV lamp bar (purple) — glow added in set.js
    box([5.2, 0.4, 0.8], [180.5, 5.55, -1.4], '#5a4a8a'),
    box([4.6, 0.1, 0.5], [180.5, 5.45, -1.4], '#c8a8ff', { ink: 0.01 }),
    // tall cabinets far sides
    box([1.6, 2.6, 1.0], [174.4, 0, -3.7], '#a9c0c8'),
    box([1.6, 2.6, 1.0], [186.0, 0, -3.7], '#a9c0c8'),

    // ================= 210 SWAB PACKING FACTORY =================
    // cartons beside the line (conveyor body itself goes on the counter in set.js)
    box([1.0, 0.8, 0.85], [207.5, 0, -0.5], '#c79a5e'),
    box([1.0, 0.75, 0.85], [207.55, 0.8, -0.52], '#d2a66a', { ry: 7 }),
    box([1.0, 0.8, 0.85], [208.4, 0, 2.5], '#c79a5e'),
    box([0.9, 0.72, 0.8], [208.45, 0.8, 2.5], '#d2a66a', { ry: -6 }),
    box([1.05, 0.85, 0.9], [214.8, 0, 0.2], '#c79a5e'),
    box([1.0, 0.8, 0.85], [214.85, 0.85, 0.15], '#d2a66a', { ry: 8 }),
    // boxes of swabs sitting on the conveyor (counter top y 1.05)
    box([1.05, 0.42, 0.8], [207.9, 1.05, -1.65], '#eef3f2'),
    box([1.05, 0.42, 0.8], [209.2, 1.05, -1.65], '#dfeae6'),
    box([1.05, 0.42, 0.8], [210.5, 1.05, -1.65], '#eef3f2'),
    box([1.05, 0.42, 0.8], [211.8, 1.05, -1.65], '#dfeae6'),
    box([1.05, 0.42, 0.8], [213.1, 1.05, -1.65], '#eef3f2'),
    box([1.05, 0.42, 0.8], [214.4, 1.05, -1.65], '#dfeae6'),
    // shelf rack on far right with cartons
    box([1.8, 3.8, 0.9], [218.8, 0, -3.2], '#9fb3a7'),
    box([1.1, 0.7, 0.7], [218.8, 0.4, -2.6], '#d2a66a'),
    box([1.1, 0.7, 0.7], [218.8, 1.7, -2.6], '#c79a5e'),
    box([1.1, 0.7, 0.7], [218.8, 2.9, -2.6], '#d2a66a'),
    box([1.6, 2.6, 1.0], [201.4, 0, -3.7], '#a9bfb2'),
  ],

  bushes: [],
  stripes: [],
  trees: [],

  lamps: [
    { x: -9.4, z: 4.6, h: 7.0 },
    { x: 21.0, z: 3.0, h: 6.5 },
    { x: 51.0, z: 3.0, h: 6.5 },
    { x: 81.0, z: 3.0, h: 6.5 },
    { x: 111.0, z: 3.0, h: 6.5 },
    { x: 141.0, z: 3.0, h: 6.5 },
    { x: 171.0, z: 3.0, h: 6.5 },
    { x: 201.0, z: 3.0, h: 6.5 },
  ],

  signs: [
    { text: 'POLIZEI', x: -5.4, y: 2.6, z: 0.9, w: 3.0, h: 0.62, bg: '#f2c94a', fg: '#1a1a22', post: true },
    { text: 'EVIDENZ', x: 24.2, y: 2.5, z: -0.4, w: 2.6, h: 0.56, bg: '#2f4a3a', fg: '#f2e8cc', post: false },
    { text: 'GESUCHT', x: 85.2, y: 2.7, z: -0.8, w: 2.4, h: 0.56, bg: '#b13b30', fg: '#fff3d6', post: false },
    { text: 'NO SIGNAL', x: 126.6, y: 2.5, z: -0.6, w: 2.4, h: 0.5, bg: '#231a2a', fg: '#ff6a6a', post: false },
    { text: 'STERILE', x: 176.2, y: 2.7, z: -0.6, w: 2.2, h: 0.56, bg: '#1c6a4e', fg: '#eafff2', post: false },
    { text: 'STERILE', x: 204.2, y: 2.8, z: -0.8, w: 2.2, h: 0.56, bg: '#1c6a4e', fg: '#eafff2', post: false },
  ],

  marks: {
    // zone 0
    inspector_alley: [-0.95, 0.75], boss_alley: [0.95, 0.45],
    // zone 30
    boss_theft: [28.85, 0.65], inspector_murder: [31.15, 0.6],
    // zone 60
    engineer_dna: [59.2, 0.8], inspector_dna: [60.95, 0.5],
    // zone 90
    reporter_l: [88.3, 0.9], boss_hq: [90.05, 0.7], inspector_hq: [91.6, 0.5], reporter_r: [92.3, 1.2],
    // zone 120
    inspector_cctv: [119.25, 0.8], engineer_cctv: [120.55, 0.45],
    // zone 150
    inspector_asylum: [149.5, 0.7], engineer_asylum: [150.15, 1.45], applicant_asylum: [150.95, 0.55],
    // zone 180
    engineer_swab: [179.45, 0.7], inspector_swab: [180.85, 0.5],
    // zone 210
    boss_factory: [209.55, 0.8], inspector_factory: [210.55, 1.15], phantom_worker: [212.15, 0.75],
  },
  bounds: { x: [-15, 224], z: [-9, 22] },
};
