// Test 5s — "سوق الفوانيس" (Lantern Souk at sunset): rich 3D market plaza, 2.5D cast.
// Units D (head diameter). The camera is a tight 9:16 frame, so all hero detail sits inside x -4..4.

const box = (size, at, color, extra = {}) => ({ size, at, color, ...extra });

export const DESCRIPTION = {
  name: 'lantern_souk',
  sky: { top: '#241a3f', hor: '#d86f4f', low: '#f0b46a' },
  sun: { dir: [-0.55, 0.50, 0.62], warm: '#ffb36b', cool: '#6f5b9e' },

  ground: [
    { kind: 'paving', color: '#c29464', x: [-16, 16], z: [-9, 24], tile: 2.4 },
    { kind: 'sand', color: '#d7ad78', x: [-2.2, 2.2], z: [-4.5, 9], tile: 3.0, y: 0.004 },
  ],

  walls: [
    // Hero shopfront at the back of the plaza.
    { x: 0, z: -4.6, w: 14, h: 8.6, th: 6, color: '#d49a66', tex: 'plaster',
      sign: { text: 'SOUK AL FANOUS', y: 5.25, w: 6.4, h: 1.05, bg: '#5b2430', fg: '#ffd98f' },
      windows: [
        { x: -2.7, y: 1.15, w: 2.1, h: 2.45, shop: true },
        { x: 2.7, y: 1.15, w: 2.1, h: 2.45, shop: true },
      ] },
    // Taller neighbours so the skyline never ends in a bare horizon.
    { x: -9.2, z: -5.4, w: 6.2, h: 11.5, th: 5, color: '#b67850', tex: 'plaster', windows: 0 },
    { x: 9.2, z: -5.4, w: 6.2, h: 11.0, th: 5, color: '#c58a5a', tex: 'plaster', windows: 0 },
    // Building fronts running along both sides of the plaza (angled in for depth).
    { x: -8.4, z: 1.5, w: 8, h: 9.6, th: 4, ry: 68, color: '#b0734d', tex: 'plaster', windows: 0 },
    { x: 8.4, z: 1.5, w: 8, h: 9.2, th: 4, ry: -68, color: '#bd8156', tex: 'plaster', windows: 0 },
  ],

  huts: [
    { x: -4.05, z: -1.35, w: 2.45, d: 2.35, h: 4.15, color: '#8b5a3c', roof: '#c6473b', door: { x: 0.38, h: 3.0 }, window: { x: -0.52 } },
    { x: 4.05, z: -1.35, w: 2.45, d: 2.35, h: 4.35, color: '#7a5138', roof: '#2b7a82', door: { x: -0.38, h: 3.0 }, window: { x: 0.52 } },
  ],

  tables: [
    { x: 0.05, z: 0.55, w: 3.45, d: 1.45, h: 1.15, color: '#7b4a2d' },
    { x: -3.3, z: 2.9, w: 1.7, d: 1.2, h: 1.05, color: '#8a5735' },
    { x: 3.35, z: 3.1, w: 1.7, d: 1.2, h: 1.05, color: '#8a5735' },
  ],

  counts: undefined,
  counters: [
    { x: -3.95, z: 2.3, w: 1.9, d: 1.1, h: 1.2, color: '#8d5a3a', top: '#e0c08a' },
  ],

  boxes: [
    // ---- market crates & barrels framing the stage
    box([1.0, 0.95, 1.0], [-2.55, 0, 0.55], '#8a5a36', { tex: 'planks' }),
    box([0.68, 0.62, 0.68], [-2.5, 0.95, 0.5], '#b3743f', { tex: 'planks', ry: 14 }),
    box([0.9, 0.8, 0.9], [-2.85, 0, 2.1], '#7c5132', { tex: 'planks', ry: -10 }),
    box([0.62, 0.5, 0.62], [-2.82, 0.8, 2.05], '#b87b44', { tex: 'planks', ry: 22 }),
    box([0.85, 1.1, 0.85], [2.55, 0, 0.45], '#8a5a36', { shape: 'cyl' }),
    box([0.75, 0.9, 0.75], [2.7, 0, 1.8], '#9b643c', { shape: 'cyl' }),
    box([0.9, 0.72, 0.9], [2.65, 0, 3.0], '#7b5131', { tex: 'planks', ry: 12 }),
    box([0.7, 0.5, 0.7], [2.6, 0.72, 2.95], '#c0443b', { shape: 'cyl' }),

    // ---- baskets of produce on the side tables
    box([0.62, 0.34, 0.62], [-3.45, 1.05, 2.75], '#c58b42', { shape: 'cyl' }),
    box([0.54, 0.28, 0.54], [-3.45, 1.36, 2.75], '#e0702e', { shape: 'cyl' }),
    box([0.58, 0.32, 0.58], [-3.1, 1.05, 3.15], '#b67c39', { shape: 'cyl' }),
    box([0.5, 0.26, 0.5], [-3.1, 1.34, 3.15], '#d8a331', { shape: 'cyl' }),
    box([0.62, 0.34, 0.62], [3.35, 1.05, 2.95], '#c58b42', { shape: 'cyl' }),
    box([0.54, 0.28, 0.54], [3.35, 1.36, 2.95], '#a43e56', { shape: 'cyl' }),
    box([0.58, 0.32, 0.58], [3.7, 1.05, 3.35], '#b67c39', { shape: 'cyl' }),
    box([0.5, 0.26, 0.5], [3.7, 1.34, 3.35], '#6a9a43', { shape: 'cyl' }),

    // ---- pottery & wares on the hero table (top at y 1.15; cloth sits at 1.18)
    box([0.4, 0.68, 0.4], [-1.45, 1.19, 0.72], '#b8502e', { shape: 'cyl' }),
    box([0.26, 0.16, 0.26], [-1.45, 1.87, 0.72], '#d8a24a', { shape: 'cyl' }),
    box([0.36, 0.52, 0.36], [1.5, 1.19, 0.55], '#2f7e86', { shape: 'cyl' }),
    box([0.24, 0.14, 0.24], [1.5, 1.71, 0.55], '#e6b35a', { shape: 'cyl' }),
    box([0.5, 0.15, 0.5], [-0.98, 1.19, 1.02], '#d9a441', { shape: 'cyl' }),
    box([0.5, 0.16, 0.5], [1.02, 1.19, 1.0], '#a53c4f', { shape: 'cyl' }),
    box([0.2, 0.7, 0.2], [1.28, 1.19, 0.18], '#e0b257', { shape: 'cyl' }),
    box([0.18, 0.56, 0.18], [-1.15, 1.19, 0.18], '#3c7a86', { shape: 'cyl' }),

    // ---- spice sacks / pots by the right barrel and left crates
    box([0.55, 0.4, 0.55], [2.1, 0, 2.55], '#c9873a', { shape: 'cyl' }),
    box([0.45, 0.3, 0.45], [2.1, 0.4, 2.55], '#8f2f2a', { shape: 'cyl' }),
    box([0.5, 0.34, 0.5], [-2.15, 0, 3.1], '#b67c3d', { shape: 'cyl' }),
    box([0.42, 0.26, 0.42], [-2.15, 0.34, 3.1], '#d1a033', { shape: 'cyl' }),

    // ---- a low rug (thin boxes keep the ink outline & lighting of the kit)
    box([4.1, 0.035, 7.2], [0.05, 0.012, 2.6], '#722434', { ink: 0.012 }),
    box([3.55, 0.03, 6.65], [0.05, 0.05, 2.6], '#a63a3f', { ink: 0.012 }),
    box([3.0, 0.03, 6.1], [0.05, 0.085, 2.6], '#c8753d', { ink: 0.012 }),
    box([2.6, 0.03, 5.7], [0.05, 0.12, 2.6], '#8e2f3c', { ink: 0.012 }),
    box([1.0, 0.03, 1.0], [0.05, 0.155, 3.6], '#e6b35a', { ink: 0.01, ry: 45 }),
    box([0.52, 0.03, 0.52], [0.05, 0.19, 3.6], '#5c2030', { ink: 0.01, ry: 45 }),
    box([1.0, 0.03, 1.0], [0.05, 0.155, 1.0], '#e6b35a', { ink: 0.01, ry: 45 }),
    box([0.52, 0.03, 0.52], [0.05, 0.19, 1.0], '#5c2030', { ink: 0.01, ry: 45 }),

    // ---- wall tapestry frame (colourful cloth will hang on it from set.js)
    box([1.7, 2.7, 0.1], [0, 3.35, -4.5], '#5c2030', { ink: 0.02 }),
  ],

  stripes: [
    { at: [0.05, 6.5], size: [3.9, 0.22], color: '#e6b35a' },
    { at: [0.05, 2.1], size: [3.9, 0.22], color: '#e6b35a' },
  ],

  trees: [
    { x: -5.6, z: -3.9, h: 10.5 },
    { x: 5.7, z: -4.0, h: 11.5 },
  ],
  bushes: [
    { x: -2.95, z: -2.1, s: 0.75, color: '#3f7a4b' },
    { x: 2.95, z: -2.15, s: 0.8, color: '#3a7046' },
    { x: -5.1, z: 4.6, s: 1.25, color: '#39704a' },
    { x: 5.0, z: 4.9, s: 1.35, color: '#346846' },
  ],

  lamps: [
    { x: -3.2, z: 4.4, h: 6.6 },
    { x: 3.2, z: 4.6, h: 6.6 },
  ],

  signs: [
    { text: 'LANTERNS', x: -3.9, y: 2.85, z: -0.12, w: 1.8, h: 0.48, bg: '#4a2a20', fg: '#ffd98f', post: false },
    { text: 'SPICES', x: 3.95, y: 2.8, z: -0.12, w: 1.55, h: 0.46, bg: '#3f2b20', fg: '#ffd98f', post: false },
  ],

  marks: {
    nour: [-0.72, -0.55], tarek: [0.80, -0.85], center: [0.05, 1.2],
  },
  bounds: { x: [-12, 12], z: [-6, 10] },
};
