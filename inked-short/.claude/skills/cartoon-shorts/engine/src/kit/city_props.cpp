// Things that stand on the pavement: lamps, traffic lights, signs, furniture.
#include "city_parts.h"

namespace rk {
using namespace city;
const char* const COND = "BarlowCondensed-ExtraBold";  // narrow bold letters for signs

N streetLamp(vec3 at, double heading, double h) {
  Bag b; Mat m = metal("#a7adbd"), d = metal("#6d7288"); double arm = 1.9; b.add(d, boxGeo(0.4, 0.05, 0.4), {0, 0.025, 0}); for (int i = 0; i < 4; i++) b.add(d, cylinderGeo(0.025, 0.025, 0.05, 6), {(i & 1 ? 1 : -1) * 0.15, 0.07, (i & 2 ? 1 : -1) * 0.15}); b.add(m, latheGeo({{0.15, 0.05}, {0.15, 0.2}, {0.115, 0.32}, {0.1, 0.9}, {0.09, 0.92}}, 20)); b.add(m, stick({0, 0.9, 0}, {0, h, 0}, 0.09, 0.06, 18)); b.add(d, boxGeo(0.012, 0.36, 0.11), {0.098, 0.6, 0});
  b.add(m, tubeGeo({{0, h - 0.5, 0}, {0.05, h - 0.02, 0}, {arm * 0.45, h + 0.30, 0}, {arm, h + 0.36, 0}}, 0.036, 10)); b.add(m, stick({0, h, 0}, {0, h + 0.08, 0}, 0.065, 0.02, 12));
  Geo head = roundBoxGeo(0.74, 0.13, 0.28, 0.05, 3); b.add(d, head, {arm + 0.26, h + 0.35, 0}); b.add(surf("#f4efe2", {.pattern = Pat::None, .emit = 0.15}), boxGeo(0.5, 0.03, 0.18), {arm + 0.28, h + 0.275, 0}); return place(inked(b.node(), heading, 0.014, 0.003), at, heading);
}
N trafficLight(vec3 at, double heading, const std::string& state) {
  Bag b; Mat m = metal("#a7adbd"), dark = metal("#1c1b21"), gold = surf("#e0ac12", {.pattern = Pat::None, .rough = 0.5}); const double arm = 5.6, H = 5.6;
  b.add(m, latheGeo({{0.24, 0}, {0.24, 0.06}, {0.16, 0.14}, {0.13, 0.7}, {0.12, 0.72}}, 20)); b.add(m, stick({0, 0.7, 0}, {0, H + 0.5, 0}, 0.115, 0.09, 18)); b.add(m, sphereGeo(0.095, 14, 8), {0, H + 0.5, 0}); b.add(m, stick({0, H, 0}, {arm, H + 0.12, 0}, 0.085, 0.05, 14)); b.add(m, cylinderGeo(0.15, 0.15, 0.34, 18), {0, H, 0}); b.add(dark, roundBoxGeo(0.30, 0.78, 0.26, 0.03, 2), {0.17, 2.1, 0});
  const char* on[] = {"#ff2a18", "#ffb818", "#35f2a0"}; const char* off[] = {"#5a1c1a", "#5c4316", "#12473a"}; int lit = state == "red" ? 0 : state == "yellow" ? 1 : 2;
  auto head = [&](vec3 p) {
    b.add(gold, roundBoxGeo(0.56, 1.24, 0.03, 0.014, 2), p + vec3{0, 0, 0.06}); b.add(dark, roundBoxGeo(0.44, 1.12, 0.24, 0.03, 2), p + vec3{0, 0, 0.02});
    for (int i = 0; i < 3; i++) {
      vec3 q = p + vec3{0, 0.35 - i * 0.35, 0.142}; Geo l = sphereGeo(0.125, 20, 10, 0, 2 * PI, 0, 1.2); l->rotateX(PI / 2).scale(1, 1, 0.45); b.add(i == lit ? surf(on[i], {.pattern = Pat::None, .emit = 2.2}) : surf(off[i], {.pattern = Pat::None, .rough = 0.4}), l, q + vec3{0, 0, -0.03});
      Geo v = cylinderGeo(0.14, 0.14, 0.2, 24, true, 0, 4.4); v->rotateY(-2.2 + PI).rotateX(PI / 2); b.add(surf("#1c1b21", {.pattern = Pat::None, .side = Side::Double, .key = "visor"}), v, q + vec3{0, 0, 0.09});
    }
  };
  head({arm - 0.5, H - 0.62, 0}); b.add(dark, stick({arm - 0.5, H, 0}, {arm - 0.5, H + 0.12, 0}, 0.03, 0.03, 8)); head({0, 3.2, 0.2}); return place(inked(b.node(), heading, 0.014, 0.003), at, heading);
}
N speedSign(vec3 at, double heading, int limit) {
  static std::map<int, Tex> T; Tex& t = T[limit];
  if (!t) t = tex(480, 600, [&](Canvas& c) { Paint k("#1c1b22"); c.fillStyle("#8a8f9e"); c.fillRect(0, 0, 480, 600); c.fillStyle("#faf8f4"); c.beginPath(); c.roundRect(2, 2, 476, 596, 40); c.fill(); c.strokeStyle(k); c.lineWidth(10); c.beginPath(); c.roundRect(18, 18, 444, 564, 30); c.stroke(); word(c, "SPEED", 240, 150, 128, 330, k, COND); word(c, "LIMIT", 240, 262, 128, 300, k, COND); word(c, std::to_string(limit), 240, 530, 330, 380, k, COND); });
  Bag b; b.add(metal("#6a6f7e"), boxGeo(0.055, 2.75, 0.035), {0, 1.375, 0}); b.add(metal("#8a8f9e"), boxGeo(0.62, 0.775, 0.014), {0, 2.32, 0.028}); N g = inked(b.node(), heading); g->add(mesh(planeGeo(0.62, 0.775), picture(t), {0, 2.32, 0.0365})); return place(g, at, heading);
}

// ------------------------------------------------------------------ furniture
N hydrant(vec3 at, double turn, const std::string& col) {
  Bag b; Mat m = surf(col, {.pattern = Pat::None, .rough = 0.5, .env = 0.05}), cap = surf("#d9d6cc", {.pattern = Pat::None, .rough = 0.5}); b.add(m, latheGeo({{0.19, 0}, {0.19, 0.05}, {0.13, 0.07}, {0.12, 0.12}, {0.115, 0.5}, {0.15, 0.53}, {0.15, 0.58}, {0.125, 0.6}, {0.115, 0.67}, {0.07, 0.735}, {0.0, 0.75}}, 28)); b.add(cap, cylinderGeo(0.035, 0.04, 0.07, 6), {0, 0.775, 0});
  for (int k : {-1, 1}) { b.add(m, stick({0, 0.44, 0}, {k * 0.18, 0.44, 0}, 0.06, 0.06, 16)); b.add(cap, stick({k * 0.17, 0.44, 0}, {k * 0.215, 0.44, 0}, 0.07, 0.062, 8)); }
  b.add(m, stick({0, 0.4, 0}, {0, 0.4, 0.17}, 0.08, 0.08, 18)); b.add(cap, stick({0, 0.4, 0.16}, {0, 0.4, 0.215}, 0.092, 0.085, 8)); for (int i = 0; i < 8; i++) { double a = i * PI / 4; b.add(cap, cylinderGeo(0.014, 0.014, 0.03, 6), {std::cos(a) * 0.16, 0.062, std::sin(a) * 0.16}); }
  Geometry& pen = b[inkOf(hex(col), 0.10, Side::Front)]; for (int i = 0; i < 7; i++) { double a = i * 2 * PI / 7 + 0.3; auto on = [&](double r, double y) { return vec3{std::cos(a) * r, y, std::sin(a) * r}; }; brush(pen, {on(0.121, 0.615), on(0.115, 0.67), on(0.072, 0.733)}, normalize(vec3{std::cos(a), 0.6, std::sin(a)}), 0.011, 0.003); if (i % 2) brush(pen, {on(0.119, 0.16), on(0.118, 0.27), on(0.117, 0.36)}, {std::cos(a), 0, std::sin(a)}, 0.009, 0.002); }  // ribs of the dome, a few strokes on the barrel
  return place(inked(b.node(), turn), at, turn);
}
N litterBin(vec3 at, double turn) {
  Bag b; Mat m = metal("#26342e"), in = flat("#121116"); auto onRing = [](double a, double r, double y) { return vec3{std::cos(a) * r, y, std::sin(a) * r}; };
  for (int i = 0; i < 24; i++) { double a = i * 2 * PI / 24; b.add(m, tubeGeo({onRing(a, 0.21, 0.07), onRing(a, 0.235, 0.45), onRing(a, 0.27, 0.80)}, 0.011, 5, 3)); } b.add(in, cylinderGeo(0.235, 0.19, 0.7, 20), {0, 0.42, 0});
  for (auto [y, r] : {std::pair{0.07, 0.215}, {0.45, 0.24}, {0.80, 0.275}}) { Geo t = torusGeo(r, 0.017, 6, 28); t->rotateX(PI / 2).translate(0, y, 0); b.add(m, t); }
  b.add(m, latheGeo({{0.14, 0.845}, {0.28, 0.845}, {0.28, 0.86}, {0.23, 0.93}, {0.12, 1.01}, {0.0, 1.03}}, 28)); for (int i = 0; i < 3; i++) b.add(m, stick(onRing(i * 2.1, 0.25, 0.8), onRing(i * 2.1, 0.25, 0.88), 0.012, 0.012, 6)); b.add(m, cylinderGeo(0.09, 0.12, 0.07, 16), {0, 0.035, 0}); return place(inked(b.node(), turn, 0.010), at, turn);
}
N bench(vec3 at, double turn) {
  Bag b; Mat wood = surf("#a4683a", {.pattern = Pat::None, .rough = 0.8}), iron = metal("#24252c"); double w = 1.7; N g = group();
  for (int i = 0; i < 5; i++) g->add(box({w, 0.032, 0.075}, {0, 0.45, -0.16 + i * 0.092}, wood, {.r = 0.008})); for (int i = 0; i < 3; i++) g->add(box({w, 0.085, 0.028}, {0, 0.60 + i * 0.115, -0.25 - i * 0.028}, wood, {.r = 0.008, .rot = {-0.22, 0, 0}}));
  for (double x : {-w / 2 + 0.18, w / 2 - 0.18}) { b.add(iron, tubeGeo({{x, 0, 0.22}, {x, 0.25, 0.17}, {x, 0.42, 0.22}, {x, 0.43, 0.0}, {x, 0.44, -0.2}, {x, 0.62, -0.27}, {x, 0.88, -0.34}}, 0.018, 8)); b.add(iron, tubeGeo({{x, 0, -0.3}, {x, 0.25, -0.2}, {x, 0.44, -0.18}}, 0.018, 8)); b.add(iron, tubeGeo({{x, 0.43, 0.2}, {x, 0.62, 0.2}, {x, 0.67, 0.08}, {x, 0.66, -0.26}}, 0.016, 8)); }
  Geometry& pen = b[inkOf(hex("#a4683a"), 0.14, Side::Front)]; rng r(7); for (int i = 0; i < 5; i++) for (int k = 0; k < 2; k++) { double z = -0.16 + i * 0.092 + (r() - 0.5) * 0.03, x = -0.6 + k * 0.7 + r() * 0.3, l = 0.18 + r() * 0.25; brush(pen, {{x, 0.466, z}, {x + l * 0.5, 0.466, z + 0.006}, {x + l, 0.466, z}}, {0, 1, 0}, 0.006); }  // grain of the wood
  g->add(b.node()); return place(inked(g, turn, 0.013), at, turn);
}
N parkingMeter(vec3 at, double turn) {
  static Tex face = tex(128, 128, [](Canvas& c) { c.fillStyle("#20222e"); c.fillRect(0, 0, 128, 128); c.fillStyle("#cfe0e8"); c.beginPath(); c.moveTo(12, 84); c.quadraticCurveTo(16, 18, 64, 14); c.quadraticCurveTo(112, 18, 116, 84); c.fill(); c.fillStyle("#d2402f"); c.fillRect(24, 62, 80, 14); c.strokeStyle("#20222e"); c.lineWidth(5); c.beginPath(); c.moveTo(64, 80); c.lineTo(84, 34); c.stroke(); c.fillStyle("#e9b72b"); c.fillRect(38, 98, 52, 12); });
  Bag b; Mat m = metal("#4a5068"), p = metal("#8a90a2"); b.add(p, latheGeo({{0.09, 0}, {0.09, 0.03}, {0.045, 0.06}, {0.032, 0.1}, {0.032, 1.1}}, 16)); b.add(m, latheGeo({{0.035, 1.06}, {0.055, 1.10}, {0.06, 1.12}}, 16)); Geo body = extrudeGeo(Shape::roundRect(-0.095, 0, 0.095, 0.34, 0.085, 8), {.depth = 0.13, .bevel = 0.02}); body->translate(0, 1.1, -0.065); b.add(m, body);
  N g = inked(b.node(), turn, 0.013); g->add(mesh(planeGeo(0.135, 0.15), picture(face), {0, 1.335, 0.0665})); return place(g, at, turn);
}
N letterBox(vec3 at, double turn, const std::string& col) {
  Bag b; Mat m = surf(col, {.pattern = Pat::None, .rough = 0.5, .env = 0.06}), d = surf(toHex(hex(col) * 0.45), {.pattern = Pat::None}); Shape s; s.moveTo(-0.25, 0).lineTo(0.25, 0).lineTo(0.25, 0.72); s.arc(0, 0.72, 0.25, 0, PI, false, 20); Geo g = extrudeGeo(s, {.depth = 0.56, .bevel = 0.015}); g->translate(0, 0.17, -0.28).rotateY(PI / 2); b.add(m, g);
  static Tex env = tex(256, 160, [](Canvas& c) { c.fillStyle("#f4f1ea"); c.fillRect(0, 0, 256, 160); c.strokeStyle("#1c2a5a"); c.lineWidth(12); c.strokeRect(20, 20, 216, 120); c.beginPath(); c.moveTo(22, 24); c.lineTo(128, 92); c.lineTo(234, 24); c.stroke(); });
  slabInto(b[d], {-0.2, 0.86, 0.225}, {0.2, 0.96, 0.262}); slabInto(b[m], {-0.21, 0.93, 0.24}, {0.21, 0.965, 0.30}); for (double x : {-0.235, 0.235}) for (double z : {-0.2, 0.2}) slabInto(b[d], {x - 0.03, 0, z - 0.03}, {x + 0.03, 0.2, z + 0.03}); N o = inked(b.node(), turn); o->add(mesh(planeGeo(0.26, 0.16), picture(env), {0, 0.62, 0.2525})); return place(o, at, turn);
}
N newsBox(vec3 at, double turn, const std::string& col) {
  static Tex page = tex(256, 256, [](Canvas& c) { c.fillStyle("#ece8dc"); c.fillRect(0, 0, 256, 256); word(c, "THE DAILY HONK", 128, 48, 44, 230, "#1c1b22", COND); c.fillStyle("#1c1b22"); c.fillRect(14, 60, 228, 4); c.fillStyle("#7d8aa0"); c.fillRect(14, 74, 130, 100); for (int i = 0; i < 9; i++) { c.fillStyle("rgba(28,27,34,.6)"); c.fillRect(154, 76 + i * 12, 88, 5); } for (int i = 0; i < 5; i++) c.fillRect(14, 186 + i * 13, 228, 5); });
  Mat m = surf(col, {.pattern = Pat::None, .rough = 0.5, .env = 0.05}), d = metal("#24252c"); N g = group({slab({-0.24, 0.32, -0.2}, {0.24, 1.08, 0.2}, m, {.r = 0.03}), slab({-0.2, 0.66, 0.195}, {0.2, 1.0, 0.212}, d), slab({-0.05, 0.02, -0.05}, {0.05, 0.34, 0.05}, d), slab({-0.18, 0, -0.16}, {0.18, 0.03, 0.16}, d), slab({-0.12, 0.60, 0.2}, {0.12, 0.63, 0.235}, d), slab({0.14, 1.08, -0.06}, {0.22, 1.17, 0.06}, d)}); inked(g, turn); g->add(mesh(planeGeo(0.36, 0.3), picture(page), {0, 0.83, 0.2135})); return place(g, at, turn);
}
N menuBoard(vec3 at, double turn, const std::string& a, const std::string& b2) {
  Tex t = tex(320, 512, [&](Canvas& c) { c.fillStyle("#2a2f2c"); c.fillRect(0, 0, 320, 512); c.strokeStyle("rgba(240,238,228,.5)"); c.lineWidth(4); c.strokeRect(18, 18, 284, 476); word(c, a, 160, 150, 120, 250, "#f5d25a", COND); word(c, b2, 160, 225, 62, 250, "#f4f1e8", COND); c.strokeStyle("#f4f1e8"); c.lineWidth(9); c.lineCap("round"); c.beginPath(); c.moveTo(90, 330); c.lineTo(230, 330); c.quadraticCurveTo(222, 425, 160, 428); c.quadraticCurveTo(98, 425, 90, 330); c.stroke(); for (double x : {130.0, 160.0, 190.0}) { c.beginPath(); c.moveTo(x, 308); c.quadraticCurveTo(x - 14, 290, x, 270); c.stroke(); } });
  Mat wood = flat("#a4683a"); N g = group(); for (int k : {-1, 1}) { N p = group({box({0.62, 1.0, 0.035}, {0, 0.5, 0}, wood, {.r = 0.01}), mesh(planeGeo(0.5, 0.84), picture(t), {0, 0.53, 0.0185})}); p->pos = {0, 0, k * 0.24}; p->rot = quat::axis({0, 1, 0}, k > 0 ? 0 : PI) * quat::axis({1, 0, 0}, -0.22); g->add(p); } return place(g, at, turn);
}
N bollard(vec3 at) { Bag b; b.add(metal("#2a2a33"), latheGeo({{0.11, 0}, {0.11, 0.05}, {0.085, 0.09}, {0.08, 0.74}, {0.1, 0.76}, {0.1, 0.8}, {0.075, 0.83}, {0.05, 0.9}, {0, 0.92}}, 20)); b.add(surf("#e8e6de", {.pattern = Pat::None}), cylinderGeo(0.0825, 0.0825, 0.08, 20), {0, 0.62, 0}); return place(inked(b.node(), 0), at); }
}  // namespace rk
