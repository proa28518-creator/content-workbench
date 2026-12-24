// Small light effects that sit in the 3D world: a star of light, always facing the lens.
#pragma once
#include "../rk/scene.h"

namespace rk {
/** A star burst: camera flash (halo) or sun glint (no halo). Add `node` to the world, then every frame: star.show(k, place, size, w). */
struct Star {
  N node;
  Star(int rays = 8, bool halo = true, const std::string& col = "#ffffff");
  /** k = 0 off .. 1 full, at = place in the world, size = tip to tip in metres. Call it in a lateTick, when the camera is placed. */
  void show(double k, vec3 at, double size, const World& w, double turn = 0);
 private:
  Mat mat;
};
}  // namespace rk
