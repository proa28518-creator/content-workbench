// Film's own set: eight places in one world, enhanced with Blender Forge GLB props.
// Copy this folder into the engine's projects/ dir; world.set: "own" calls buildSet(THREE, scene, opts, kit).
import { readGlb } from '../../world/look/glb.js';
import { DESCRIPTION, FORGE } from './world.js';

const ASSETS = new URL('./assets/', import.meta.url);
const D2R = Math.PI / 180;

export async function buildSet(THREE, scene, opts, kit) {
  const set = await kit(DESCRIPTION, opts);
  const group = set.group || new THREE.Group();
  if (!group.parent) scene.add(group);
  const casters = set.casters || [];
  for (const f of FORGE) {
    const glb = await readGlb(THREE, new URL(f.file, ASSETS).href);
    if (!glb) continue;
    for (const root of glb.roots) for (const p of root.prims) {
      const o = new THREE.Mesh(p.geometry, new THREE.MeshBasicMaterial({ color: f.color }));
      o.applyMatrix4(root.matrix);
      o.scale.multiplyScalar(f.scale);
      o.position.set(f.at[0], f.at[1], f.at[2]);
      // Optional static rotation (degrees) for assets whose native axis is not camera-facing.
      if (f.rx) o.rotation.x = f.rx * D2R;
      if (f.ry) o.rotation.y = f.ry * D2R;
      if (f.rz) o.rotation.z = f.rz * D2R;
      o.name = 'forge.' + f.file;
      group.add(o);
      casters.push(o);
    }
  }
  return { ...set, group, casters };
}
