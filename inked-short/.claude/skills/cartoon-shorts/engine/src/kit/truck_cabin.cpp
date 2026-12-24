// The pickup from inside: two armchairs in saddle leather, a rear bench, one long flat dash, a flat-topped wheel and a black glass panel with hardly anything on it.
#include "truck_parts.h"

namespace rk::truckkit {
struct Mats2 { Mat seat, seatDark, pleat, shell, dark, dash, dashLow, gloss, steel, thread, groove, piping, floor, belt, red, rim, glow, lining, pad, black; };
/** Seat cloth, 36 cm square, repeating: wide channels with a deep groove and a row of stitches on each side. */
static Tex channelTex(const std::string& col) {
  return tex(1024, 1024, [=](Canvas& c) {
    c.fillStyle(col); c.fillRect(0, 0, 1024, 1024);
    for (int k = 0; k <= 4; k++) { double x = k * 256; for (int e : {-1, 1}) { auto g = c.createLinearGradient(x, 0, x + e * 80, 0); g.addColorStop(0, "rgba(20,4,0,.60)"); g.addColorStop(1, "rgba(20,4,0,0)"); c.fillStyle(g); c.fillRect(e > 0 ? x : x - 80, 0, 80, 1024); } c.fillStyle("rgba(16,4,2,.95)"); c.fillRect(x - 4, 0, 8, 1024); c.fillStyle("rgba(255,214,170,.22)"); c.fillRect(x + 5, 0, 3, 1024);
      c.fillStyle("rgba(255,222,180,.42)"); for (int e : {-1, 1}) for (int i = 0; i < 28; i++) c.fillRect(x + e * 24 - 2, i * 1024 / 28. + 6, 4, 21); }
  }, true);
}
static Mats2 mats() {
  auto S = [](const std::string& c, Surf s) { s.pattern = Pat::None; s.local = true; return surf(c, s); }; Mats2 m; const char* saddle = "#7a4023"; auto leather = [&](const std::string& c, const std::string& sheen) { return S(c, {.rough = 0.72, .bump = 0.28, .bumpScale = 520, .sheen = sheen}); };
  m.seat = leather(saddle, "#5a4338"); m.seatDark = leather("#4d2817", "#4a3a3a"); m.pleat = surf("#ffffff", {.pattern = Pat::None, .rough = 0.8, .map = channelTex(saddle), .bump = 0.3, .bumpScale = 520, .sheen = "#5a4338", .local = true, .key = "saddle"}); m.shell = S("#1a1d27", {.rough = 0.6, .sheen = "#4a5470"}); m.dark = leather("#2e3443", "#454e66"); m.pad = leather("#2a2f3c", "#545e78");
  m.dash = S("#4b5563", {.rough = 0.8, .bump = 0.16, .bumpScale = 420, .sheen = "#59607a"}); m.dashLow = leather("#39414f", "#454e66"); m.gloss = S("#0a0b12", {.rough = 0.22, .sheen = "#2c3348", .env = 0.14}); m.steel = S("#a4acbe", {.rough = 0.35, .metal = 0.3, .env = 0.3}); m.thread = S("#e8b98a", {.rough = 0.95}); m.groove = S("#0a0709", {.rough = 0.95}); m.piping = S("#d98a50", {.rough = 0.72, .sheen = "#a08070"});
  m.floor = S("#17171f", {.rough = 0.95}); m.belt = S("#23222b", {.rough = 0.8, .sheen = "#3c435a"}); m.red = S("#ff3a1e", {.rough = 0.5, .emit = 0.5}); m.rim = S("#262b37", {.rough = 0.72, .bump = 0.2, .bumpScale = 520, .sheen = "#6a7390"}); m.glow = S("#ff8a3c", {.rough = 0.6, .emit = 0.9}); m.lining = S("#5d5563", {.rough = 0.95, .sheen = "#4a4450"}); m.black = S("#0d0d13", {.rough = 0.95}); return m;
}
static mat4 pose(vec3 p, vec3 r = {}) { return mat4::compose(p, euler(r.x, r.y, r.z), {1, 1, 1}); }
/** A Bag with a coordinate frame, so that a part can be built at its own origin and set down tilted. */
struct Bench {
  Bag& bag; mat4 at;
  void box(vec3 s, vec3 c, Mat m, double r = 0.02, vec3 rot = {}) { bag.add(roundBoxGeo(s.x, s.y, s.z, r, 4), m, at * pose(c, rot)); }
  void add(Geo g, Mat m, const mat4& p = {}) { bag.add(g, m, at * p); }
};
static Geo quilt(vec3 s, double r, int a, int b, double tile = 0.36) { auto g = roundBoxGeo(s.x, s.y, s.z, r, 3); for (auto& v : g->v) { v.uv[0] = (float)(v.p[a] / tile); v.uv[1] = (float)(v.p[b] / tile); } return g; }
/** Side profile (x, y) drawn out across the truck. */
static Geo across(const std::vector<vec2>& p, double z0, double z1, double bevel) { auto g = extrudeGeo(rk::Shape(p), {.depth = z1 - z0, .bevel = bevel}); g->translate(0, 0, z0); return g; }
/** Dashes of thread in a dark groove along a straight line from a to b. */
static void stitch(Bag& bag, vec3 a, vec3 b, vec3 up, const Mats2& m, double step = 0.020, double len = 0.0135, double w = 0.0030) { double L = length(b - a); int n = (int)(L / step); bag.add(ribbon({a, b}, {up, up}, w * 2.1, 0.0005), m.groove); auto g = geometry(); for (int i = 0; i < n; i++) { double c = (i + 0.5) / n, h = len / 2 / L; g->add(*ribbon({mix(a, b, c - h), mix(a, b, c + h)}, {up, up}, w, 0.0010)); } bag.add(g, m.thread); }

// ================================================================== seats
static void armchair(Bag& bag, const Mats2& m, double z) {
  Bench b{bag, pose({-0.13, 0.04 + LIFT, z})}; b.box({0.56, 0.13, 0.34}, {0.2, 0.45, 0}, m.seat, 0.045); b.add(quilt({0.50, 0.06, 0.29}, 0.024, 2, 0), m.pleat, pose({0.215, 0.498, 0})); b.box({0.60, 0.11, 0.50}, {0.18, 0.36, 0}, m.shell, 0.035); b.box({0.40, 0.20, 0.34}, {0.16, 0.24, 0}, m.black, 0.03); b.box({0.58, 0.012, 0.012}, {0.20, 0.33, 0.252}, m.glow, 0.004); b.box({0.58, 0.012, 0.012}, {0.20, 0.33, -0.252}, m.glow, 0.004);
  for (int s : {-1, 1}) b.add(loftGeo([&] { std::vector<std::vector<vec3>> R; for (double x : {-0.09, -0.04, 0.2, 0.42, 0.485}) { double k = x > 0.45 || x < -0.08 ? 0.72 : 1; R.push_back({{x, 0.40, s * 0.255}, {x, 0.40 + 0.12 * k, s * 0.262}, {x, 0.40 + 0.150 * k, s * 0.235}, {x, 0.40 + 0.145 * k, s * 0.195}, {x, 0.44, s * 0.155}}); } return R; }(), false, 35, s < 0), m.seat);  // folded side bolsters
  Bench k{bag, pose({-0.135, 0.49 + LIFT, z}, {0, 0, 0.2})}; k.box({0.11, 0.50, 0.34}, {0, 0.24, 0}, m.seat, 0.045); k.add(quilt({0.06, 0.42, 0.29}, 0.024, 2, 1), m.pleat, pose({0.047, 0.24, 0}));
  k.add(across({{-0.115, -0.04}, {-0.03, -0.05}, {-0.03, 0.47}, {-0.055, 0.535}, {-0.105, 0.50}, {-0.125, 0.2}}, -0.245, 0.245, 0.02), m.shell);  // hard back shell
  for (int s : {-1, 1}) { std::vector<std::vector<vec3>> R; for (vec2 q : {vec2{-0.02, 0.5}, vec2{0.03, 0.85}, vec2{0.14, 1}, vec2{0.30, 1}, vec2{0.42, 0.72}, vec2{0.49, 0.35}}) { double w = q.y; R.push_back({{-0.04, q.x, s * 0.245}, {0.045 * w, q.x, s * 0.250}, {0.098 * w, q.x, s * 0.225}, {0.092 * w, q.x, s * 0.190}, {0.035, q.x, s * 0.150}}); } auto g = loftGeo(R, false, 35); double o = 0; for (auto& v : g->v) o += v.n[2] * s + v.n[0]; if (o < 0) g->flip(); k.add(g, m.seat);
    std::vector<vec3> p; for (vec2 q : {vec2{-0.02, 0.5}, vec2{0.03, 0.85}, vec2{0.14, 1}, vec2{0.30, 1}, vec2{0.42, 0.72}, vec2{0.49, 0.35}}) p.push_back({0.099 * q.y, q.x, s * 0.226}); k.add(penTube(catmull(p, 8), taper(0.0032)), m.piping); }
  // headrest: one folded slab on a black neck, with a lit line round its foot
  k.box({0.05, 0.09, 0.13}, {-0.02, 0.51, 0}, m.black, 0.012); k.add(across({{-0.085, 0.515}, {0.005, 0.515}, {0.026, 0.560}, {0.014, 0.680}, {-0.020, 0.700}, {-0.080, 0.670}}, -0.140, 0.140, 0.018), m.seatDark); k.add(quilt({0.02, 0.115, 0.20}, 0.009, 1, 2, 0.5), m.seat, pose({0.017, 0.615, 0}, {0, 0, 0.09}));
  { std::vector<vec3> p; for (auto& q : rk::Shape::roundRect(-0.105, 0.555, 0.105, 0.672, 0.02, 6).p) p.push_back({0.0285 - (q.y - 0.555) * 0.09, q.y, q.x}); k.add(penTube(p, [](double) { return 0.0022; }, 8, true), m.piping); }
}
static void rear(Bag& bag, const Mats2& m) {
  const double x = -1.16; bag.add(quilt({0.46, 0.15, 1.42}, 0.045, 2, 0), m.pleat, pose({x, 0.76, 0})); bag.box({0.46, 0.22, 1.42}, {x, 0.60, 0}, m.shell, 0.02); bag.add(quilt({0.12, 0.46, 1.42}, 0.045, 2, 1), m.pleat, pose({x - 0.28, 1.00, 0}, {0, 0, 0.22})); for (double z : {-0.45, 0., 0.45}) bag.box({0.085, 0.13, 0.26}, {x - 0.34, 1.265, z}, m.seatDark, 0.03, {0, 0, 0.2}); bag.box({0.34, 0.03, 1.60}, {-1.70, 1.20, 0}, m.dashLow, 0.006); bag.box({0.03, 0.66, 1.62}, {-1.84, 0.88, 0}, m.black, 0.004);
  for (int s : {-1, 1}) { bag.box({0.03, 0.10, 0.024}, {-0.575, 1.47, s * 0.70}, m.black, 0.008); for (double d : {-0.016, 0., 0.016}) bag.add(tubeGeo({{-0.57 + d, 1.45, s * 0.69}, {-0.59 + d, 1.2, s * 0.73}, {-0.60 + d, 0.8, s * 0.74}}, 0.0085, 6), m.belt); }
}
// ================================================================== doors
/** Door panel and the padded ledge under the window. The driver's one travels with the door. */
static void doorInside(Bag& bag, const Mats2& m, int s, double x0, double x1, bool door) {
  auto ledge = [&](double y, double z) { return [=](double x) { return vec3{x, shoulder(x) + y, s * z}; }; }; std::vector<vec2> prof{{0.012, 0.845}, {0.034, 0.835}, {0.036, 0.770}, {0.022, 0.752}, {-0.050, 0.748}, {-0.075, 0.775}}; std::vector<std::vector<vec3>> R; for (double x : {x0, x1}) { std::vector<vec3> r; for (auto& q : prof) r.push_back(ledge(q.x, q.y)(x)); R.push_back(r); }
  auto g = loftGeo(R, false, 45); double up = 0; for (auto& v : g->v) up += v.n[1] - s * v.n[2]; if (up < 0) g->flip(); bag.add(g, m.pad); stitch(bag, ledge(0.0345, 0.800)(x0 + 0.01), ledge(0.0345, 0.800)(x1 - 0.01), {0, 1, 0}, m);
  double w = x1 - x0, c = (x0 + x1) / 2; auto slab = [&](const std::vector<vec2>& p, double a, double b, Mat mat, double bevel) { double z0 = s * a, z1 = s * b; auto e = across(p, std::min(z0, z1), std::max(z0, z1), bevel); if (mat == m.pleat) for (auto& v : e->v) { v.uv[0] = v.p[0] / 0.36f; v.uv[1] = v.p[1] / 0.36f; } bag.add(e, mat); };
  slab({{x0, 0.55}, {x1, 0.55}, {x1, shoulder(x1) - 0.03}, {x0, shoulder(x0) - 0.03}}, 0.79, 0.85, m.dark, 0.006); bag.box({w - 0.06, 0.010, 0.010}, {c, 0.600, s * 0.788}, m.glow, 0.003);
  if (w < 0.6) return; slab({{x0 + 0.06, 0.80}, {x1 - 0.06, 0.86}, {x1 - 0.12, shoulder(x1) - 0.075}, {x0 + 0.06, shoulder(x0) - 0.06}}, 0.775, 0.80, m.pleat, 0.006); slab({{x0 + 0.05, 0.735}, {x0 + 0.95, 0.76}, {x1 - 0.10, 0.84}, {x1 - 0.14, 0.855}, {x0 + 0.92, 0.795}, {x0 + 0.05, 0.785}}, 0.70, 0.80, m.seat, 0.012);  // armrest running out into a pull
  bag.box({0.22, 0.008, 0.045}, {x0 + 0.62, 0.792, s * 0.745}, m.gloss, 0.003); for (int k = 0; k < 2; k++) bag.box({0.05, 0.010, 0.026}, {x0 + 0.57 + k * 0.09, 0.797, s * 0.745}, m.steel, 0.003); (void)door;
}
// ================================================================== dash
static const vec3 PANEL_AT{0.600, 1.125, 0.02};
static void dash(Bag& bag, const Mats2& m) {
  bag.add(across({{0.72, 1.135}, {0.72, 1.170}, {0.76, 1.185}, {1.56, 1.265}, {1.62, 1.24}, {1.10, 1.02}, {0.80, 1.08}}, -0.735, 0.735, 0.008), m.dash); bag.add(across({{0.79, 0.86}, {0.76, 1.00}, {0.77, 1.12}, {1.15, 1.16}, {1.15, 0.56}, {0.92, 0.60}}, -0.735, 0.735, 0.012), m.dashLow);
  bag.box({0.016, 0.014, 1.46}, {0.722, 1.122, 0}, m.glow, 0.004); bag.box({0.012, 0.050, 1.46}, {0.765, 1.085, 0}, m.gloss, 0.004); for (int i = 0; i < 44; i++) bag.box({0.012, 0.034, 0.006}, {0.758, 1.085, -0.71 + i * 1.42 / 43}, m.dark, 0.002);  // one air vent from door to door
  stitch(bag, {0.80, 1.1905, -0.72}, {0.80, 1.1905, 0.72}, normalize({-0.1, 1, 0}), m, 0.024, 0.016); bag.box({0.012, 0.12, 0.52}, {0.768, 0.97, 0.46}, m.seat, 0.005); bag.box({0.012, 0.010, 0.52}, {0.762, 0.905, 0.46}, m.steel, 0.003);
}
static void console(Bag& bag, const Mats2& m) {
  bag.box({2.9, 0.03, 1.60}, {-0.36, 0.505, 0}, m.floor, 0.01); bag.box({0.03, 0.62, 1.58}, {1.16, 0.80, 0}, m.black, 0.01); for (double z : {-0.31, -0.45}) { Bench p{bag, pose({0.84, 0.64, z}, {0, 0, -0.5})}; p.box({0.02, z > -0.4 ? 0.17 : 0.10, z > -0.4 ? 0.06 : 0.10}, {}, m.steel, 0.008); }
  Bench c{bag, mat4::translate({-0.02, LIFT, 0})}; c.add(across({{-0.38, 0.28}, {0.66, 0.28}, {0.70, 0.52}, {0.52, 0.505}, {-0.10, 0.50}, {-0.13, 0.585}, {-0.40, 0.595}}, -0.115, 0.115, 0.014), m.dark); c.box({0.27, 0.05, 0.205}, {-0.265, 0.600, 0}, m.seat, 0.020); c.box({0.58, 0.010, 0.18}, {0.20, 0.508, 0}, m.pad, 0.004, {0, 0, 0.008}); for (int k = 0; k < 5; k++) c.box({0.008, 0.006, 0.13}, {0.28 + k * 0.032, 0.5145, 0}, m.groove, 0.002); for (int s : {-1, 1}) { c.box({0.96, 0.008, 0.006}, {0.14, 0.455, s * 0.1165}, m.glow, 0.002); c.box({0.60, 0.012, 0.010}, {0.20, 0.512, s * 0.096}, m.steel, 0.003); }
  for (double x : {0.02, 0.14}) { c.add(latheGeo({{0.0405, 0.004}, {0.0385, 0.006}, {0.0355, 0.002}, {0.001, 0.0006}}, 40), m.black, pose({x, 0.514, 0})); c.add(torusGeo(0.0405, 0.0028, 10, 48), m.steel, pose({x, 0.516, 0}, {PI / 2, 0, 0})); }
  Bench q{bag, pose({0.02, 0.62 + LIFT, -0.145}, {0, 0, -0.06})}; q.box({0.045, 0.075, 0.03}, {}, m.black, 0.008); q.box({0.034, 0.022, 0.034}, {0, 0.024, 0}, m.red, 0.004); q.box({0.012, 0.12, 0.012}, {0, -0.09, 0}, m.black, 0.005);
}
/** Middle line of the rim: a 20 cm circle cut flat at the top and bottom. The hands hold the corners of the flat top, which still lie on the circle. */
static vec3 rimAt(double t) { double a = t * 2 * PI, y = WHEEL_RIM * std::sin(a), x = WHEEL_RIM * std::cos(a); if (y > 0.160) y = 0.160 + 0.016 * std::tanh((y - 0.160) / 0.016); if (y < -0.125) y = -0.125 - 0.022 * std::tanh((-0.125 - y) / 0.022); return {x, y, 0}; }
static N steeringWheel(const Mats2& m) {
  Bag bag; Bench b{bag, {}}; auto side = [](double t) { vec3 d = normalize(rimAt(t + 0.002) - rimAt(t - 0.002)); return vec3{d.y, -d.x, 0}; }; auto thick = [](double t) { double a = 0; for (double c : {20., 160.}) a += std::exp(-std::pow((t * 360 - c) / 20, 2)); return 0.0205 + 0.004 * a; };
  auto rim = gridGeo(200, 24, [&](double u, double v) { double a = v * 2 * PI, r = thick(u); return rimAt(u) + side(u) * (std::cos(a) * r) + vec3{0, 0, std::sin(a) * r * 1.1}; }); double out = 0; for (auto& v : rim->v) { vec3 p{v.p[0], v.p[1], v.p[2]}; if (length(p) > 0.21) out += dot(p, vec3{v.n[0], v.n[1], 0}); } if (out < 0) rim->flip(); b.add(rim, m.rim);
  { std::vector<vec3> p; for (int i = 0; i <= 200; i++) { double u = i / 200., a = rad(40); p.push_back(rimAt(u) + side(u) * (std::cos(a) * thick(u) * 1.02) + vec3{0, 0, std::sin(a) * thick(u) * 1.12}); } b.add(penTube(p, [](double) { return 0.0016; }, 6), m.piping); }
  b.add(extrudeGeo(rk::Shape({{-0.190, 0.030}, {-0.075, 0.048}, {0.075, 0.048}, {0.190, 0.030}, {0.190, -0.012}, {0.080, -0.042}, {0.030, -0.066}, {-0.030, -0.066}, {-0.080, -0.042}, {-0.190, -0.012}}), {.depth = 0.030, .bevel = 0.008}), m.dark, pose({0, 0, -0.028})); b.add(extrudeGeo(rk::Shape({{-0.062, 0.036}, {0.062, 0.036}, {0.070, 0.0}, {0.030, -0.052}, {-0.030, -0.052}, {-0.070, 0.0}}), {.depth = 0.026, .bevel = 0.010}), m.pad, pose({0, 0, -0.008}));
  for (int s : {-1, 1}) { b.box({0.070, 0.020, 0.008}, {s * 0.125, 0.012, 0.003}, m.gloss, 0.003, {0, 0, s * -0.1}); b.box({0.008, 0.008, 0.004}, {s * 0.125, 0.012, 0.008}, m.glow, 0.0015); } b.box({0.050, 0.006, 0.003}, {0, 0.004, 0.0185}, m.steel, 0.0012);
  auto g = bag.node(); g->dynamic = true; g->name = "steering"; return g;
}
TruckCabin buildTruckCabin() {
  Mats2 m = mats(); TruckCabin t; Bag& b = t.fixed; for (double z : {-SEAT_Z, SEAT_Z}) armchair(b, m, z); rear(b, m); dash(b, m); console(b, m);
  doorInside(t.door, m, -1, DOOR0 + 0.012, DOOR1 - 0.012, true); doorInside(b, m, 1, DOOR0, DOOR1, false); for (int s : {-1, 1}) { doorInside(b, m, s, -1.80, DOOR0 - 0.012, false); doorInside(b, m, s, DOOR1 + 0.012, 1.50, false); }
  // driver's doorway: jambs, sill step with a tread plate and a line of light
  for (auto [x, e] : {std::pair{DOOR0, -1}, {DOOR1, 1}}) { auto g = extrudeGeo(rk::Shape({{0.74, 0.52}, {sideZ(x, 0.55) - 0.012, 0.52}, {FOLD_Z - 0.012, fold(x)}, {SHOULDER_Z - 0.006, shoulder(x) - 0.004}, {0.74, shoulder(x) - 0.004}}), {.depth = 0.02}); for (auto& v : g->v) { vec3 p{v.p[0], v.p[1], v.p[2]}, n{v.n[0], v.n[1], v.n[2]}; v.p[0] = (float)(x + e * p.z); v.p[2] = (float)-p.x; v.n[0] = (float)(e * n.z); v.n[2] = (float)-n.x; } if (e > 0) { for (size_t k = 0; k + 2 < g->i.size(); k += 3) std::swap(g->i[k + 1], g->i[k + 2]); } g->computeNormals(20); b.add(g, m.shell); } b.box({DOOR1 - DOOR0, 0.05, 0.27}, {(DOOR0 + DOOR1) / 2, 0.505, -0.835}, m.shell, 0.006); b.box({1.1, 0.006, 0.11}, {0.23, 0.533, -0.86}, m.steel, 0.002); b.box({1.2, 0.010, 0.010}, {0.23, 0.530, -0.93}, m.glow, 0.003);
  b.box({0.03, 0.055, 0.25}, {0.60, 1.565, 0}, m.gloss, 0.010, {0, 0.12, 0.12}); b.box({0.03, 0.06, 0.05}, {0.62, 1.61, 0}, m.black, 0.008);
  { double y = frontTop(0.40) - 0.026; b.box({0.010, 0.008, 1.02}, {0.404, y, 0}, m.glow, 0.003); }  // a line of light in the edge over the windscreen, for the camera that looks back from the dash
  // overhead: the middle beam between the two roof panes with a line of light, a seam and handles along the rails
  b.box({0.80, 0.022, 0.085}, {-0.19, 1.704, 0}, m.pad, 0.008); b.box({0.72, 0.008, 0.020}, {-0.19, 1.692, 0}, m.glow, 0.003); for (int s : {-1, 1}) { b.add(tubeGeo({{-0.42, 1.690, s * 0.575}, {-0.40, 1.665, s * 0.560}, {-0.18, 1.665, s * 0.560}, {-0.16, 1.692, s * 0.575}}, 0.008, 8), m.steel); b.box({0.012, 0.010, 0.50}, {0.205, 1.712, s * 0.28}, m.steel, 0.003); b.box({0.012, 0.010, 0.50}, {-0.585, 1.688, s * 0.28}, m.glow, 0.003); }
  quat q = quat::axis({0, 1, 0}, -PI / 2) * quat::axis({1, 0, 0}, -rad(18)); Bench c{b, mat4::compose(COLUMN, q, {1, 1, 1})}; c.add(cylinderGeo(0.030, 0.040, 0.30, 24), m.dark, pose({0, -0.004, -0.17}, {PI / 2, 0, 0})); for (int s : {-1, 1}) c.add(tubeGeo({{s * 0.05, 0, -0.08}, {s * 0.150, 0.012, -0.062}}, 0.0085, 10), m.gloss);
  t.steering = steeringWheel(m); t.steering->pos = COLUMN; t.steering->rot = q;
  // glass panel: standing free in front of the dash, turned a little toward the driver
  quat pq = quat::axis({0, 1, 0}, -PI / 2 - 0.22) * quat::axis({1, 0, 0}, -0.24); t.panel = mat4::compose(PANEL_AT, pq, {1, 1, 1}); Bench p{t.bezel, t.panel}; const double W = 0.27, H = 0.36; p.add(extrudeGeo(rk::Shape::roundRect(-W / 2 - 0.007, -H / 2 - 0.007, W / 2 + 0.007, H / 2 + 0.007, 0.020), {.depth = 0.014, .bevel = 0.003}), m.gloss, pose({0, 0, -0.0145})); { std::vector<vec3> e; for (auto& a : rk::Shape::roundRect(-W / 2 - 0.007, -H / 2 - 0.007, W / 2 + 0.007, H / 2 + 0.007, 0.020, 8).p) e.push_back({a.x, a.y, -0.007}); p.add(tubeGeo(e, 0.0032, 8, 1, true), m.steel); }
  p.box({0.10, 0.16, 0.10}, {0, -0.06, -0.06}, m.shell, 0.015); return t;
}

// ================================================================== the glass panel
static const char *HOT = "#ff6a1f", *HOTTER = "#ff2d14";
vec2 panelButton(int i) { return i == 0 ? vec2{290, 250} : i == 1 ? vec2{790, 250} : vec2{540, 880}; }
void drawPanel(Canvas& c, double t, int pressed, double charge, int armed) {
  charge = clamp(charge); auto bg = c.createLinearGradient(0, 0, 0, c.h); bg.addColorStop(0, "#10131c"); bg.addColorStop(0.5, "#07080d"); bg.addColorStop(1, "#0b0d14"); c.fillStyle(bg); c.fillRect(0, 0, c.w, c.h); c.textAlign("center"); c.textBaseline("middle");
  auto glow = [&](double x, double y, double r, const char* col, double a) { auto g = c.createRadialGradient(x, y, 0, x, y, r); g.addColorStop(0, rgba(col, a)); g.addColorStop(1, rgba(col, 0)); c.fillStyle(g); c.beginPath(); c.arc(x, y, r, 0, 7); c.fill(); };
  auto at = [&](vec2 p, double s, const std::function<void()>& fn) { c.save(); c.translate(p.x, p.y); c.scale(s, s); fn(); c.restore(); };
  struct Key { const char *name, *off, *on; }; const Key K[2] = {{"LIMITS", "ON", "OFF"}, {"BOOST", "OFF", "MAX"}};
  for (int i = 0; i < 2; i++) { bool hit = pressed == i, lit = hit || (armed >> i & 1); vec2 p = panelButton(i); if (lit) glow(p.x, p.y, hit ? 380 : 300, HOT, hit ? 0.55 : 0.22);
    at(p, hit ? 0.94 + 0.012 * std::sin(t * 30) : 1, [&] { c.beginPath(); c.roundRect(-200, -135, 400, 270, 54); c.fillStyle(hit ? "#ffb070" : lit ? "#4a1f0c" : "#161a26"); c.fill(); c.lineWidth(hit ? 12 : 7); c.strokeStyle(lit ? HOT : "#59637f"); c.stroke();
      c.font("BarlowCondensed-ExtraBold", 84); c.letterSpacing(5); c.fillStyle(hit ? "#2a0c02" : lit ? "#ffd0ac" : "#8d98b6"); c.fillText(K[i].name, 0, -50); c.letterSpacing(2); c.font("BarlowCondensed-ExtraBold", 128); c.fillStyle(hit ? "#2a0c02" : lit ? "#ffffff" : "#d5dcf0"); c.fillText(lit ? K[i].on : K[i].off, 0, 56); }); }
  // LAUNCH: a disc in a ring. The ring fills clockwise from the top, the disc heats up with it
  const vec2 p = panelButton(2); const bool held = pressed == 2; const bool ready = armed == 3 || held || charge > 0; const double beat = 0.5 + 0.5 * std::sin(t * (held ? 22 : 5)); glow(p.x, p.y, 540, held ? HOTTER : HOT, (ready ? 0.16 + 0.05 * beat : 0.05) + 0.42 * charge);
  at(p, held ? 0.955 + 0.010 * beat : 1, [&] {
    c.lineCap("butt"); c.lineWidth(46); c.strokeStyle("#232838"); c.beginPath(); c.arc(0, 0, 372, 0, 2 * PI); c.stroke(); c.lineWidth(4); c.strokeStyle("#3a425a"); for (int i = 0; i < 60; i++) { double a = i * PI / 30; c.beginPath(); c.moveTo(std::cos(a) * 408, std::sin(a) * 408); c.lineTo(std::cos(a) * (i % 5 ? 420 : 432), std::sin(a) * (i % 5 ? 420 : 432)); c.stroke(); }
    if (charge > 0) { const int n = std::max(1, (int)(charge * 120)); for (int i = 0; i < n; i++) { double a0 = -PI / 2 + 2 * PI * charge * i / n, a1 = -PI / 2 + 2 * PI * charge * (i + 1) / n + 0.006; c.lineWidth(46); c.strokeStyle(mixHex("#ffb347", HOTTER, i / 120.)); c.beginPath(); c.arc(0, 0, 372, a0, a1); c.stroke(); } double a = -PI / 2 + 2 * PI * charge; if (charge < 0.999) { double x = std::cos(a) * 372, y = std::sin(a) * 372; auto g = c.createRadialGradient(x, y, 0, x, y, 90); g.addColorStop(0, "rgba(255,240,215,.95)"); g.addColorStop(0.3, "rgba(255,190,110,.6)"); g.addColorStop(1, "rgba(255,120,40,0)"); c.fillStyle(g); c.beginPath(); c.arc(x, y, 90, 0, 7); c.fill(); } }
    auto d = c.createLinearGradient(0, -320, 0, 320); Rgba a = ready ? Rgba("#d8421a") : Rgba("#3a2024"), b = ready ? Rgba("#8a1c0c") : Rgba("#22161c"); double hot = held ? 0.35 + 0.45 * charge : 0; d.addColorStop(0, mixHex(a, "#ffb060", hot)); d.addColorStop(1, mixHex(b, "#ff5a1c", hot)); c.fillStyle(d); c.beginPath(); c.arc(0, 0, 318, 0, 7); c.fill(); c.lineWidth(7); c.strokeStyle(ready ? "#ffb58a" : "#6a4a50"); c.stroke();
    c.save(); c.beginPath(); c.arc(0, 0, 306, 0, 7); c.clip(); c.fillStyle(rgba("#ffffff", 0.10)); c.beginPath(); c.ellipse(0, -300, 360, 230, 0, 0, 7); c.fill(); c.restore();  // glass bulge
    c.font("ArchivoBlack-Regular", 124); c.letterSpacing(2); c.fillStyle("#ffffff"); c.fillText("LAUNCH", 0, 4); });
  auto g = c.createLinearGradient(0, 0, c.w, 0); g.addColorStop(0, "rgba(200,215,255,.075)"); g.addColorStop(1, "rgba(200,215,255,.015)"); c.fillStyle(g); c.beginPath(); c.moveTo(0, 0); c.lineTo(430, 0); c.lineTo(0, 900); c.fill(); c.beginPath(); c.moveTo(520, 0); c.lineTo(600, 0); c.lineTo(0, 1250); c.lineTo(0, 1085); c.fill();  // the sky in the glass
}
}  // namespace rk::truckkit
