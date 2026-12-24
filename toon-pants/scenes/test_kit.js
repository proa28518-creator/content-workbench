export default {
  fps: 30, size: [1080, 1920], duration: 3,
  world: { set: 'park' },
  cast: {
    man: { spec: 'farmer', at: [-0.6, 0.5], ry: 10 },
    wife: { spec: 'greta', at: [0.6, 0.3], ry: -10 },
  },
  acts: { man: { face: [{ t: 0, expr: 'neutral' }] }, wife: { face: [{ t: 0, expr: 'smile' }] } },
  shots: [
    { t0: 0, t1: 1.5, camera: { move: 'park', pos: [0, 2.2, 6.5], target: [0, 2.0, 0], fov: 30 } },
    { t0: 1.5, t1: 3, camera: { move: 'push', from: { pos: [0.4, 2.0, 4.2], target: [0, 2.2, 0] }, to: { pos: [0.2, 2.1, 3.4], target: [0, 2.2, 0] } } },
  ],
}
