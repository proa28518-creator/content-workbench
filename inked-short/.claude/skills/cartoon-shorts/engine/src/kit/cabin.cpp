// The car from inside: seats, dash with glowing dials, steering wheel, centre stack, doors, console, visors.
// Cold blue-black leather with small light accents; one dashed seam on the door top and one on the wheel, all other seams are quiet.
#include "car_parts.h"

namespace rk::carkit {
struct Trim { std::string seat, seat2, pad, dark, thread, lining, sheen, accent, seam = "#2b2a3a"; };
static Trim trimOf(const std::string& n) {
  static const std::map<std::string, Trim> T{
    {"charcoal", {"#161b28", "#1d2230", "#11141d", "#0d1018", "#565525", "#4e4b50", "#3c435a", "#35425e"}},
    {"navy", {"#2a2524", "#5a4334", "#6a4c38", "#24201e", "#efe4cf", "#8a7362", "#121830", "#34508e"}},
    {"grey", {"#c9c6bb", "#a9a79f", "#3f414a", "#222228", "#ffffff", "#c9b8a4", "#1c2440", "#34508e"}},
    {"brown", {"#a08a58", "#84704a", "#6a5a3e", "#2a2520", "#f6ead0", "#c4b080", "#16235c", "#34508e"}}};
  auto it = T.find(n); return it == T.end() ? T.at("charcoal") : it->second;
}
struct CabinMats { Mat seat, seat2, pleat, pad, dark, black, gloss, thread, seam, groove, chrome, steel, lining, floor, accent, belt, red, vent, wheel, hide, hideBox, lit, slat, rim, dash, dashLow, rimLeather; };
static Tex hideTex(const std::string& col), pleatTex(const std::string& col), sheenTex();
static CabinMats cabinMats(const Trim& T) {
  auto S = [](const std::string& c, Surf s) { s.local = true; return surf(c, s); }; CabinMats m;
  auto P = [&](const std::string& c, Surf s) { s.pattern = Pat::None; return S(c, s); };
  auto leather = [&](const std::string& c, double bump = 0.34) { return S(c, {.pattern = Pat::None, .rough = 0.72, .bump = bump, .bumpScale = 520, .sheen = T.sheen}); };
  m.seat = leather(T.seat); m.seat2 = leather(T.seat2); m.pad = leather(T.pad); m.dark = leather(T.dark); m.pleat = surf("#ffffff", {.pattern = Pat::None, .rough = 0.8, .map = pleatTex(T.seat), .bump = 0.35, .bumpScale = 520, .sheen = T.sheen, .local = true, .key = "pleat" + T.seat}); m.rim = P("#1c2236", {.rough = 0.72, .sheen = "#6c7699"});
  m.hide = surf("#ffffff", {.pattern = Pat::None, .rough = 0.72, .map = hideTex(T.pad), .bump = 0.36, .bumpScale = 520, .sheen = "#555d7a", .local = true, .key = "hide" + T.pad});
  m.dash = S("#36444c", {.pattern = Pat::None, .rough = 0.72, .bump = 0.20, .bumpScale = 520, .sheen = "#59607a"}); m.dashLow = leather("#1c212b");  // the one pale part of the cabin: sun and sky fall straight onto it through the windscreen
  m.black = P("#0d0e13", {.rough = 0.5, .sheen = T.sheen}); m.gloss = P("#0a0c15", {.rough = 0.25, .env = 0.12}); m.thread = P(T.thread, {.rough = 0.95}); m.seam = P(T.seam, {.rough = 0.95}); m.groove = P("#07080e", {.rough = 0.95});
  m.wheel = S("#1b2028", {.pattern = Pat::None, .rough = 0.72, .bump = 0.24, .bumpScale = 520, .sheen = "#59617c"}); m.rimLeather = S("#293341", {.pattern = Pat::None, .rough = 0.72, .emit = 0.26, .emitCol = "#8c95a6", .map = sheenTex(), .bump = 0.24, .bumpScale = 520, .sheen = "#59617c", .key = "sheen"}); m.chrome = P("#c9cee0", {.rough = 0.22, .metal = 0.5, .env = 0.6}); m.steel = P("#6a6862", {.rough = 0.35, .env = 0.07}); m.lining = P(T.lining, {.rough = 0.95, .sheen = "#4a4450"}); m.floor = P("#15141b", {.rough = 0.95}); m.accent = P(T.accent, {.rough = 0.4, .emit = 0.15}); m.belt = P("#23222b", {.rough = 0.8, .sheen = T.sheen}); m.red = P("#ff2a22", {.rough = 0.5, .emit = 0.5}); m.vent = P("#1b2238", {.rough = 0.45, .env = 0.08}); m.hideBox = m.seat2; m.slat = P("#3a4058", {.rough = 0.45, .env = 0.1}); m.lit = P("#58d8f0", {.rough = 0.9, .emit = 0.9}); return m;
}
/** Grained leather for the door top, 40 cm square, repeating: short ripples along the roll, spread evenly, each a dark line with a lit lip. The finest grain is bump in the material. */
static Tex hideTex(const std::string& col) {
  return tex(1024, 1024, [=](Canvas& c) {
    c.fillStyle(col); c.fillRect(0, 0, 1024, 1024); rng r(5); c.lineCap("round");
    const int nx = 22, ny = 46; for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) {  // one ripple per cell keeps the spread even
      if (r() < 0.22) continue; double x = (i + 0.5 * (j & 1) + 0.2 + 0.6 * r()) * 1024 / nx, y = (j + 0.2 + 0.6 * r()) * 1024 / ny, L = 9 + 17 * r(), b = (r() - 0.5) * 7, t = (r() - 0.5) * 5, w = 1.3 + 0.9 * r();
      auto line = [&](double dy, double wide, const char* ink) { c.strokeStyle(ink); c.lineWidth(wide); for (double ox : {-1024., 0.}) { c.beginPath(); c.moveTo(x + ox - L, y + dy - t); c.quadraticCurveTo(x + ox, y + dy + b, x + ox + L, y + dy + t); c.stroke(); } };
      line(2.0, w, "rgba(130,145,195,.20)"); line(0, w, "rgba(0,0,4,.55)"); }
  }, true);
}
/** Seat cloth, 36 cm square, repeating: four channels with a groove, a row of stitches on each side of it and pinpoint holes. */
static Tex pleatTex(const std::string& col) {
  return tex(1024, 1024, [=](Canvas& c) {
    c.fillStyle(col); c.fillRect(0, 0, 1024, 1024);
    for (int k = 0; k <= 4; k++) { double x = k * 256; for (int e : {-1, 1}) { auto g = c.createLinearGradient(x, 0, x + e * 60, 0); g.addColorStop(0, "rgba(0,0,4,.55)"); g.addColorStop(1, "rgba(0,0,4,0)"); c.fillStyle(g); c.fillRect(e > 0 ? x : x - 60, 0, 60, 1024); } c.fillStyle("rgba(0,0,3,.95)"); c.fillRect(x - 3.5, 0, 7, 1024); c.fillStyle("rgba(110,126,180,.30)"); c.fillRect(x + 4, 0, 2.5, 1024);
      c.fillStyle("rgba(120,135,182,.62)"); for (int e : {-1, 1}) for (int i = 0; i < 32; i++) c.fillRect(x + e * 20 - 1.7, i * 32 + 6, 3.4, 19); }
    for (int i = 0; i < 24; i++) for (int j = 0; j < 24; j++) { double x = (i + 0.5) * 1024 / 24 + (j & 1 ? 9 : -9), y = (j + 0.5) * 1024 / 24, m = std::fmod(x, 256); if (m < 38 || m > 218) continue; c.fillStyle("rgba(0,0,3,.8)"); c.beginPath(); c.arc(x, y, 3.4, 0, 7); c.fill(); c.fillStyle("rgba(120,135,182,.32)"); c.beginPath(); c.arc(x, y + 2.6, 2.0, 0, 7); c.fill(); }
  }, true);
}
/** The broad soft sheen on the steering wheel, painted by the way the leather faces, and faintly glowing so that it stays in the shade of the roof too: left = turned away from the light, right = facing it. */
static Tex sheenTex() {
  return tex(256, 8, [](Canvas& c) { for (int x = 0; x < 256; x++) { double d = (x + 0.5) / 128 - 1, v = 0.30 + 0.70 * smoothstep(0.20, 1.0, d); c.fillStyle(Rgba((float)v, (float)v, (float)v, 1.f)); c.fillRect(x, 0, 1, 8); } });
}
/** Look-up into sheenTex for every point of a part. light = where the sheen comes from, in the part's own axes. */
static Geo sheened(Geo g, vec3 light) { light = normalize(light); for (auto& v : g->v) { v.uv[0] = (float)clamp(0.5 + 0.5 * dot(vec3{v.n[0], v.n[1], v.n[2]}, light), 0.01, 0.99); v.uv[1] = 0.5f; } return g; }
/** Screens glow by themselves and are not touched by the light outside. */
static Mat screen(Tex t, const std::string& key) { return surf("#ffffff", {.pattern = Pat::None, .map = t, .unlit = true, .key = key}); }

