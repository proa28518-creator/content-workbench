// de Havilland Comet — one world, eight far-apart places. Units D (1 D ~ head width).
// Zones: x 0 runway, 30 sky, 60 ticket hall, 90 office, 120 meeting, 150 cabin, 180 water tank, 210 press hall.

export const Z = { runway: 0, sky: 30, tickets: 60, office: 90, meeting: 120, cabin: 150, tank: 180, press: 210 };

export const DESCRIPTION = {
  name: 'comet_eight_places',
  sky: { top: '#4a86c8', hor: '#bcd8ee', low: '#e8e2d0' },
  sun: { dir: [-0.5, 0.72, 0.46], warm: '#fff0d8', cool: '#8fa4cc' },
  ground: [
    { kind: 'paving', color: '#b8b0a0', x: [-14, 14], z: [-7, 16], tile: 4 },
    { kind: 'floor', color: '#d8c9ae', x: [46, 74], z: [-7, 14], tile: 4 },
    { kind: 'floor', color: '#c8c1b2', x: [76, 104], z: [-7, 14], tile: 4 },
    { kind: 'floor', color: '#d2c8b4', x: [106, 134], z: [-7, 14], tile: 4 },
    { kind: 'floor', color: '#c4d2d8', x: [136, 164], z: [-7, 14], tile: 4 },
    { kind: 'paving', color: '#9fa8a4', x: [166, 194], z: [-7, 16], tile: 4 },
    { kind: 'floor', color: '#cfc5b2', x: [196, 224], z: [-7, 14], tile: 4 },
  ],
  water: { z0: -6.5, z1: -1.5, y: -0.9, color: '#4d93b8', x0: 174, x1: 190 },
  walls: [
    { x: 0, z: -4.2, w: 22, h: 9, th: 8, color: '#cfd3d2', tex: 'plaster',
      sign: { text: 'AIRPORT 1954', y: 4.8, w: 6.4, h: 1.0, bg: '#2f4a5e', fg: '#f2e8cc' },
      windows: [{ x: -6, y: 1.0, w: 4, h: 2.6 }] },
    { x: 60, z: -3.4, w: 18, h: 9, th: 8, color: '#e4d7bd', tex: 'plaster',
      sign: { text: 'SOLD OUT', y: 4.3, w: 4.6, h: 1.0, bg: '#a84034', fg: '#fff2d8' },
      door: { x: -6, h: 3.3, color: '#3c5a4e' } },
    { x: 90, z: -3.4, w: 18, h: 9, th: 8, color: '#ded8c6', tex: 'plaster',
      sign: { text: 'DESIGN OFFICE', y: 4.4, w: 5.4, h: 1.0, bg: '#35465a', fg: '#f2e8cc' },
      windows: [{ x: 95, y: 1.0, w: 4, h: 2.6 }] },
    { x: 120, z: -3.4, w: 18, h: 9, th: 8, color: '#d8cdb8', tex: 'plaster',
      sign: { text: 'BOARDROOM', y: 4.4, w: 5.2, h: 1.0, bg: '#4a3a32', fg: '#f4e6c4' } },
    { x: 210, z: -3.4, w: 18, h: 9, th: 8, color: '#dcd2c0', tex: 'plaster',
      sign: { text: 'PRESS', y: 4.4, w: 3.4, h: 1.0, bg: '#5a3a3a', fg: '#fff0d0' } },
  ],
  counters: [
    { x: 60, z: -2.4, w: 6, d: 1.3, h: 1.25 },
    { x: 120, z: -2.4, w: 7, d: 1.6, h: 1.25 },
    { x: 210, z: -2.4, w: 5, d: 1.3, h: 1.25 },
  ],
  tables: [
    { x: 89, z: 0.6, w: 6, d: 2.6, h: 1.15 },
    { x: 120, z: 1.2, w: 9, d: 3.0, h: 1.15 },
    { x: 180, z: 2.6, w: 4, d: 2.2, h: 1.15 },
    { x: 210, z: 0.8, w: 4, d: 2.2, h: 1.15 },
  ],
  boxes: [
    { size: [2.4, 1.1, 3.0], at: [0, 0, -0.6], color: '#c7ccd0' },
    { size: [1.0, 0.5, 2.8], at: [2.6, 0, -0.6], color: '#aeb6bd' },
    { size: [4.6, 0.5, 1.6], at: [0, 1.1, -0.6], color: '#d5dade' },
    { size: [0.8, 0.1, 5.0], at: [3.6, 1.4, -0.6], color: '#9aa4ad' },
    { size: [1.6, 1.2, 1.0], at: [89, 1.15, 0.4], color: '#e8eef4' },
    { size: [2.0, 1.4, 1.2], at: [150, 0, -3.0], color: '#cdd6dc' },
    { size: [0.7, 1.1, 0.7], at: [153, 0, -3.0], color: '#aebac4' },
    { size: [0.7, 1.1, 0.7], at: [147, 0, -3.0], color: '#aebac4' },
    { size: [3.2, 2.6, 2.0], at: [180, 0, -3.5], color: '#c3ccd2' },
    { size: [0.6, 4.6, 0.6], at: [175, 0, -3.6], color: '#d8a83c' },
    { size: [1.4, 0.6, 1.4], at: [210, 1.15, 0.8], color: '#c7ccd0' },
  ],
  stripes: [
    { at: [0, 6.0], size: [40, 3.2], color: '#8d8a80', tex: 'paving' },
    { at: [180, 6.0], size: [24, 2.4], color: '#8fa0a4', tex: 'paving' },
  ],
  lamps: [{ x: -8, z: 6, h: 6.5 }, { x: 60, z: 4, h: 6.5 }, { x: 90, z: 4, h: 6.5 },
    { x: 120, z: 4, h: 6.5 }, { x: 180, z: 6, h: 6.5 }, { x: 210, z: 4, h: 6.5 }],
  signs: [
    { text: 'RUNWAY 09', x: -8, y: 2.6, z: 1.2, w: 3.4, h: 0.7, bg: '#2f4a3a', fg: '#f2e8cc', post: true },
    { text: 'TEST TANK', x: 176, y: 2.8, z: 1.0, w: 3.4, h: 0.7, bg: '#3a4a5e', fg: '#f2e8cc', post: true },
  ],
  marks: {
    attendant: [0, 1.4], capt: [30, 1.2], pax1: [30.8, 0.6], pax2: [29.2, 0.6],
    crowd1: [58.4, 1.4], crowd2: [59.6, 2.1], crowd3: [61.2, 1.8], crowd4: [62.4, 1.2],
    engineer: [89.2, 1.2], engineer2: [90.8, 1.4], boss: [120, 0.2],
    cabin_pax1: [150.8, -2.4], cabin_pax2: [149.2, -2.4], tired: [150, -1.4],
    diver1: [178, 1.4], diver2: [182, 1.4], boss2: [210, 0.6], reporter1: [208.6, 2.0], reporter2: [211.4, 2.0],
  },
  bounds: { x: [-14, 224], z: [-7, 16] },
};

// Blender Forge props (metres scaled to D). Assets added after the MCP generation step.
export const FORGE = [
  { file: 'comet-jet/model.glb', at: [0, 0, -0.5], scale: 0.9, color: '#c9d0d6' },
  { file: 'sardine-can/model.glb', at: [210, 1.45, 0.8], scale: 0.5, color: '#b9c0c4' },
  { file: 'sharp-window/model.glb', at: [150, 0, -3.0], scale: 0.8, color: '#cdd6dc' },
];
