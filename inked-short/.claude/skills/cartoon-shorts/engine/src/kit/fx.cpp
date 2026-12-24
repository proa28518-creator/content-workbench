#include "fx.h"

namespace rk {
/** Thin tapering rays, long ones up, down, left and right, short ones between, a hot core and a soft halo. */
static Tex starPaint(int rays, bool halo) {
  return tex(512, 512, [=](Canvas& c) {
    c.clear(); c.translate(256, 256);
    if (halo) { auto g = c.createRadialGradient(0, 0, 20, 0, 0, 215); for (int k = 0; k <= 8; k++) { double u = k / 8.0; g.addColorStop(u, rgba("#ffffff", 0.42 * (1 - u) * (1 - u) * (1 - u))); } c.fillStyle(g); c.beginPath(); c.arc(0, 0, 215, 0, 2 * PI); c.fill(); }
    c.globalAlpha(1); c.fillStyle("#ffffff");
    for (int k = 0; k < rays; k++) {
      double a = 2 * PI * k / rays, len = k % 2 ? 128 : 250, w = k % 2 ? 15 : 24;
      c.save(); c.rotate(a); c.beginPath(); c.moveTo(len, 0); c.quadraticCurveTo(w * 1.3, w * 0.28, 0, w); c.lineTo(0, -w); c.quadraticCurveTo(w * 1.3, -w * 0.28, len, 0); c.fill(); c.restore();
    }
    c.beginPath(); c.arc(0, 0, halo ? 46 : 26, 0, 2 * PI); c.fill();
  });
}
Star::Star(int rays, bool halo, const std::string& col) : node(group()) {
  mat = uniqueMat(col, {.pattern = Pat::None, .side = Side::Double, .map = starPaint(rays, halo), .opacity = 0, .blend = Blend::Alpha, .depthWrite = false, .unlit = true, .fog = false});
  mat->col = hex(col) * 6;   // far over white, so it survives the film curve and blooms
  auto m = mesh(planeGeo(1, 1), mat); m->cast = m->receive = false; m->order = 9; node->add(m); node->dynamic = true; node->visible = false;
}
void Star::show(double k, vec3 at, double size, const World& w, double turn) {
  k = clamp(k); node->visible = k > 0.01; if (!node->visible) return;
  mat->s.opacity = std::min(1.0, k * 1.6); node->scl = vec3{1, 1, 1} * (size * (0.45 + 0.55 * k));
  node->pos = at + normalize(w.cam.pos - at) * 0.05; node->rot = w.cam.rot * quat::axis({0, 0, 1}, turn);   // 5 cm toward the lens, so it does not cut into what it sits on
}
}  // namespace rk