// ================================================================== painted things
static const char* CYAN = "#35d6e6";
static Tex dials(int speed) {
  return tex(1680, 560, [=](Canvas& c) {
    auto bg = c.createLinearGradient(0, 0, 0, 560); bg.addColorStop(0, "#0a1418"); bg.addColorStop(1, "#0b1a22"); c.fillStyle(bg); c.fillRect(0, 0, 1680, 560); c.textAlign("center"); c.textBaseline("middle");
    auto T = [&](const std::string& s, double x, double y, double z, const char* col = "#f4f6f8") { c.font("BarlowCondensed-ExtraBold", z); c.fillStyle(col); c.fillText(s, x, y); };
    auto dial = [&](double cx, double max, double val, double step, int minor, const std::string& big, const char* sub) {
      const double cy = 300, R = 226; auto a = [&](double v) { return rad(135 + 270 * v / max); }; c.fillStyle("#0d0f12"); c.beginPath(); c.arc(cx, cy, R, 0, 2 * PI); c.fill(); c.lineCap("butt"); c.lineWidth(15); c.strokeStyle("#3b474e"); c.beginPath(); c.arc(cx, cy, R, a(0), a(max)); c.stroke(); c.lineWidth(19); c.strokeStyle(CYAN); c.beginPath(); c.arc(cx, cy, R, a(0), a(val)); c.stroke();
      for (int i = 0; i <= (int)std::lround(max / step) * minor; i++) { double v = i * step / minor, r0 = R - (i % minor ? 36 : 50), r1 = R - 18, x = std::cos(a(v)), y = std::sin(a(v)); c.strokeStyle("#f4f6f8"); c.lineWidth(i % minor ? 2.6 : 6); c.beginPath(); c.moveTo(cx + x * r0, cy + y * r0); c.lineTo(cx + x * r1, cy + y * r1); c.stroke(); if (i % minor == 0) T(std::to_string((int)std::lround(v)), cx + x * (R - 80), cy + y * (R - 80), 42); }
      c.strokeStyle("#ff4a2e"); c.lineWidth(7); c.beginPath(); c.moveTo(cx + std::cos(a(val)) * 118, cy + std::sin(a(val)) * 118); c.lineTo(cx + std::cos(a(val)) * (R - 8), cy + std::sin(a(val)) * (R - 8)); c.stroke(); T(big, cx, cy, 158, "#ffffff"); T(sub, cx, cy + 118, 32, "#cfd6da"); };
    dial(330, 140, speed, 20, 4, std::to_string(speed), "MPH"); dial(1350, 8, 2.4, 1, 2, "D", "RPM x1000"); T("11:24 AM     74°F", 840, 112, 42);
    c.lineWidth(6); c.strokeStyle(CYAN); c.lineCap("round"); for (int s : {-1, 1}) { c.beginPath(); c.moveTo(840 + s * 28, 152); c.lineTo(840 + s * 92, 368); c.stroke(); } c.fillStyle("#f2c53a"); c.beginPath(); c.roundRect(804, 206, 72, 146, 24); c.fill(); c.fillStyle("#1c2a38"); c.beginPath(); c.roundRect(815, 240, 50, 28, 7); c.fill(); c.beginPath(); c.roundRect(815, 312, 50, 20, 7); c.fill();
    T("RANGE  286 mi", 840, 406, 42); c.lineWidth(13); c.strokeStyle("#3b474e"); c.beginPath(); c.moveTo(706, 462); c.lineTo(974, 462); c.stroke(); c.strokeStyle(CYAN); c.beginPath(); c.moveTo(706, 462); c.lineTo(890, 462); c.stroke(); T("E", 676, 462, 34); T("F", 1004, 462, 34); T("ODO 21,640 mi     TRIP 8.4 mi", 840, 518, 32);
  });
}
static Tex mapTex() {
  return tex(900, 660, [](Canvas& c) {
    auto q = c.createLinearGradient(0, 0, 900, 0); q.addColorStop(0, "#24416a"); q.addColorStop(1, "#16294a"); c.fillStyle(q); c.fillRect(0, 0, 900, 660); c.strokeStyle("rgba(110,160,215,.34)"); c.lineWidth(4); for (int i = 0; i < 16; i++) { c.beginPath(); c.moveTo(i * 66 - 90, 120); c.lineTo(i * 66 - 20, 560); c.stroke(); } for (int i = 0; i < 8; i++) { c.beginPath(); c.moveTo(0, 130 + i * 58); c.lineTo(900, 110 + i * 62); c.stroke(); }
    c.fillStyle("rgba(60,150,150,.45)"); c.beginPath(); c.roundRect(560, 420, 170, 120, 20); c.fill(); c.lineCap("round"); c.lineJoin("round"); c.strokeStyle("#49c8f2"); c.lineWidth(15); c.beginPath(); c.moveTo(330, 560); c.lineTo(312, 400); c.lineTo(520, 372); c.lineTo(500, 220); c.lineTo(900, 180); c.stroke(); c.fillStyle("#fff"); c.beginPath(); c.moveTo(330, 480); c.lineTo(362, 562); c.lineTo(330, 544); c.lineTo(298, 562); c.fill();
    c.fillStyle("rgba(8,16,30,.75)"); c.fillRect(0, 0, 900, 112); c.fillRect(0, 574, 900, 86); c.fillStyle("#fff"); c.textBaseline("middle"); c.font("BarlowCondensed-ExtraBold", 54); c.fillText("0.4 mi", 130, 40); c.font("ArchivoNarrow-Bold", 34); c.fillText("Right onto Quay Street", 130, 84); c.strokeStyle("#4fc4ff"); c.lineWidth(12); c.beginPath(); c.moveTo(46, 90); c.lineTo(46, 50); c.lineTo(94, 50); c.moveTo(76, 28); c.lineTo(98, 50); c.lineTo(76, 72); c.stroke(); c.fillStyle("#cfe4ff"); c.font("BarlowCondensed-ExtraBold", 42); c.fillText("11:41      17 min      5.8 mi", 36, 618);
  });
}
static Tex climateTex() {
  return tex(760, 150, [](Canvas& c) {
    c.fillStyle("#1b1e2a"); c.fillRect(0, 0, 760, 150); c.lineWidth(6); c.lineJoin("round"); c.lineCap("round"); auto tri = [&](double x, const char* col) { c.strokeStyle(col); c.beginPath(); c.moveTo(x, 98); c.lineTo(x + 21, 56); c.lineTo(x + 42, 98); c.closePath(); c.stroke(); }; tri(60, "#f4f6f8"); tri(160, "#ff5a4a");
    c.fillStyle("#5cc8ff"); c.font("BarlowCondensed-ExtraBold", 90); c.textBaseline("middle"); c.fillText("68°", 262, 80); c.fillText("70°", 412, 80); c.strokeStyle("#f4f6f8"); c.beginPath(); c.arc(612, 76, 26, 0, 7); c.moveTo(598, 90); c.lineTo(626, 62); c.stroke(); c.strokeRect(678, 46, 38, 62);
  });
}
/** Horizontal quilting for the rear seat and the dash: four bands with a quiet seam and tiny holes. */
static Tex bandTex(const std::string& col, const std::string& thread) {
  return tex(512, 512, [=](Canvas& c) {
    c.fillStyle(col); c.fillRect(0, 0, 512, 512); for (int b = 0; b < 4; b++) { double y = b * 128; auto g = c.createLinearGradient(0, y, 0, y + 128); g.addColorStop(0, "rgba(255,255,255,.14)"); g.addColorStop(0.3, "rgba(255,255,255,0)"); g.addColorStop(1, "rgba(0,0,0,.2)"); c.fillStyle(g); c.fillRect(0, y, 512, 128); c.fillStyle("rgba(6,6,14,.8)"); c.fillRect(0, y, 512, 5);
      c.fillStyle(thread); c.fillRect(0, y + 14, 512, 4); c.fillStyle("rgba(6,6,14,.72)"); for (int r = 0; r < 4; r++) for (int i = 0; i < 24; i++) { c.beginPath(); c.arc(i * 21.33 + 6 + (r % 2) * 10.6, y + 39 + r * 20, 3.6, 0, 7); c.fill(); } }
  }, true);
}
static Tex keyTex(int side) {  // buttons on the steering wheel
  return tex(512, 300, [=](Canvas& c) {
    c.fillStyle("#15151c"); c.fillRect(0, 0, 512, 300); c.lineCap("round"); c.lineJoin("round");
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) {
      double x = 60 + i * 200, y = 18 + j * 140, X = x + 90, Y = y + 61; c.fillStyle("#0e1016"); c.strokeStyle("rgba(80,96,150,.8)"); c.lineWidth(4); c.beginPath(); c.roundRect(x, y, 180, 122, 16); c.fill(); c.stroke(); c.strokeStyle("#f2f2ee"); c.lineWidth(8); c.beginPath();
      switch ((side > 0) * 4 + i * 2 + j) {
        case 0: c.arc(X, Y + 10, 34, PI, 2 * PI); c.moveTo(X, Y + 10); c.lineTo(X + 18, Y - 12); break; case 1: c.moveTo(X - 24, Y); c.lineTo(X + 24, Y); break; case 2: c.moveTo(X - 24, Y); c.lineTo(X + 24, Y); c.moveTo(X, Y - 24); c.lineTo(X, Y + 24); break;
        case 3: c.moveTo(X - 26, Y + 26); c.lineTo(X - 10, Y - 26); c.moveTo(X + 26, Y + 26); c.lineTo(X + 10, Y - 26); break; case 4: c.moveTo(X - 12, Y - 24); c.lineTo(X + 18, Y); c.lineTo(X - 12, Y + 24); c.closePath(); break; case 5: c.arc(X, Y - 12, 15, 0, 7); c.moveTo(X - 28, Y + 30); c.quadraticCurveTo(X, Y - 6, X + 28, Y + 30); break;
        default: for (int k = -1; k <= 1; k++) { c.moveTo(X - 26, Y + k * 18); c.lineTo(X + 26, Y + k * 18); }
      } c.stroke(); }
  });
}

