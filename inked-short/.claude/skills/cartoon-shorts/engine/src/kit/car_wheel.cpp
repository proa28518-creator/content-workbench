// One wheel: tyre with side wall rings and tread, polished rim, five pairs of spokes, drilled disc, red calliper.
#include "car_parts.h"

namespace rk::carkit {
static Geo alongZ(Geo g) { g->rotateX(PI / 2); return g; }  // a shape turned round y becomes one turned round z
/** One spoke: crowned, a little wider at the rim, dished toward the hub. d = -1 / +1 left or right of its pair. */
static Geo spoke(double s, double k, double h, int d) {
  std::vector<std::vector<vec3>> R;
  for (int j = 0; j <= 8; j++) { double u = j / 8., x = lerp(0.062 * k, s - 0.012, u), z = lerp(0.050, h * 0.80, std::pow(u, 0.7)), w = lerp(0.0135, 0.0165, u) * k, c = d * lerp(0.019, 0.034, u) * k; R.push_back({{x, c - w, z - 0.024}, {x, c - w, z - 0.004}, {x, c - w * 0.55, z + 0.001}, {x, c + w * 0.55, z + 0.001}, {x, c + w, z - 0.004}, {x, c + w, z - 0.024}}); }
  auto g = loftGeo(R, false, 50); double nz = 0; for (auto& v : g->v) nz += v.n[2]; if (nz < 0) g->flip(); return g;
}
static void wheelParts(double r, int detail, Bag& bag, Bag& still, Bag& spokes, Mat ownAlloy, Mat ownDark) {
  auto S = [](const std::string& c, Surf s) { s.pattern = Pat::None; s.local = true; return surf(c, s); };
  Mat tyre = S("#0f0f14", {.rough = 0.75, .sheen = "#1c1f2c"}), dark = S("#100e14", {.rough = 0.8}), alloy = S("#5d6172", {.rough = 0.25, .metal = 0.6, .env = 0.6}), rim = S("#8d93a8", {.rough = 0.2, .metal = 0.75, .env = 0.75}), disc = S("#6d7284", {.rough = 0.4, .env = 0.2}), red = S("#c01826", {.rough = 0.45, .env = 0.08}), arm = ownAlloy ? ownAlloy : alloy, hole = ownDark ? ownDark : dark;
  const double w = 0.215, h = w / 2, k = r / 0.355, s = r - 0.105 * k; const int seg = detail == 2 ? 64 : detail ? 28 : 14; auto lathe = [&](std::vector<vec2> p, int n) { return alongZ(latheGeo(p, n)); };
  if (detail == 2) {
    bag.add(lathe({{s, -h * 0.7}, {s + 0.012, -h * 0.98}, {r - 0.03, -h}, {r - 0.008, -h * 0.82}, {r, -h * 0.55}, {r, -h * 0.36}, {r - 0.007, -h * 0.34}, {r - 0.007, -h * 0.28}, {r, -h * 0.26}, {r, -0.006}, {r - 0.007, -0.004}, {r - 0.007, 0.004}, {r, 0.006}, {r, h * 0.26}, {r - 0.007, h * 0.28}, {r - 0.007, h * 0.34}, {r, h * 0.36}, {r, h * 0.55}, {r - 0.003, h * 0.7}, {r - 0.008, h * 0.82}, {r - 0.018, h * 0.94}, {r - 0.031, h}, {r - 0.034, h * 1.02}, {r - 0.038, h * 1.02}, {r - 0.041, h}, {s + 0.03, h}, {s + 0.026, h * 1.02}, {s + 0.021, h * 1.02}, {s + 0.017, h * 0.98}, {s, h * 0.72}}, seg), tyre);
    for (int i = 0; i < 44; i++) for (int e : {-1, 1}) spokes.add(boxGeo(0.012, 0.004, h * 0.30), hole, mat4::rotate(quat::axis({0, 0, 1}, 2 * PI * (i + (e > 0) * 0.5) / 44)) * mat4::translate({0, r - 0.0060, e * h * 0.68}) * mat4::rotate(quat::axis({0, 1, 0}, 0.3 * e)));  // shoulder blocks
  } else bag.add(lathe({{s, -h * 0.75}, {r - 0.028, -h}, {r, -h * 0.6}, {r, h * 0.6}, {r - 0.028, h}, {s, h * 0.75}}, seg), tyre);
  std::vector<vec2> barrel{{0.001, -0.055}, {s - 0.008, -0.055}, {s - 0.004, 0.03}, {s - 0.001, h * 0.74}}; auto in = lathe(barrel, seg); bag.add(in, dark); in->flip(); bag.add(in, dark);
  bag.add(lathe({{s + 0.013, h * 0.6}, {s + 0.013, h * 0.90}, {s + 0.007, h * 1.0}, {s - 0.003, h * 0.99}, {s - 0.010, h * 0.88}, {s - 0.019, h * 0.72}, {s - 0.021, h * 0.40}}, seg), rim);
  if (detail == 2 && &still != &bag) { std::vector<vec3> p, n; for (int i = 0; i <= 96; i++) { double a = 2 * PI * i / 96; p.push_back({std::cos(a) * (s + 0.0165), std::sin(a) * (s + 0.0165), h * 1.012}); n.push_back({0, 0, 1}); } still.add(penRibbon(p, n, [](double u) { return 0.0035 + 0.0085 * std::pow(0.5 - 0.5 * std::sin(2 * PI * u - 0.5), 1.5); }, 0.0012), dark); }  // drawn line round the rim: thin at the top, heavy underneath; it does not turn
  if (!detail) { bag.add(lathe({{s * 0.86, h * 0.56}, {0.001, h * 0.66}}, seg), alloy); return; }
  bag.add(lathe({{0.055 * k, -0.012}, {0.155 * k, -0.012}, {0.158 * k, 0}, {0.155 * k, 0.012}, {0.055 * k, 0.012}}, seg), disc);
  if (detail == 2) for (int i = 0; i < 40; i++) { double a = PI * i / 20, R = (i % 2 ? 0.138 : 0.112) * k; spokes.add(circleGeo(0.0045, 8), hole, mat4::translate({std::cos(a) * R, std::sin(a) * R, 0.0125})); }
  { rk::Shape c; for (int side = 0; side < 2; side++) for (int i = 0; i <= 10; i++) { double a = PI / 2 + lerp(0.45, 1.35, (side ? 10 - i : i) / 10.), R = (side ? 0.108 : 0.176) * k; c.p.push_back({std::cos(a) * R, std::sin(a) * R}); } still.add(extrudeGeo(c, {.depth = 0.034, .bevel = 0.007}), red, mat4::translate({0, 0, -0.004})); }
  for (int i = 0; i < 5; i++) for (int d : {-1, 1}) spokes.add(spoke(s, k, h, d), arm, mat4::rotate(quat::axis({0, 0, 1}, 2 * PI * i / 5 + PI / 2)));
  bag.add(lathe({{0.074 * k, 0.012}, {0.076 * k, 0.050}, {0.070 * k, 0.058}, {0.040 * k, 0.060}, {0.036 * k, 0.068}, {0.030 * k, 0.072}, {0.001, 0.073}}, detail == 2 ? 36 : 16), alloy); bag.add(lathe({{0.025 * k, 0.072}, {0.025 * k, 0.078}, {0.021 * k, 0.081}, {0.001, 0.082}}, 24), dark);
  if (detail == 2) for (int i = 0; i < 5; i++) { double a = 2 * PI * (i + 0.5) / 5 + PI / 2; spokes.add(alongZ(cylinderGeo(0.0062, 0.0062, 0.012, 6)), arm, mat4::translate({std::cos(a) * 0.055 * k, std::sin(a) * 0.055 * k, 0.058})); }  // wheel nuts
}
void buildWheel(double r, int detail, Bag& bag) { wheelParts(r, detail, bag, bag, bag, nullptr, nullptr); }
void buildWheel(double r, int detail, WheelBags& w, Mat alloy, Mat dark) { wheelParts(r, detail, w.turning, w.still, w.spokes, alloy, dark); }
Geo smearGeo(double r) {  // follows the front of the spokes, 2 mm above them. u = round the wheel, v = hub to rim
  const double h = 0.1075, k = r / 0.355, s = r - 0.105 * k; auto g = gridGeo(72, 10, [&](double u, double v) { double a = 2 * PI * u, R = lerp(0.068 * k, s - 0.010, v); return vec3{std::cos(a) * R, std::sin(a) * R, lerp(0.053, h * 0.80 + 0.003, std::pow(v, 0.7))}; });
  double z = 0; for (auto& v : g->v) z += v.n[2]; if (z < 0) g->flip(); return g;
}
Tex smearTex() {
  return tex(1024, 256, [](Canvas& c) {
    c.clear(); rng r(3); for (int y = 0; y < 256; y += 2) {  // top of the picture = rim. Dense at the hub, thinner outside, with fine rings
      double v = 1 - y / 255., share = lerp(0.80, 0.38, std::pow(v, 0.7)) + (r() - 0.5) * 0.10, tone = 104 + 22 * (r() - 0.5); c.fillStyle(Rgba((float)(tone / 255 * 0.93), (float)(tone / 255 * 0.96), (float)(tone / 255 * 1.10), (float)share)); c.fillRect(0, y, 1024, 2); }
    for (double at : {0.30, 0.80}) for (int side : {-1, 1}) { double x = at * 1024, w = 90; auto g = c.createLinearGradient(x, 0, x + side * w, 0); g.addColorStop(0, "rgba(190,204,240,.42)"); g.addColorStop(1, "rgba(190,204,240,0)"); c.fillStyle(g); c.fillRect(side > 0 ? x : x - w, 0, w, 256); }  // two still fans of light, like a spinning record
  });
}
}  // namespace rk::carkit
