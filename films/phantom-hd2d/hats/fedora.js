// hats/fedora.js: a classic fedora from words — tapered crown with a centre crease and front pinches (teardrop), a contrast
// grosgrain band with a side knot, and a wide snap brim (front dips, sides roll, back snaps up). Built on hats/_kit.js like
// flatcap/strawhat: rigid on the head at `mount` (follow 1), inked, flat two-tone paint.
// spec "hat": { kind: 'fedora', crown: '#3d2f3f', band: '#d9a84c', crownR, crownH, brimW, dent, pinch, tilt, cant, mount }.
import * as THREE from '../three.js';
import * as K from './_kit.js';
export { update } from './_kit.js';

export const DEF = {
  crown: '#3d2f3f', band: '#d9a84c', crownR: .46, crownH: .33, brimW: .33, brimT: .02, bandH: .062,
  taper: .07, dent: .085, pinch: .15, droopFront: .06, flipBack: .085, rollSides: .04,
  ink: '#3a2a33', inkW: .026,
  mount: { x: 0, y: .255, z: 0, rx: 0, ry: 0, rz: 0, scale: 1 }, tilt: 0,
};

export async function build(params = {}) {
  const P = K.params(DEF, params), T = K.tones(P.crown, { dark: .68 }), B = K.tones(P.band, { dark: .72 });
  P.crownLit ??= T.lit; P.crownDark ??= T.dark; P.arc ??= T.arc;
  const { root, body } = K.makeRoot('fedora', P);
  const R = P.crownR, Hh = P.crownH;

  // band: a short ring round the crown's foot, its own colour
  const band = K.lathe([[R * .975, -.04], [R * .99, P.bandH], [.001, P.bandH]]);
  body.add(K.inked(band, K.crownMat(P, { lit: B.lit, dark: B.dark, arcOn: 0 }), 'fedora.band', P, .022));

  // crown: lathe dome, then tapered, pinched at the front upper corners and creased along the top centre
  const g = K.lathe(K.domeProfile(R, Hh, { bulge: .0, flat: .62, y0: 0 }));
  const pos = g.attributes.position;
  for (let i = 0; i < pos.count; i++) {
    let x = pos.getX(i), y = pos.getY(i), z = pos.getZ(i);
    const hy = Math.min(1, Math.max(0, y / Hh));                 // 0 foot .. 1 top
    const fr = Math.max(0, z / R), side = Math.min(1, Math.abs(x) / R);
    const tap = 1 - P.taper * hy;
    const pk = P.pinch * Math.pow(hy, 1.7) * Math.pow(fr, 1.5) * (0.25 + 0.75 * side);
    x = x * tap * (1 - pk);
    const crease = Math.exp(-Math.pow(x / (R * .34), 2)) * Math.pow(hy, 2.2) * (0.72 + 0.28 * Math.cos((z / R) * 1.7));
    y = y + P.bandH * .55 - P.dent * crease;
    z = z * (0.975 + .05 * hy);
    pos.setXYZ(i, x, y, z);
  }
  g.computeVertexNormals();
  body.add(K.inked(g, K.crownMat(P, { arcR: [.72, .9], arcAng: [100, 165] }), 'fedora.crown', P));

  // a small ribbon knot on the viewer-left side of the band
  const knot = K.inked(new THREE.BoxGeometry(.05, .054, .02), K.crownMat(P, { lit: B.lit, dark: B.dark, arcOn: 0 }), 'fedora.knot', P, .012);
  knot.position.set(-R * .95, P.bandH * .5, .03); knot.rotation.y = -.42; body.add(knot);

  // snap brim: full ring around the crown; front edge dips, back edge flips up, sides roll up a little
  const r0 = R * .93, r1 = R + P.brimW, yBase = P.bandH * .42;
  const brim = (u, v) => {
    const a = v * Math.PI * 2, sn = Math.sin(a), cs = Math.cos(a);
    const r = r0 + (r1 - r0) * u;
    let y = yBase;
    y -= P.droopFront * Math.pow(u, 2.1) * Math.max(0, cs);
    y += P.flipBack * Math.pow(u, 1.8) * Math.max(0, -cs);
    y += P.rollSides * Math.pow(u, 2) * Math.abs(sn);
    y -= .016 * Math.pow(u, 5) * Math.max(0, cs);
    return [sn * r, y, cs * r];
  };
  body.add(K.inked(K.sheet(brim, P.brimT, 14, 144, true), K.brimMat(P, { lit: T.lit, dark: T.dark, under: K.tones(P.crown, { dark: .52 }).dark }), 'fedora.brim', P, .022));
  return root;
}
export default { build, update: K.update };