// ================================================================== small tools
static mat4 pose(vec3 p, vec3 r = {}) { return mat4::compose(p, euler(r.x, r.y, r.z), {1, 1, 1}); }
/** A Bag with a coordinate frame, so that a part can be built at its own origin and set down tilted. */
struct Bench {
  Bag& bag; mat4 at;
  void box(vec3 s, vec3 c, Mat m, double r = 0.02, vec3 rot = {}) { bag.add(roundBoxGeo(s.x, s.y, s.z, r, 4), m, at * pose(c, rot)); }
  void add(Geo g, Mat m, const mat4& p = {}) { bag.add(g, m, at * p); }
};
/** Dashed thread along a line of points, lying on the surface in a dark groove. up = where the surface faces; step, len = rhythm along the line, w = width across it. Dashes follow bends, so their edges stay smooth. */
static void seam(Bag& bag, const mat4& at, const std::vector<vec3>& pts, const std::function<vec3(vec3)>& up, Mat thread, Mat groove, double step, double len, double w, double grooveW) {
  std::vector<double> D{0}; for (size_t i = 1; i < pts.size(); i++) D.push_back(D.back() + length(pts[i] - pts[i - 1]));
  auto on = [&](double d) { size_t i = std::upper_bound(D.begin(), D.end(), d) - D.begin(); i = std::min(std::max<size_t>(i, 1), pts.size() - 1); return mix(pts[i - 1], pts[i], clamp((d - D[i - 1]) / std::max(1e-9, D[i] - D[i - 1]))); };
  auto strip = [&](double a, double b, double width, double off, int n) { std::vector<vec3> p, N; for (int i = 0; i <= n; i++) { p.push_back(on(lerp(a, b, i / (double)n))); N.push_back(normalize(up(p.back()))); } return ribbon(p, N, width, off); };
  if (groove) bag.add(strip(0, D.back(), grooveW, 0.0004, std::max(2, (int)(D.back() / 0.008))), groove, at);
  int n = (int)(D.back() / step); double s = D.back() / n; auto g = geometry(); for (int i = 0; i < n; i++) g->add(*strip((i + 0.5) * s - len / 2, (i + 0.5) * s + len / 2, w, 0.0009, 2)); bag.add(g, thread, at);
}
/** Box whose picture runs in metres over it: u along axis a, v along axis b. */
static Geo quilt(vec3 s, double r, int a, int b, double tile = 0.3) { auto g = roundBoxGeo(s.x, s.y, s.z, r, 3); for (auto& v : g->v) { v.uv[0] = (float)(v.p[a] / tile); v.uv[1] = (float)(v.p[b] / tile); } return g; }
/** Side profile (x, y) drawn out across the car. */
static Geo across(const std::vector<vec2>& p, double z0, double z1, double bevel) { auto g = extrudeGeo(rk::Shape(p), {.depth = z1 - z0, .bevel = bevel}); g->translate(0, 0, z0); return g; }

// ================================================================== parts
static void seat(Bag& bag, const CabinMats& m, double z) {  // deep side rolls, perforated middle, headrest on two posts, dark shell
  Bench b{bag, pose({-0.13, 0.04, z})}; b.box({0.56, 0.14, 0.33}, {0.2, 0.45, 0}, m.seat, 0.05); for (int s : {-1, 1}) b.box({0.58, 0.17, 0.115}, {0.2, 0.462, s * 0.2}, m.seat, 0.05); b.box({0.1, 0.14, 0.36}, {0.445, 0.445, 0}, m.seat, 0.05); b.box({0.54, 0.09, 0.47}, {0.19, 0.36, 0}, m.black, 0.04); b.box({0.36, 0.05, 0.4}, {0.18, 0.305, 0}, m.black); b.add(quilt({0.51, 0.06, 0.285}, 0.024, 2, 0, 0.36), m.pleat, pose({0.215, 0.498, 0}));
  for (int s : {-1, 1}) { b.box({0.62, 0.03, 0.05}, {0.22, 0.24, s * 0.17}, m.black, 0.008); b.box({0.46, 0.006, 0.026}, {0.28, 0.258, s * 0.17}, m.accent, 0.002); }
  Bench k{bag, pose({-0.11, 0.49, z}, {0, 0, 0.2})}; k.box({0.12, 0.46, 0.32}, {0, 0.23, 0}, m.seat, 0.05); k.box({0.085, 0.5, 0.46}, {-0.055, 0.24, 0}, m.black, 0.04); k.add(quilt({0.06, 0.4, 0.285}, 0.024, 2, 1, 0.36), m.pleat, pose({0.047, 0.24, 0}));
  for (int s : {-1, 1}) {  // one long roll each side: full at the ribs, slimmer toward the shoulder
    k.add(gridGeo(28, 20, [&](double u, double v) { double a = u * 2 * PI, t = v * 2 - 1, e = std::pow(std::max(0., 1 - std::pow(std::fabs(t), 4)), 0.25), w = lerp(1.0, 0.72, smoothstep(0.35, 1, v)); return vec3{0.018 + std::cos(a) * 0.082 * e * w + 0.012 * (1 - v), 0.24 + t * 0.235, s * (0.190 - 0.012 * v) + s * std::sin(a) * 0.052 * e}; }, s > 0), m.seat); k.add(cylinderGeo(0.006, 0.006, 0.12, 12), m.chrome, pose({0, 0.49, s * 0.055})); }
  k.box({0.105, 0.155, 0.27}, {0, 0.575, 0}, m.seat2, 0.045); 
  // piping: a fine line that catches the sky, full in the middle and gone at the ends
  for (int s : {-1, 1}) { std::vector<vec3> p; for (int i = 0; i <= 30; i++) { double v = lerp(0.03, 0.985, i / 30.), t = v * 2 - 1, e = std::pow(std::max(0., 1 - std::pow(std::fabs(t), 4)), 0.25), w = lerp(1.0, 0.72, smoothstep(0.35, 1, v)), a = 0.85; p.push_back({0.018 + std::cos(a) * 0.084 * e * w + 0.012 * (1 - v), 0.24 + t * 0.237, s * (0.190 - 0.012 * v) + s * std::sin(a) * 0.0535 * e}); } k.add(penTube(p, taper(0.0021)), m.rim); }
  { std::vector<vec3> p; for (auto& q : rk::Shape::roundRect(-0.118, 0.514, 0.118, 0.636, 0.034, 8).p) p.push_back({0.0445, q.y, q.x}); k.add(penTube(p, [](double u) { return 0.0004 + 0.0015 * std::pow(0.5 - 0.5 * std::cos(2 * PI * (u - 0.12)), 2); }, 8, true), m.rim); }
  for (int s : {-1, 1}) b.add(penTube({{-0.04, 0.5445, s * 0.170}, {0.05, 0.5475, s * 0.172}, {0.15, 0.5485, s * 0.172}, {0.25, 0.5485, s * 0.172}, {0.35, 0.5475, s * 0.172}, {0.45, 0.541, s * 0.170}}, taper(0.0020)), m.rim);
}
static void rearBench(Bag& bag, const CabinMats& m, Mat band, const BodyShape& B) {
  double x = B.bp0 - 0.42; Bench b{bag, pose({x, 0.05, 0})}; b.box({0.5, 0.17, 1.38}, {0, 0.44, 0}, m.seat2, 0.05);
  Bench k{bag, pose({x - 0.28, 0.50, 0}, {0, 0, 0.30})}; k.add(quilt({0.14, 0.52, 1.38}, 0.05, 2, 1), band, pose({0, 0.25, 0})); for (double z : {-0.42, 0., 0.42}) k.box({0.1, 0.12, 0.25}, {-0.01, 0.55, z}, m.seat2, 0.04);
}
/** Inside edge of the window at x: half width (x of the result) and height (y). The door top follows it, so the gap to the rubber stays even. */
static vec2 windowEdge(const BodyShape& B, double x) { return {B.hw0 * (1 - 0.03 * std::pow(std::fabs((x - B.bp0) / 1.6), 2.2)) - 0.025, B.topAt(x) + 0.002}; }
/** Door top: a wide padded roll of grained leather with one dashed seam. */
static void doorTop(Bag& bag, const CabinMats& m, const BodyShape& B, int s, double x0, double x1) {
  static const std::vector<vec3> P = catmull({{0, -0.030, 0}, {0.002, -0.006, 0}, {0.014, 0.010, 0}, {0.042, 0.017, 0}, {0.072, 0.012, 0}, {0.095, -0.004, 0}, {0.107, -0.028, 0}, {0.109, -0.058, 0}, {0.095, -0.084, 0}}, 5);  // x = metres in from the window, y = above the belt line
  auto on = [&](double x, double k) { double f = clamp(k) * (P.size() - 1); size_t i = std::min(P.size() - 2, (size_t)f); vec3 q = mix(P[i], P[i + 1], f - i); vec2 e = windowEdge(B, x); double end = 0.010 * std::pow(clamp(1 - std::min(x - x0, x1 - x) / 0.02), 2); return vec3{x, e.y + q.y - end, s * (e.x - q.x)}; };
  auto g = gridGeo(60, (int)P.size() - 1, [&](double u, double v) { return on(lerp(x0, x1, u), v); }); double up = 0; for (auto& v : g->v) { up += v.n[1]; v.uv[0] = (float)(v.p[0] / 0.4); v.uv[1] *= 0.55f; } if (up < 0) g->flip(); bag.add(g, m.hide);
  const double K = 0.36; std::vector<vec3> line; for (int i = 0; i <= 80; i++) line.push_back(on(lerp(x0 + 0.004, x1 - 0.004, i / 80.), K));  // the seam runs just inside the crest
  vec3 mid = on(0.2, K), n = normalize(cross(on(0.21, K) - mid, on(0.2, K + 0.02) - mid)); if (n.y < 0) n = -n; seam(bag, {}, line, [=](vec3) { return n; }, m.thread, m.groove, 0.0170, 0.0115, 0.0026, 0.0050);
}
static void doors(Bag& bag, const CabinMats& m, const BodyShape& B) {
  for (int s : {-1, 1}) for (int part = 0; part < 2; part++) {  // 0 the door, 1 the panel beside the rear seat
    double x0 = part ? B.xr0 + 0.42 : B.bp0 + 0.004, x1 = part ? B.bp0 - 0.004 : B.doorF - 0.02, w = x1 - x0, c = (x0 + x1) / 2; if (w < 0.2) continue; doorTop(bag, m, B, s, x0, x1);
    const double top = B.topAt(c) - 0.062, z = s * 0.708; Bench b{bag, {}}; auto slab = [&](const std::vector<vec2>& p, double thick, Mat mat, double bevel) { double a = z, d = z - s * thick; auto g = across(p, std::min(a, d), std::max(a, d), bevel); if (mat == m.pleat) for (auto& v : g->v) { v.uv[0] = v.p[0] / 0.36f; v.uv[1] = v.p[1] / 0.36f; } bag.add(g, mat); };  // a flat outline standing `thick` proud of the panel
    b.box({w, top - 0.26, 0.05}, {c, (top + 0.26) / 2, z + s * 0.024}, m.dark, 0.012);
    auto rounded = [](std::vector<vec2> p, int n) { std::vector<vec3> q; for (auto& a : p) q.push_back({a.x, a.y, 0}); std::vector<vec2> o; for (auto& a : catmull(q, n, true)) o.push_back({a.x, a.y}); return o; };
    if (part) { slab(rk::Shape::roundRect(x0 + 0.05, 0.62, x1 - 0.05, top - 0.02, 0.03).p, 0.014, m.pleat, 0.006); continue; }
    slab(rounded({{-0.50, 0.70}, {-0.49, top - 0.03}, {-0.2, top - 0.018}, {0.2, top - 0.018}, {0.50, top - 0.02}, {0.70, top - 0.035}, {0.72, 0.80}, {0.60, 0.765}, {0.42, 0.725}, {0.25, 0.695}, {-0.1, 0.682}, {-0.42, 0.682}}, 5), 0.013, m.pleat, 0.006);  // perforated insert, swept up toward the front
    slab(rounded({{-0.44, 0.60}, {-0.445, 0.655}, {-0.38, 0.668}, {0.0, 0.668}, {0.24, 0.676}, {0.42, 0.705}, {0.58, 0.748}, {0.72, 0.785}, {0.745, 0.768}, {0.66, 0.725}, {0.50, 0.665}, {0.34, 0.618}, {0.1, 0.594}, {-0.3, 0.588}}, 5), 0.066, m.seat2, 0.016);  // armrest that runs out into a pull handle
    { std::vector<vec3> p; for (vec2 q : {vec2{-0.44, 0.574}, vec2{-0.1, 0.572}, vec2{0.12, 0.578}, vec2{0.36, 0.602}, vec2{0.52, 0.648}, vec2{0.70, 0.722}}) p.push_back({q.x, q.y, z - s * 0.006}); bag.add(tubeGeo(p, 0.0042, 8), m.accent); }  // light line under it
    // window switches on the armrest, release handle in its bezel, speaker, pocket
    b.box({0.23, 0.010, 0.046}, {0.05, 0.670, z - s * 0.036}, m.gloss, 0.004); for (int k = 0; k < (s < 0 ? 4 : 2); k++) { double x = 0.125 - k * 0.046; b.box({0.034, 0.012, 0.026}, {x, 0.677, z - s * 0.036}, m.black, 0.004); b.box({0.006, 0.004, 0.022}, {x + 0.012, 0.684, z - s * 0.036}, m.steel, 0.0015); }
    slab(rk::Shape::roundRect(0.44, 0.775, 0.635, 0.845, 0.03).p, 0.020, m.gloss, 0.006); b.box({0.135, 0.020, 0.014}, {0.53, 0.812, z - s * 0.030}, m.chrome, 0.006); b.box({0.022, 0.034, 0.016}, {0.605, 0.812, z - s * 0.024}, m.steel, 0.006);
    b.add(cylinderGeo(0.078, 0.078, 0.012, 40), m.black, pose({0.66, 0.46, z - s * 0.004}, {PI / 2, 0, 0})); b.add(torusGeo(0.078, 0.004, 8, 48), m.steel, pose({0.66, 0.46, z - s * 0.010})); for (int k = 1; k < 5; k++) b.add(torusGeo(0.015 * k, 0.0016, 6, 40), m.vent, pose({0.66, 0.46, z - s * 0.0105}));
    b.box({0.78, 0.11, 0.05}, {0.05, 0.36, z - s * 0.02}, m.black, 0.02);
  }
  for (int s : {-1, 1}) { double x = lerp(B.bp0, B.bp1, 0.62) + 0.01; bag.box({0.03, 0.09, 0.022}, {x, 1.215, s * 0.655}, m.black, 0.008); for (double d : {-0.016, 0., 0.016}) bag.add(tubeGeo({{x + d, 1.20, s * 0.645}, {x - 0.02 + d, 0.95, s * 0.655}, {x - 0.05 + d, 0.5, s * 0.665}}, 0.0085, 6), m.belt); }  // belt runner on the post, strap going down
}
static void dash(Bag& bag, const CabinMats& m, Mat band) {
  Bench b{bag, mat4::translate({-0.10, 0.012, 0})};
  b.add(across({{0.76, 0.885}, {1.16, 0.84}, {1.16, 0.925}, {0.81, 0.945}, {0.765, 0.938}, {0.75, 0.915}}, -0.745, 0.745, 0.010), m.dash); b.add(across({{1.16, 0.5}, {1.16, 0.86}, {0.795, 0.89}, {0.78, 0.86}, {0.785, 0.72}, {0.82, 0.64}, {0.88, 0.52}}, -0.735, 0.735, 0.012), m.dashLow);
  b.add(quilt({0.012, 0.13, 0.52}, 0.004, 2, 1), band, pose({0.776, 0.80, 0.47})); b.box({0.02, 0.10, 0.40}, {0.80, 0.62, 0.47}, m.black, 0.008); b.box({0.024, 0.012, 0.12}, {0.786, 0.655, 0.47}, m.steel, 0.004); b.box({0.010, 0.012, 0.50}, {0.772, 0.875, 0.47}, m.accent, 0.003);
  // the top of the dash, seen through the windscreen: defroster slots and one long seam
  for (int s : {-1, 1}) for (int i = 0; i < 9; i++) b.box({0.030, 0.004, 0.040}, {1.045, 0.9325, s * (0.10 + i * 0.062)}, m.groove, 0.0015, {0, 0, -0.057});
  b.add(penTube({{0.885, 0.9425, -0.05}, {0.885, 0.9425, 0.15}, {0.885, 0.9425, 0.35}, {0.885, 0.9425, 0.55}, {0.885, 0.9425, 0.735}}, taper(0.0022, 0.5)), m.groove);
  // raised housing over the dials
  const double zc = -0.385, hw = 0.26; b.add(across({{0.70, 1.02}, {0.88, 0.975}, {0.88, 0.99}, {0.83, 1.022}, {0.74, 1.044}, {0.70, 1.036}}, zc - hw - 0.02, zc + hw + 0.02, 0.012), m.dashLow); for (int s : {-1, 1}) b.box({0.17, 0.25, 0.028}, {0.80, 0.90, zc + s * (hw + 0.004)}, m.black, 0.01); b.box({0.2, 0.05, hw * 2}, {0.84, 0.775, zc}, m.dark, 0.02);
  b.add(planeGeo(hw * 2, 0.19), screen(dials(38), "dials"), mat4::compose({0.742, 0.912, zc}, quat::axis({0, 1, 0}, -PI / 2) * quat::axis({1, 0, 0}, -0.12), {1, 1, 1}));
  for (int s : {-1, 1}) { mat4 q = pose({0.745, 0.935, s * 0.70}, {0, 0, PI / 2}); b.add(torusGeo(0.040, 0.005, 10, 36), m.black, pose({0.735, 0.935, s * 0.70}, {0, PI / 2, 0})); b.add(cylinderGeo(0.037, 0.037, 0.03, 32), m.vent, q); b.add(cylinderGeo(0.027, 0.027, 0.036, 28), m.black, q); b.add(cylinderGeo(0.012, 0.012, 0.042, 20), m.vent, q); }
  // centre stack: vents, temperature row, buttons, and the map tablet standing on top
  Bench k{bag, pose({0.50, 0.772, 0.06}, {0, 0, -0.1})}; k.box({0.05, 0.36, 0.34}, {0, -0.02, 0}, m.pad, 0.012); for (int s : {-1, 1}) { k.box({0.012, 0.075, 0.13}, {-0.024, 0.085, s * 0.078}, m.black, 0.006); for (int i = 0; i < 4; i++) k.box({0.026, 0.004, 0.118}, {-0.03, 0.06 + i * 0.0175, s * 0.078}, m.slat, 0.0015, {0, 0, 0.35}); k.box({0.03, 0.05, 0.01}, {-0.034, 0.085, s * 0.078 + 0.02}, m.black, 0.003); }
  k.add(planeGeo(0.31, 0.062), screen(climateTex(), "climate"), pose({-0.0262, -0.035, 0}, {0, -PI / 2, 0})); for (int i = 0; i < 5; i++) k.box({0.012, 0.018, 0.046}, {-0.026, -0.105, -0.11 + i * 0.055}, m.black, 0.004);
  Bench t{bag, pose({0.535, 1.035, 0.13}, {0, -0.10, -0.16})}; /* turned toward the driver */ t.box({0.018, 0.21, 0.29}, {0, 0, 0}, m.black, 0.008); t.add(planeGeo(0.274, 0.194), screen(mapTex(), "map"), pose({-0.0096, 0, 0}, {0, -PI / 2, 0})); t.box({0.05, 0.09, 0.1}, {0.03, -0.08, 0}, m.black);
}
static void floorAndConsole(Bag& bag, const CabinMats& m) {
  bag.box({2.7, 0.03, 1.56}, {-0.45, 0.262, 0}, m.floor, 0.01); bag.box({0.03, 0.62, 1.5}, {1.06, 0.55, 0}, m.black, 0.01); for (int s : {-1, 1}) bag.box({0.9, 0.008, 0.02}, {0.3, 0.30, s * 0.735}, m.accent, 0.003);
  struct Pedal { double z, w, h; }; for (Pedal d : {Pedal{-0.29, 0.06, 0.16}, Pedal{-0.42, 0.10, 0.09}}) { Bench p{bag, pose({0.80, 0.385, d.z}, {0, 0, -0.5})}; p.box({0.02, d.h, d.w}, {}, m.black, 0.008); for (int i = 0; i < 5; i++) p.box({0.008, 0.006, d.w * 0.8}, {-0.012, d.h * (-0.36 + i * 0.18), 0}, m.steel, 0.002); p.box({0.016, 0.22, 0.016}, {0.06, d.h / 2 + 0.08, 0}, m.black, 0.004, {0, 0, -0.4}); }
  // tunnel between the seats: padded sides, black glass top in a steel frame, gear lever, key row, two cup wells, armrest
  Bench c{bag, mat4::translate({-0.10, 0.02, 0})}; c.box({0.92, 0.27, 0.205}, {0.2, 0.405, 0}, m.dark, 0.016); for (int s : {-1, 1}) { c.box({0.66, 0.034, 0.026}, {0.33, 0.540, s * 0.094}, m.seat2, 0.012); c.box({0.66, 0.006, 0.005}, {0.33, 0.512, s * 0.1045}, m.accent, 0.002); }
  c.add(extrudeGeo(rk::Shape::roundRect(0.0, -0.078, 0.655, 0.078, 0.022), {.depth = 0.010, .bevel = 0.003}), m.steel, pose({0, 0.548, 0}, {PI / 2, 0, 0})); c.add(extrudeGeo(rk::Shape::roundRect(0.004, -0.074, 0.651, 0.074, 0.019), {.depth = 0.010, .bevel = 0.002}), m.gloss, pose({0, 0.5515, 0}, {PI / 2, 0, 0}));
  { auto boot = latheGeo({{0.062, 0}, {0.060, 0.010}, {0.050, 0.016}, {0.046, 0.030}, {0.036, 0.037}, {0.031, 0.052}, {0.021, 0.058}, {0.017, 0.074}, {0.0095, 0.078}}, 40); c.add(boot, m.seat2, pose({0.415, 0.5515, 0}, {0, 0, 0.10})); c.add(torusGeo(0.062, 0.0035, 10, 48), m.steel, pose({0.415, 0.553, 0}, {PI / 2, 0, 0}));  // folded leather boot
    c.add(cylinderGeo(0.0075, 0.0075, 0.07, 16), m.chrome, pose({0.402, 0.650, 0}, {0, 0, 0.10})); auto knob = sphereGeo(0.027, 28, 20); knob->scale(1, 1.18, 1); c.add(knob, m.wheel, pose({0.396, 0.700, 0}, {0, 0, 0.10})); c.add(torusGeo(0.0165, 0.003, 8, 32), m.chrome, pose({0.3985, 0.677, 0}, {PI / 2, 0, 0.10})); }
  for (int k = 0; k < 4; k++) { double z = -0.051 + k * 0.034; c.box({0.030, 0.007, 0.028}, {0.292, 0.5535, z}, m.black, 0.003); c.box({0.004, 0.002, 0.014}, {0.297, 0.5575, z}, k == 1 ? m.lit : m.steel, 0.0008); }
  for (double x : {0.075, 0.190}) { c.add(latheGeo({{0.0405, 0.004}, {0.0395, 0.0065}, {0.0365, 0.006}, {0.0355, 0.002}, {0.0345, 0.0008}, {0.001, 0.0006}}, 44), m.black, pose({x, 0.5515, 0})); c.add(torusGeo(0.0405, 0.0028, 10, 48), m.steel, pose({x, 0.5545, 0}, {PI / 2, 0, 0})); c.add(torusGeo(0.024, 0.0012, 6, 40), m.vent, pose({x, 0.5525, 0}, {PI / 2, 0, 0})); }
  c.box({0.34, 0.085, 0.20}, {-0.185, 0.570, 0}, m.hideBox, 0.032); c.box({0.03, 0.012, 0.05}, {-0.012, 0.585, 0}, m.steel, 0.004);
  Bench q{bag, pose({0.02, 0.62, -0.135}, {0, 0, -0.06})}; q.box({0.045, 0.075, 0.03}, {}, m.black, 0.008); q.box({0.034, 0.022, 0.034}, {0, 0.024, 0}, m.red, 0.004); q.box({0.012, 0.12, 0.012}, {0, -0.09, 0}, m.black, 0.005);  // belt buckle
}
static void ceiling(Bag& bag, const CabinMats& m, const BodyShape& B) {  // sun visors, mirror
  double x = B.xf1 - 0.17, y = B.roof - 0.075; for (int s : {-1, 1}) { Bench v{bag, pose({x, y, s * 0.29}, {0, 0, -0.30})}; v.box({0.15, 0.018, 0.37}, {}, m.lining, 0.008); }
  double gx = 0.47, gy = B.roof - 0.145; bag.add(tubeGeo({{gx + 0.03, gy + 0.10, 0}, {gx + 0.025, gy + 0.05, 0}, {gx + 0.01, gy, 0}}, 0.007, 10), m.black); bag.box({0.03, 0.066, 0.235}, {gx, gy, 0}, m.black, 0.014, {0, 0.12, 0.12}); bag.box({0.004, 0.050, 0.215}, {gx - 0.0165, gy - 0.002, 0.002}, m.steel, 0.0018, {0, 0.12, 0.12});
}
/** Middle line of the rim: a 20 cm circle, flattened at the bottom. t in 0..1. The hands hold this line, so Car::steeringR is the same 0.2. */
static vec3 rimAt(double t) { double a = t * 2 * PI, y = 0.2 * std::sin(a); if (y < -0.13) y = -0.13 - 0.045 * std::tanh((-0.13 - y) / 0.045); return {0.2 * std::cos(a), y, 0}; }
static N steeringWheel(const CabinMats& m) {
  Bag bag; Bench b{bag, {}}; auto thick = [](double t) { double a = 0; for (double c : {38., 142.}) a += std::exp(-std::pow((t * 360 - c) / 17, 2)); return 0.0225 + 0.0028 * a; };  // fuller where the thumbs rest
  auto side = [](double t) { vec3 d = normalize(rimAt(t + 0.002) - rimAt(t - 0.002)); return vec3{d.y, -d.x, 0}; };  // outward, in the plane of the wheel
  auto rim = gridGeo(220, 30, [&](double u, double v) { double a = v * 2 * PI, r = thick(u); return rimAt(u) + side(u) * (std::cos(a) * r) + vec3{0, 0, std::sin(a) * r * 1.08}; }); double out = 0; for (auto& v : rim->v) { vec3 p{v.p[0], v.p[1], v.p[2]}; if (length(p) > 0.21) out += dot(p, vec3{v.n[0], v.n[1], 0}); } if (out < 0) rim->flip(); b.add(sheened(rim, {-0.60, 0.62, 0.50}), m.rimLeather);
  { const double A = rad(34); std::vector<vec3> line; for (int i = 0; i <= 240; i++) { double u = i / 240., r = thick(u); line.push_back(rimAt(u) + side(u) * (std::cos(A) * r) + vec3{0, 0, std::sin(A) * r * 1.08}); } seam(bag, {}, line, [=](vec3 p) { return normalize(vec3{p.x, p.y, 0}) * std::cos(A) + vec3{0, 0, std::sin(A)}; }, m.thread, m.groove, 0.0066, 0.0030, 0.0038, 0.0062); }  // short bars side by side, half as wide as a finger seam
  // one plate: hub, two arms, forked foot
  std::vector<vec3> half{{0, 0.050, 0}, {0.040, 0.047, 0}, {0.066, 0.033, 0}, {0.110, 0.026, 0}, {0.160, 0.029, 0}, {0.196, 0.034, 0}, {0.198, -0.006, 0}, {0.160, -0.014, 0}, {0.108, -0.024, 0}, {0.070, -0.050, 0}, {0.050, -0.092, 0}, {0.046, -0.135, 0}, {0.046, -0.168, 0}, {0.020, -0.171, 0}}, all = half; for (size_t k = half.size() - 1; k > 0; k--) all.push_back({-half[k].x, half[k].y, 0}); rk::Shape plate; for (auto& p : catmull(all, 6, true)) plate.p.push_back({p.x, p.y}); std::vector<vec2> gap; for (auto& p : catmull({{-0.018, -0.082, 0}, {0.018, -0.082, 0}, {0.024, -0.118, 0}, {0.022, -0.150, 0}, {-0.022, -0.150, 0}, {-0.024, -0.118, 0}}, 5, true)) gap.push_back({p.x, p.y}); plate.hole(gap);
  b.add(extrudeGeo(plate, {.depth = 0.024, .bevel = 0.007, .seg = 4}), m.dark, pose({0, 0, -0.026}));
  for (int s : {-1, 1}) { b.add(extrudeGeo(rk::Shape::roundRect(-0.044, -0.0195, 0.044, 0.0195, 0.010), {.depth = 0.008, .bevel = 0.002}), m.gloss, pose({s * 0.122, 0.003, -0.006}, {0, 0, s * 0.06})); b.add(planeGeo(0.080, 0.033), screen(keyTex(s), s < 0 ? "keysL" : "keysR"), pose({s * 0.122, 0.003, 0.0024}, {0, 0, s * 0.06})); b.box({0.0045, 0.075, 0.006}, {s * 0.034, -0.118, 0.0005}, m.steel, 0.002, {0, 0, s * 0.03}); }
  auto padShape = [&](double k) { rk::Shape q; std::vector<vec3> p{{0, 0.046, 0}, {0.045, 0.040, 0}, {0.064, 0.014, 0}, {0.056, -0.022, 0}, {0.034, -0.056, 0}, {0, -0.063, 0}, {-0.034, -0.056, 0}, {-0.056, -0.022, 0}, {-0.064, 0.014, 0}, {-0.045, 0.040, 0}}; for (auto& a : catmull(p, 6, true)) q.p.push_back({a.x * k, a.y * k}); return q; };  // soft shield over the airbag
  b.add(extrudeGeo(padShape(1), {.depth = 0.034, .bevel = 0.013, .seg = 6}), m.wheel, pose({0, 0, -0.012})); { std::vector<vec3> e; for (auto& q : padShape(1.015).p) e.push_back({q.x, q.y, 0.0005}); b.add(tubeGeo(e, 0.0018, 8, 1, true), m.steel); }
  rk::Shape s1, s2; s1.p = {{0.002, -0.016}, {0.022, -0.010}, {0.002, 0.019}}; s2.p = {{-0.003, -0.016}, {-0.003, 0.011}, {-0.018, -0.011}}; for (auto* s : {&s1, &s2}) b.add(extrudeGeo(*s, {.depth = 0.003, .bevel = 0.0008}), m.chrome, pose({0, 0, 0.0215}));
  auto g = bag.node(); g->dynamic = true; g->name = "steering"; return g;
}

CabinParts buildCabin(const BodyShape& B, const CarOpt& o) {
  Trim T = trimOf(o.trim); CabinMats m = cabinMats(T); auto quilted = [&](const std::string& c) { return surf("#ffffff", {.pattern = Pat::None, .rough = 0.85, .map = bandTex(c, T.seam), .sheen = T.sheen, .local = true, .key = "band" + c}); };
  Mat band = quilted(T.pad), bench = quilted(T.seat); Bag bag; for (double z : {-0.40, 0.40}) seat(bag, m, z); rearBench(bag, m, bench, B); doors(bag, m, B); dash(bag, m, band); floorAndConsole(bag, m); ceiling(bag, m, B);
  // the column: x to the driver's right, y up the wheel, z out of the hub toward the chest
  vec3 at{0.385, 0.815, -0.40}; quat q = quat::axis({0, 1, 0}, -PI / 2) * quat::axis({1, 0, 0}, -rad(18)); Bench c{bag, mat4::compose(at, q, {1, 1, 1})}; c.box({0.12, 0.1, 0.17}, {0, -0.012, -0.135}, m.dark, 0.035); c.add(cylinderGeo(0.045, 0.05, 0.1, 28), m.black, pose({0, 0, -0.06}, {PI / 2, 0, 0}));
  for (int s : {-1, 1}) { c.add(tubeGeo({{s * 0.05, 0, -0.1}, {s * 0.155, 0.03 * s - 0.02, -0.075}}, 0.0085, 10), m.black); c.box({0.022, 0.022, 0.022}, {s * 0.16, 0.032 * s - 0.021, -0.074}, m.steel, 0.01); }
  auto w = steeringWheel(m); w->pos = at; w->rot = q; auto root = bag.node(); root->add(w); return {root, w};
}
}  // namespace rk::carkit
