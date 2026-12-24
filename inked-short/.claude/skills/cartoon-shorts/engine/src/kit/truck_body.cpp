// The pickup from outside: folded steel sheets, black cladding, light bars, glass, wheels.
// A flat sheet has nothing to show by itself, so every sheet carries a painting: mirrored sky, a line of roofs, warm road, brushed strokes. Lines are real geometry, so they stay sharp in close-ups.
#include "truck_parts.h"

namespace rk::truckkit {
// ================================================================== sheets
Geo facing(Geo g, vec3 out) {
  out = normalize(out); for (size_t k = 0; k + 2 < g->i.size(); k += 3) { auto P = [&](int j) { auto& p = g->v[g->i[k + j]].p; return vec3{p[0], p[1], p[2]}; }; double d = dot(cross(P(1) - P(0), P(2) - P(0)), out); if (d < 0) std::swap(g->i[k + 1], g->i[k + 2]); }
  for (auto& v : g->v) { v.n[0] = (float)out.x; v.n[1] = (float)out.y; v.n[2] = (float)out.z; } return g;
}
Sheet sheet(const rk::Shape& s, const std::function<vec3(double, double, double)>& at, vec3 out, double thick) {
  auto lay = [&](double d) { auto g = shapeGeo(s); for (auto& v : g->v) { vec3 p = at(v.p[0], v.p[1], d); v.p[0] = (float)p.x; v.p[1] = (float)p.y; v.p[2] = (float)p.z; } return g; };
  Sheet r{facing(lay(0), out), facing(lay(thick), -out), geometry()};
  for (auto& h : s.holes) { vec2 mid; for (auto& p : h) mid = mid + p * (1.0 / h.size()); vec3 m = at(mid.x, mid.y, thick / 2);
    for (size_t i = 0; i < h.size(); i++) { vec2 p = h[i], q = h[(i + 1) % h.size()]; vec3 a = at(p.x, p.y, 0), b = at(q.x, q.y, 0), c = at(q.x, q.y, thick), d = at(p.x, p.y, thick); if (dot(cross(b - a, d - a), m - a) < 0) r.reveal->quad(b, a, d, c); else r.reveal->quad(a, b, c, d); } }
  return r;
}
/** Corners cut round by r: windows of a folded truck still need a small radius. */
static std::vector<vec2> softCorners(const std::vector<vec2>& p, double r, int n = 5) {
  std::vector<vec2> o; int c = (int)p.size(); for (int i = 0; i < c; i++) { vec2 a = p[(i + c - 1) % c], b = p[i], d = p[(i + 1) % c]; vec2 u = a - b, v = d - b; double lu = length(u), lv = length(v), k = std::min({r, lu * 0.45, lv * 0.45}); vec2 s = b + u * (k / lu), e = b + v * (k / lv); for (int j = 0; j <= n; j++) { double t = j / (double)n; o.push_back(s * ((1 - t) * (1 - t)) + b * (2 * t * (1 - t)) + e * (t * t)); } }
  return o;
}
/** A strip of the side between two height lines, both functions of x. uv: x along the truck, y from the lower to the upper crease. */
static Geo sideStrip(double x0, double x1, const std::function<double(double)>& lo, const std::function<double(double)>& hi, int side, bool upper, double off = 0) {
  auto g = geometry(); int n = std::max(2, (int)((x1 - x0) / 0.02)); vec3 N = sideNormal(0, upper ? 1.02 : 0.7, side); bool open = false;
  for (int i = 0; i <= n; i++) {
    double x = lerp(x0, x1, i / (double)n), a = lo(x), b = hi(x); if (b < a) b = a; for (double y : {a, b}) { vec3 p = onSide(x, y, side, off); double v = upper ? (y - fold(x)) / FOLD_DROP : (y - SILL) / (fold(x) - SILL); g->vert(p, N, {(x - TAIL_X) / (NOSE_X - TAIL_X), clamp(v, 0.004, 0.996)}); }
    if (i) { uint32_t k = i * 2; if (open || b > a) { g->tri(k - 2, k, k + 1); g->tri(k - 2, k + 1, k - 1); } } open = b > a; }
  return facing(g, N);
}
/** Height of a wheel arch over x: a folded arch, flat on top. 0 where there is none. */
static double archAt(double x, double grow = 0) { double h = 0; for (double w : WHEEL_X) { double d = std::fabs(x - w) - grow, up = grow * 0.55; if (d <= 0.34) h = std::max(h, 0.95 + up); else if (d <= 0.56) h = std::max(h, lerp(0.95 + up, 0.62, (d - 0.34) / 0.22)); else if (d <= 0.60) h = std::max(h, lerp(0.62, 0.36, (d - 0.56) / 0.04)); } return h; }

// ================================================================== paint
/** Colours of the mirrored world, from the sky down to the road. They multiply the light of the scene. */
struct Tones { const char *sky, *pale, *mid, *deep, *warm; };
static const Tones T{"#8f9dbb", "#a9b3c6", "#76819a", "#4a536b", "#7d7672"};
static void strokes(Canvas& c, double seed, int n, double strength) {  // brushed steel: long hairlines, light and dark
  rng r(seed); c.lineCap("round"); for (int i = 0; i < n; i++) { double x = r() * c.w, y = r() * c.h, L = c.w * (0.03 + 0.16 * r()); bool pale = r() < 0.55; c.strokeStyle(rgba(pale ? "#ffffff" : "#20263a", strength * (0.4 + 0.6 * r()))); c.lineWidth(0.8 + 1.4 * r()); c.beginPath(); c.moveTo(x, y); c.lineTo(x + L, y + (r() - 0.5) * 1.5); c.stroke(); }
}
/** A slanted band of light: hard on one side, fading on the other, as a cartoonist paints a shine on metal. */
static void flash(Canvas& c, double x, double w, double lean, double a, bool toRight = true) {
  const int n = 28; for (int i = 0; i < n; i++) { double u = (i + 0.5) / n, k = toRight ? 1 - u : u, x0 = x + w * i / n; c.fillStyle(rgba("#eef4ff", a * std::pow(k, 1.3))); c.beginPath(); c.moveTo(x0, c.h); c.lineTo(x0 + w / n + 0.7, c.h); c.lineTo(x0 + w / n + 0.7 + lean, 0); c.lineTo(x0 + lean, 0); c.fill(); }
}
/**
 * Steel is half a mirror: part of its light comes from the painting itself and is there in sun and shade alike (glow), the rest from the scene (matte).
 * With matte paint alone the sunny side burns out to white and the other side sinks to navy.
 */
static Mat steelMat(const std::string& key, Tex t, double matte, double glow, double env) { return surf(toHex({matte, matte, matte}), {.pattern = Pat::None, .rough = 0.42, .emit = glow, .emitCol = "#ffffff", .map = t, .sheen = "#1c2230", .local = true, .env = env, .key = "steel" + key}); }
static Steel steel() {
  Steel s; auto fill = [](Canvas& c, std::vector<std::pair<double, const char*>> stops) { auto g = c.createLinearGradient(0, 0, 0, c.h); for (auto& q : stops) g.addColorStop(q.first, q.second); c.fillStyle(g); c.fillRect(0, 0, c.w, c.h); };
  // lower side: a strip of sky under the crease, the far side of the street as a dark band with steps, then the sunlit road
  s.low = steelMat("low", tex(2048, 256, [&](Canvas& c) {
    fill(c, {{0, T.pale}, {0.10, T.sky}, {0.42, T.mid}, {0.60, "#667089"}, {0.78, T.warm}, {1, "#8d8580"}});
    rng r(9); c.fillStyle(rgba(T.deep, 0.42)); c.beginPath(); c.moveTo(0, c.h * 0.74); double x = 0; while (x < c.w) { double w = 60 + 150 * r(), y = c.h * (0.36 + 0.24 * r()); c.lineTo(x, y); c.lineTo(x + w, y); x += w; } c.lineTo(c.w, c.h * 0.74); c.fill();
    flash(c, 610, 150, 170, 0.38); flash(c, 800, 40, 170, 0.30); flash(c, 1240, 210, 170, 0.34, false); flash(c, 1490, 34, 170, 0.26); flash(c, 240, 90, 170, 0.26); strokes(c, 3, 620, 0.075);
  }), 0.38, 0.75, 0.16);
  // the sunny sheets are painted a good deal darker than they should look: strong warm sun washes paint out, and the white face must stay the brightest thing
  s.high = steelMat("high", tex(2048, 64, [&](Canvas& c) { fill(c, {{0, "#929db2"}, {0.30, "#76819a"}, {0.70, "#545f78"}, {1, "#454f67"}}); flash(c, 700, 260, 40, 0.24); flash(c, 1300, 120, 40, 0.24); strokes(c, 5, 170, 0.16); }), 0.13, 0.66, 0.14);
  s.house = steelMat("house", tex(2048, 512, [&](Canvas& c) { fill(c, {{0, "#a3aec4"}, {0.35, "#7e8aa4"}, {0.75, "#5d6883"}, {1, "#48526b"}}); flash(c, 260, 160, 260, 0.22); flash(c, 470, 40, 260, 0.20); flash(c, 1480, 120, 260, 0.18); strokes(c, 7, 420, 0.09); }), 0.12, 0.66, 0.14);
  s.rail = steelMat("rail", tex(2048, 128, [&](Canvas& c) { fill(c, {{0, "#98a4bb"}, {0.16, "#7f8ba5"}, {0.42, "#5b6680"}, {0.75, "#454f67"}, {1, "#525c74"}}); for (double x : {250., 820., 1010., 1130., 1560.}) flash(c, x, x == 1010 ? 40 : 110, 70, 0.26); strokes(c, 23, 260, 0.15); }), 0.12, 0.66, 0.14);
  // top sheets: u along the truck, v across it. Darkest at the roof, palest at the nose, with broad slanted panes of sky
  s.top = steelMat("top", tex(1024, 1024, [&](Canvas& c) { auto g = c.createLinearGradient(0, 0, c.w, 0); g.addColorStop(0, "#5d6881"); g.addColorStop(0.5, "#707b93"); g.addColorStop(0.8, "#8791a5"); g.addColorStop(1, "#99a1b2"); c.fillStyle(g); c.fillRect(0, 0, c.w, c.h); flash(c, 470, 170, 330, 0.26); flash(c, 690, 40, 330, 0.24); flash(c, 60, 120, 330, 0.20); strokes(c, 11, 900, 0.08); }), 0.42, 0.80, 0.15);
  s.roof = steelMat("roof", tex(512, 512, [&](Canvas& c) { auto g = c.createLinearGradient(0, 0, 512, 0); g.addColorStop(0, "#5f6980"); g.addColorStop(1, "#747e94"); c.fillStyle(g); c.fillRect(0, 0, 512, 512); flash(c, 150, 90, 160, 0.2); strokes(c, 13, 300, 0.08); }), 0.42, 0.7, 0.14);
  s.rear = steelMat("rear", tex(1024, 512, [&](Canvas& c) { c.fillStyle("#6f7990"); c.fillRect(0, 0, c.w, c.h); strokes(c, 17, 400, 0.08); }), 0.42, 0.8, 0.14);
  s.nose = steelMat("nose", tex(2048, 512, [&](Canvas& c) { fill(c, {{0, "#8894ae"}, {0.35, T.mid}, {0.55, T.deep}, {0.75, "#6f6a6c"}, {1, "#8a827d"}}); flash(c, 600, 220, 240, 0.30); flash(c, 880, 52, 240, 0.26); flash(c, 1520, 180, 240, 0.22, false); strokes(c, 19, 900, 0.055); }), 0.40, 0.80, 0.18);
  return s;
}
void drawBar(Canvas& c, double k) {  // left = middle of the nose, right = corner
  k = clamp(k); double front = k * 1.12, flare = std::exp(-std::pow((k - 0.93) / 0.07, 2)) * 0.8; c.fillStyle("#000"); c.fillRect(0, 0, c.w, c.h);
  for (int x = 0; x < c.w; x++) { double u = (x + 0.5) / c.w, on = k <= 0 ? 0 : 1 - smoothstep(front - 0.10, front, u), head = k > 0 && k < 1 ? std::exp(-std::pow((u - front + 0.08) / 0.05, 2)) * 0.5 : 0, v = clamp(0.62 * on + head + flare * smoothstep(0.3, 1, u) * on); c.fillStyle(Rgba((float)v, (float)v, (float)v, 1.f)); c.fillRect(x, 0, 1, c.h); }
}
TruckMats truckMats(const TruckOpt& o, Tex bar) {
  auto S = [](const std::string& c, Surf s) { s.pattern = Pat::None; s.local = true; return surf(c, s); }; auto U = [](const std::string& c, Surf s) { s.pattern = Pat::None; s.local = true; return uniqueMat(c, s); }; TruckMats m; m.s = steel();
  m.ink = S("#14121b", {.rough = 0.95}); m.black = S("#0e0d13", {.rough = 0.95}); m.clad = S("#20222b", {.rough = 0.72, .bump = 0.12, .bumpScale = 260, .sheen = "#5c6684"}); m.rubber = S("#0a0b12", {.rough = 0.72, .sheen = "#59607e"}); m.gloss = S("#0b0c13", {.rough = 0.22, .sheen = "#3a4060", .env = 0.16});
  m.trim = S("#8f97ab", {.rough = 0.3, .metal = 0.4, .env = 0.4}); m.edge = S("#c9d2e4", {.rough = 0.4, .env = 0.15}); m.gleam = S("#ffffff", {.rough = 0.95, .opacity = 0.55, .blend = Blend::Alpha, .depthWrite = false, .key = "tgleam"});
  m.tyre = S("#101116", {.rough = 0.75, .sheen = "#20232f"}); m.alloy = U("#7b8396", {.rough = 0.3, .metal = 0.4, .env = 0.45}); m.hole = U("#0f0e14", {.rough = 0.8}); m.barrel = S("#0f0e14", {.rough = 0.8}); m.disc = S("#5d6274", {.rough = 0.4, .env = 0.2}); m.red = S("#e2571a", {.rough = 0.45, .env = 0.08});
  m.smear = U("#ffffff", {.rough = 0.45, .map = smearTex(), .env = 0.1, .opacity = 0, .blend = Blend::Alpha, .depthWrite = false});
  m.bar = U("#10131c", {.rough = 0.3, .emit = 4.2, .emitCol = "#e9f3ff", .map = bar}); m.lamp = U("#4a5268", {.rough = 0.4, .emit = 1.5, .emitCol = "#eef4ff"}); m.tail = U("#d8182c", {.rough = 0.3, .emit = 0.35}); m.strip = S("#ff8a3c", {.rough = 0.6, .emit = 1.1});
  m.plate = surf("#ffffff", {.pattern = Pat::None, .rough = 0.6, .map = plateTex(o.plate), .local = true, .key = "plate" + o.plate}); return m;
}

// ================================================================== lines
/** Ink along an edge from a to b: a tube that swells in the middle. */
static void inkLine(Bag& b, const std::vector<vec3>& p, Mat m, double r, double ends = 0.35) { std::vector<vec3> q; for (size_t i = 0; i + 1 < p.size(); i++) for (int k = 0; k < 16; k++) q.push_back(mix(p[i], p[i + 1], k / 16.)); q.push_back(p.back()); b.add(penTube(q, taper(r, ends), 8), m); }
/** Seam lying on the side: a dark line with a fine lit lip beside it. */
static void sideSeam(Bag& b, const TruckMats& m, int side, const std::vector<vec2>& xy, double w, double ends = 0.55, vec2 lip = {-0.0032, 0}) {
  for (int pass = 0; pass < 2; pass++) { std::vector<vec3> p, n; for (size_t i = 0; i + 1 < xy.size(); i++) for (int k = 0; k <= 20; k++) { if (i && !k) continue; vec2 q = xy[i] + (xy[i + 1] - xy[i]) * (k / 20.) + (pass ? lip : vec2{}); p.push_back(onSide(q.x, q.y, side)); n.push_back(sideNormal(q.x, q.y, side)); } b.add(penRibbon(p, n, taper(pass ? w * 0.45 : w, ends), pass ? 0.0014 : 0.0018), pass ? m.gleam : m.ink); }
}
static void topSeam(Bag& b, Mat m, const std::vector<vec2>& xz, double w, double ends = 0.5) { std::vector<vec3> p, n; for (size_t i = 0; i + 1 < xz.size(); i++) for (int k = 0; k <= 20; k++) { if (i && !k) continue; vec2 q = xz[i] + (xz[i + 1] - xz[i]) * (k / 20.); p.push_back(onTop(q.x, q.y)); n.push_back(normalize(onTop(q.x, q.y, 1) - p.back())); } b.add(penRibbon(p, n, taper(w, ends), 0.002), m); }

// ================================================================== parts
static const double WIN_LO = 0.035, WIN_HI = 0.085, WIN_TIP = 1.60, POST = 0.03;
static std::vector<vec2> frontWindow() { auto lo = [](double x) { return shoulder(x) + WIN_LO; }; return softCorners({{DOOR0 + 0.07, lo(DOOR0 + 0.07)}, {WIN_TIP, lo(WIN_TIP)}, {WIN_TIP, frontTop(WIN_TIP) - WIN_HI}, {PEAK_X, PEAK_Y - WIN_HI}, {DOOR0 + 0.07, topY(DOOR0 + 0.07) - WIN_HI}}, 0.03); }
static std::vector<vec2> rearWindow() { auto lo = [](double x) { return shoulder(x) + WIN_LO; }; return softCorners({{-1.72, lo(-1.72)}, {DOOR0 - 0.05, lo(DOOR0 - 0.05)}, {DOOR0 - 0.05, topY(DOOR0 - 0.05) - WIN_HI}, {BACK_X, BACK_Y - WIN_HI}, {-1.72, rearTop(-1.72) - WIN_HI}}, 0.03); }
static std::vector<vec2> screenHole() { return softCorners({{0.40, -railZ(0.40) + 0.065}, {1.52, -railZ(1.52) + 0.065}, {1.52, railZ(1.52) - 0.065}, {0.40, railZ(0.40) - 0.065}}, 0.04); }
static std::vector<vec2> backHole() { return softCorners({{-1.72, -railZ(-1.72) + 0.075}, {-0.78, -railZ(-0.78) + 0.075}, {-0.78, railZ(-0.78) - 0.075}, {-1.72, railZ(-1.72) - 0.075}}, 0.04); }

/** Two panes of glass in the roof, left and right of a middle beam. */
static std::vector<vec2> roofHole(int side) { std::vector<vec2> p{{-0.55, side * 0.055}, {0.17, side * 0.055}, {0.17, side * (railZ(0.17) - 0.095)}, {-0.55, side * (railZ(-0.55) - 0.095)}}; if (side < 0) std::reverse(p.begin(), p.end()); return softCorners(p, 0.035); }

/** The long beam over the side windows, from nose to tail: a sheet of its own, 8 cm high, so that its shading runs along the edge of the roof. A groove lies in it. */
static void rail(const TruckMats& m, int side, Bag& b) {
  auto g = geometry(); vec3 N = sideNormal(0, 1.5, side); std::vector<double> X{PEAK_X, BACK_X}; for (int i = 0; i <= 60; i++) X.push_back(lerp(TAIL_X + 0.12, CORNER_X - 0.20, i / 60.)); std::sort(X.begin(), X.end()); std::vector<vec3> line, lit, n; int k = 0;
  for (double x : X) { double h = std::min(0.076, topY(x) - shoulder(x) - 0.012); for (double v : {0., 1.}) g->vert(onSide(x, topY(x) - 0.001 - h * (1 - v), side, 0.0012), N, {(x - TAIL_X) / (NOSE_X - TAIL_X), clamp(1 - (1 - v) * h / 0.076, 0.02, 0.98)}); if (k) { uint32_t i = k * 2; g->tri(i - 2, i, i + 1); g->tri(i - 2, i + 1, i - 1); } k++; if (h > 0.07) { line.push_back(onSide(x, topY(x) - 0.030, side)); lit.push_back(onSide(x, topY(x) - 0.0335, side)); n.push_back(N); } }
  b.add(facing(g, N), m.s.rail); b.add(penRibbon(line, n, taper(0.0042, 0.3), 0.0022), m.ink); b.add(penRibbon(lit, n, taper(0.0026, 0.2), 0.0020), m.gleam);
}
/** Windows, pillars, roof: the upper half, folded from four sheets. */
static void house(const TruckMats& m, Mat lining, Bag& b) {
  auto put = [&](const Sheet& s, Mat outer, const std::function<vec2(vec3)>& uv) { for (auto& v : s.outer->v) { vec2 q = uv({v.p[0], v.p[1], v.p[2]}); v.uv[0] = (float)clamp(q.x, 0.002, 0.998); v.uv[1] = (float)clamp(q.y, 0.002, 0.998); } b.add(s.outer, outer); b.add(s.inner, lining); b.add(s.reveal, m.rubber); };
  for (int side : {1, -1}) {
    rk::Shape s({{CORNER_X, shoulder(CORNER_X)}, {PEAK_X, PEAK_Y}, {BACK_X, BACK_Y}, {TAIL_X, rearTop(TAIL_X)}, {TAIL_X, shoulder(TAIL_X)}}); s.hole(frontWindow()).hole(rearWindow()); vec3 n = normalize({0.35 * 0.047, 0.35, (double)side});
    put(sheet(s, [&](double x, double y, double d) { return vec3{x, y, side * (SHOULDER_Z - 0.35 * (y - shoulder(x)))} - n * d; }, n, FRAME), m.s.house, [](vec3 p) { return vec2{(p.x - TAIL_X) / (NOSE_X - TAIL_X), (p.y - 0.95) / 0.85}; });
    for (auto hole : {frontWindow(), rearWindow()}) {  // rubber lip round the opening, and a heavy line of ink that is fullest along the lower edge
      std::vector<vec3> P, N; for (auto& q : hole) { P.push_back(onSide(q.x, q.y + 1e-4, side)); N.push_back(n); } b.add(ribbon(P, N, 0.020, 0.0016, true), m.rubber); }
    b.add(facing([&] { auto g = geometry(); double x0 = DOOR0 - 0.055, x1 = DOOR0 + 0.075; g->quad(onSide(x0, shoulder(x0) + 0.02, side, 0.002), onSide(x1, shoulder(x1) + 0.02, side, 0.002), onSide(x1, topY(x1) - WIN_HI + 0.012, side, 0.002), onSide(x0, topY(x0) - WIN_HI + 0.012, side, 0.002)); return g; }(), n), m.gloss);  // the post behind the door is black: the windows read as one
    { double x = DOOR1 + 0.02; vec3 lo = onSide(x, shoulder(x) + 0.03, side, -0.018), hi = onSide(x, frontTop(x) - 0.075, side, -0.018); mat4 F = frame((lo + hi) / 2, {1, 0, 0}, normalize(hi - lo), normalize(cross(vec3{1, 0, 0}, normalize(hi - lo)))); b.add(boxGeo(POST, length(hi - lo), 0.03), m.rubber, F); }  // thin post in front of the door
  }
  for (int side : {1, -1}) rail(m, side, b);
  auto across = [&](const std::vector<vec2>& xz, const std::vector<std::vector<vec2>>& holes, Mat outer, double x0, double x1) {
    rk::Shape s(xz); for (auto& h : holes) s.hole(h); double xm = (x0 + x1) / 2; vec3 n = normalize(onTop(xm, 0, 1) - onTop(xm, 0));
    put(sheet(s, [&](double x, double z, double d) { return onTop(clamp(x, x0 + 1e-6, x1 - 1e-6), z) - n * d; }, n, FRAME), outer, [&](vec3 p) { return vec2{(p.x - x0) / (x1 - x0), p.z / 1.8 + 0.5}; }); };
  across({{PEAK_X, -railZ(PEAK_X)}, {CORNER_X, -SHOULDER_Z}, {NOSE_X, -NOSE_HW}, {NOSE_X, NOSE_HW}, {CORNER_X, SHOULDER_Z}, {PEAK_X, railZ(PEAK_X)}}, {screenHole()}, m.s.top, PEAK_X, NOSE_X);
  across({{BACK_X, -railZ(BACK_X)}, {PEAK_X, -railZ(PEAK_X)}, {PEAK_X, railZ(PEAK_X)}, {BACK_X, railZ(BACK_X)}}, {roofHole(1), roofHole(-1)}, m.s.roof, BACK_X, PEAK_X);
  across({{TAIL_X, -railZ(TAIL_X)}, {BACK_X, -railZ(BACK_X)}, {BACK_X, railZ(BACK_X)}, {TAIL_X, railZ(TAIL_X)}}, {backHole()}, m.s.rear, TAIL_X, BACK_X);
  for (auto hole : {screenHole(), backHole(), roofHole(1), roofHole(-1)}) { std::vector<vec3> P, N; for (auto& q : hole) { P.push_back(onTop(q.x, q.y)); N.push_back(normalize(onTop(q.x, q.y, 1) - P.back())); } b.add(ribbon(P, N, 0.022, 0.0016, true), m.rubber); }
  // cowl: a black band between glass and bonnet, with one long wiper lying in it
  { auto g = geometry(); double a = 1.522, c = 1.60; auto P = [&](double x, double z) { return onTop(x, z, 0.0025); }; g->quad(P(a, -railZ(a) + 0.06), P(a, railZ(a) - 0.06), P(c, railZ(c) - 0.10), P(c, -railZ(c) + 0.10)); b.add(facing(g, onTop(2, 0, 1) - onTop(2, 0)), m.gloss); b.add(tubeGeo({onTop(1.56, -0.52, 0.02), onTop(1.53, -0.1, 0.018), onTop(1.50, 0.40, 0.014)}, 0.006, 8), m.rubber); }
  // bed cover: black slats in a recess, steel rails left and right
  { double a = TAIL_X + 0.10, c = -1.86; auto g = geometry(); auto P = [&](double x, double z) { return onTop(x, z, 0.0015); }; g->quad(P(a, -0.74), P(a, 0.74), P(c, 0.66), P(c, -0.66)); b.add(facing(g, onTop(-2, 0, 1) - onTop(-2, 0)), m.black); double tilt = std::atan2(rearTop(-1) - rearTop(-2), 1);
    for (int i = 0; i < 9; i++) { double x = lerp(a + 0.04, c - 0.04, i / 8.), hw = lerp(0.73, 0.655, i / 8.); b.box({0.062, 0.012, hw * 2}, onTop(x, 0, 0.006), m.clad, 0.004, {0, 0, tilt}); } }
}
/** Sides below the windows. On the driver's side the door is left out: it is a part of its own. */
static void flanks(const TruckMats& m, TruckBody& b) {
  auto crease = [](double x) { return fold(x); }; auto top = [](double x) { return shoulder(x); }; auto low = [](double x) { return std::max(SILL, archAt(x)); }; auto lowHigh = [](double x) { return std::max(fold(x), archAt(x)); };
  for (int side : {1, -1}) {
    Bag& f = b.fixed; for (auto [x0, x1] : {std::pair{TAIL_X, DOOR0}, {DOOR0, DOOR1}, {DOOR1, CORNER_X}}) { Bag& t = side < 0 && x0 == DOOR0 ? b.door : f; t.add(sideStrip(x0, x1, low, crease, side, false), m.s.low); t.add(sideStrip(x0, x1, lowHigh, top, side, true), m.s.high); }
    for (int part = 0; part < 3; part++) {  // the crease: a line of light over a line of ink. Under it the shade begins
      double x0 = part == 0 ? TAIL_X : part == 1 ? DOOR0 + 0.004 : DOOR1 + 0.004, x1 = part == 0 ? DOOR0 - 0.004 : part == 1 ? DOOR1 - 0.004 : CORNER_X; Bag& t = side < 0 && part == 1 ? b.door : f;
      auto run = [&](double a, double c) { if (c - a < 0.05) return; std::vector<vec3> p, q, n; for (int i = 0; i <= 30; i++) { double x = lerp(a, c, i / 30.); p.push_back(onSide(x, fold(x) + 0.0065, side)); q.push_back(onSide(x, fold(x) - 0.004, side)); n.push_back(sideNormal(x, 1.02, side)); } t.add(ribbon(p, n, 0.0075, 0.0012), m.gleam); std::vector<vec3> k(q.size(), sideNormal(0, 0.7, side)); t.add(ribbon(q, k, 0.0060, 0.0012), m.ink); };
      double a = x0; for (double w : {WHEEL_X[1], WHEEL_X[0]}) { double r = archAt(w) > fold(w) ? 0.40 : 0.36; if (w > x0 && w < x1) { if (archAt(w) > fold(w) - 0.02) { run(a, w - r); a = w + r; } } } run(a, x1); }
    // door shut lines, tailgate line, charge flap
    for (double x : {DOOR0, DOOR1}) sideSeam(f, m, side, {{x + (x == DOOR0 ? -0.003 : 0.003), SILL + 0.002}, {x + (x == DOOR0 ? -0.003 : 0.003), fold(x)}, {x + (x == DOOR0 ? -0.003 : 0.003), shoulder(x)}}, 0.0075, 0.7, {x == DOOR0 ? -0.0055 : 0.0055, 0});
    sideSeam(f, m, side, {{-2.44, SILL}, {-2.44, fold(-2.44)}, {-2.44, shoulder(-2.44)}}, 0.0050, 0.6);
    if (side < 0) sideSeam(f, m, side, {{-1.02, 0.985}, {-0.80, 0.975}, {-0.80, 0.84}, {-1.02, 0.85}, {-1.02, 0.985}}, 0.0036, 0.9);
    // black sill with a step, arch to arch
    auto cladding = [&](Bag& t, double x0, double x1) { std::vector<std::vector<vec3>> R; for (double x : {x0, x1}) { std::vector<vec3> r; for (vec2 q : {vec2{SILL + 0.012, 0.004}, vec2{SILL - 0.004, 0.030}, vec2{SILL - 0.075, 0.036}, vec2{SILL - 0.095, 0.010}, vec2{SILL - 0.17, 0.0}, vec2{SILL - 0.21, -0.05}}) r.push_back({x, q.x, side * (sideZ(x, SILL) + q.y)}); R.push_back(r); } auto g = loftGeo(R, false, 20); double o = 0; for (auto& v : g->v) o += v.n[2] * side; if (o < 0) g->flip(); t.add(g, m.clad); };
    cladding(f, WHEEL_X[1] + 0.62, WHEEL_X[0] - 0.62); cladding(f, TAIL_X, WHEEL_X[1] - 0.62);
    inkLine(f, {{WHEEL_X[1] + 0.63, SILL - 0.2, side * 0.915}, {WHEEL_X[0] - 0.63, SILL - 0.2, side * 0.915}}, m.ink, 0.010); inkLine(f, {onSide(WHEEL_X[1] + 0.63, SILL + 0.014, side, 0.003), onSide(WHEEL_X[0] - 0.63, SILL + 0.014, side, 0.003)}, m.ink, 0.0048);
    // wheel arches: a folded black flare standing proud of the steel
    for (double w : WHEEL_X) {
      const std::vector<vec2> in{{-0.60, 0.34}, {-0.56, 0.62}, {-0.34, 0.95}, {0.34, 0.95}, {0.56, 0.62}, {0.60, 0.34}}, out{{-0.70, 0.34}, {-0.655, 0.655}, {-0.385, 1.005}, {0.385, 1.005}, {0.655, 0.655}, {0.70, 0.34}}; std::vector<std::vector<vec3>> R; std::vector<vec3> rimIn, rimOut;
      for (size_t i = 0; i + 1 < in.size(); i++) for (int k = 0; k <= 8; k++) { if (i && !k) continue; double u = k / 8.; vec2 a = in[i] + (in[i + 1] - in[i]) * u, c = out[i] + (out[i + 1] - out[i]) * u; a.x += w; c.x += w; if (w > 0) c.y = std::min(c.y, shoulder(c.x) - 0.012); double za = std::max(sideZ(a.x, a.y), 0.955) + 0.040, zc = std::max(sideZ(c.x, c.y) + 0.035, 0.93);
        R.push_back({{a.x, a.y, side * 0.62}, {a.x, a.y, side * (za - 0.012)}, {lerp(a.x, c.x, 0.12), lerp(a.y, c.y, 0.12), side * za}, {lerp(a.x, c.x, 0.86), lerp(a.y, c.y, 0.86), side * zc}, {c.x, c.y, side * (zc - 0.016)}, {c.x, c.y, side * (std::min(zc - 0.02, sideZ(c.x, c.y)) - 0.01)}}); rimIn.push_back({a.x, a.y, side * (za - 0.010)}); rimOut.push_back({c.x, c.y, side * (zc - 0.012)}); }
      auto g = loftGeo(R, false, 25); double o = 0; for (size_t k = 0; k + 2 < g->i.size(); k += 3) { auto& a = g->v[g->i[k]]; if (std::fabs(a.p[2]) > 0.93) o += a.n[2] * side; } if (o < 0) g->flip(); f.add(g, m.clad); inkLine(f, rimIn, m.ink, 0.008, 0.6); inkLine(f, rimOut, m.ink, 0.0055, 0.6);
      auto wall = facing(shapeGeo(rk::Shape({{w - 0.60, 0.34}, {w - 0.56, 0.62}, {w - 0.34, 0.95}, {w + 0.34, 0.95}, {w + 0.56, 0.62}, {w + 0.60, 0.34}})), {0, 0, (double)side}); wall->translate(0, 0, side * 0.62); f.add(wall, m.black); }
  }
}
/** The nose: sheets under a sharp brow, the light bar in a black slot right across, a dark bumper with two slim lamps. */
static vec3 noseAt(double u, double v) {  // u = -1..1 round the nose from the driver's side, v = 0 brow .. 1 crease .. 2 lower edge
  struct Row { double x, y, hw; }; const Row mid[3] = {{NOSE_X, frontTop(NOSE_X), NOSE_HW}, {NOSE_X - 0.035, 0.73, 0.64}, {NOSE_X - 0.13, 0.52, 0.62}}; const vec3 end[3] = {{CORNER_X, shoulder(CORNER_X), SHOULDER_Z}, {CORNER_X, fold(CORNER_X), FOLD_Z}, {CORNER_X - 0.02, 0.52, 0.965}};
  double s = u < 0 ? -1 : 1, a = std::fabs(u), k = std::min(1., a / 0.68), c = std::max(0., (a - 0.68) / 0.32); int i = v < 1 ? 0 : 1; double t = v - i; auto row = [&](int r) { vec3 m{mid[r].x, mid[r].y, s * mid[r].hw * k}, e{end[r].x, end[r].y, s * end[r].z}; return mix(m, e, c); }; return mix(row(i), row(i + 1), t);
}
static Geo nosePatch(double u0, double u1, double v0, double v1, double off, bool barUv = false) {
  std::vector<double> U; for (int i = 0; i <= 40; i++) U.push_back(lerp(u0, u1, i / 40.)); for (double k : {-0.68, 0.68}) if (k > u0 && k < u1) U.push_back(k); std::sort(U.begin(), U.end()); std::vector<double> V{v0}; if (v0 < 1 && v1 > 1) V.push_back(1); V.push_back(v1); auto g = geometry(); const vec3 mid{1.2, 0.7, 0};
  auto P = [&](double u, double v) { double e = 0.003, uu = clamp(u, -0.995, 0.995); vec3 p = noseAt(u, v), n = normalize(cross(noseAt(uu + e, v) - noseAt(uu - e, v), noseAt(u, std::min(1.99, v + e)) - noseAt(u, std::max(0., v - e)))); if (n.x < 0) n = -n; return p + n * off; };
  auto uv = [&](double u, double v) { return barUv ? vec2{std::fabs(u) / std::max(std::fabs(u0), std::fabs(u1)), 0.5} : vec2{u / 2 + 0.5, 1 - v / 2}; };
  for (size_t i = 0; i + 1 < U.size(); i++) for (size_t j = 0; j + 1 < V.size(); j++) { double um = (U[i] + U[i + 1]) / 2, vm = (V[j] + V[j + 1]) / 2; (void)um; (void)vm; uint32_t b = (uint32_t)g->v.size(); for (auto [u, v] : {std::pair{U[i], V[j]}, {U[i + 1], V[j]}, {U[i + 1], V[j + 1]}, {U[i], V[j + 1]}}) g->vert(P(u, v), {1, 0, 0}, uv(u, v)); g->tri(b, b + 1, b + 2); g->tri(b, b + 2, b + 3); }
  for (size_t k = 0; k + 2 < g->i.size(); k += 3) { auto Q = [&](int j) { auto& p = g->v[g->i[k + j]].p; return vec3{p[0], p[1], p[2]}; }; if (dot(cross(Q(1) - Q(0), Q(2) - Q(0)), (Q(0) + Q(1) + Q(2)) / 3 - mid) < 0) std::swap(g->i[k + 1], g->i[k + 2]); } g->computeNormals(12); return g;
}
static void noseLine(Bag& b, Mat m, double v, double u0, double u1, double r, double off, double ends = 0.6) { std::vector<vec3> p; for (int i = 0; i <= 60; i++) { double u = lerp(u0, u1, i / 60.); p.push_back(noseAt(u, v) + vec3{off, 0, 0}); } b.add(penTube(p, taper(r, ends), 8), m); }
static void nose(const TruckMats& m, Bag& b) {
  b.add(nosePatch(-1, 1, 0, 2, 0), m.s.nose); b.add(nosePatch(-0.985, 0.985, 0.13, 0.66, 0.003), m.gloss); b.add(nosePatch(-0.965, 0.965, 0.24, 0.52, 0.007, true), m.bar);
  noseLine(b, m.ink, 0, -1, 1, 0.0062, 0.001); noseLine(b, m.gleam, 1, -0.98, 0.98, 0.0024, 0.0); noseLine(b, m.ink, 1.05, -1, 1, 0.0030, 0.001); noseLine(b, m.ink, 0.67, -0.985, 0.985, 0.0036, 0.003);
  for (int s : {-1, 1}) { std::vector<vec3> p; for (int i = 0; i <= 20; i++) p.push_back(noseAt(s * 0.68, lerp(0.67, 2, i / 20.)) + vec3{0.001, 0, 0}); b.add(penTube(p, taper(0.0040, 0.5), 8), m.ink); p.clear(); for (int i = 0; i <= 20; i++) p.push_back(noseAt(s, i / 10.)); b.add(penTube(p, taper(0.0060, 0.6), 8), m.ink); }
  // bumper: a black wedge with a deep slot, two slim lamps and a pale skid plate
  auto wedge = [&](std::vector<vec2> prof, double grow, Mat mat, double tuck = 0) { std::vector<std::vector<vec3>> R; for (double u : {-1.1, -1., -0.68, 0.68, 1., 1.1}) { std::vector<vec3> r; double s = u < 0 ? -1 : 1, a = std::fabs(u); vec3 f = noseAt(clamp(u, -1, 1), 2); for (auto& q : prof) r.push_back({f.x + q.x - (a > 1 ? 0.12 : 0), q.y, f.z + (a < 1 ? s * grow * 0.5 : -s * tuck * (a > 1 ? 1.6 : 1))}); R.push_back(r); } /* the ends run back under the wheel arches */ auto g = loftGeo(R, false, 12); double o = 0; for (auto& v : g->v) o += v.n[0]; if (o < 0) g->flip(); b.add(g, mat); };
  wedge({{0.004, 0.54}, {0.055, 0.525}, {0.062, 0.455}, {0.02, 0.43}}, 0.035, m.clad); wedge({{0.02, 0.43}, {-0.02, 0.42}, {-0.02, 0.365}, {0.03, 0.355}}, 0.02, m.black); wedge({{0.03, 0.355}, {0.035, 0.32}, {-0.06, 0.27}}, 0.02, m.clad, 0.05);
  for (int s : {-1, 1}) { double x = NOSE_X - 0.13 + 0.066; b.box({0.012, 0.030, 0.23}, {x, 0.490, s * 0.44}, m.gloss, 0.004); b.box({0.008, 0.013, 0.20}, {x + 0.006, 0.490, s * 0.44}, m.lamp, 0.002); b.box({0.05, 0.05, 0.05}, {x - 0.02, 0.39, s * 0.30}, m.red, 0.012); }
  { std::vector<vec3> p; for (double u : {-1., -0.68, 0., 0.68, 1.}) p.push_back(noseAt(u, 2) + vec3{0.03, -0.17, 0}); inkLine(b, p, m.ink, 0.008); p.clear(); for (double u : {-1., -0.68, 0., 0.68, 1.}) p.push_back(noseAt(u, 2) + vec3{0.012, 0.014, 0}); inkLine(b, p, m.ink, 0.0045); }
  double x = NOSE_X - 0.055, tilt = std::atan2(0.095, 0.21); mat4 P = mat4::compose({x, 0.612, 0}, quat::axis({0, 1, 0}, PI / 2) * quat::axis({1, 0, 0}, tilt), {1, 1, 1}); b.add(roundBoxGeo(0.332, 0.13, 0.012, 0.005), m.gloss, P); b.add(planeGeo(0.312, 0.115), m.plate, P * mat4::translate({0, 0, 0.0075}));
}
static void tail(const TruckMats& m, Bag& b) {
  const double x = TAIL_X; std::vector<vec2> prof{{-1, 0}}; auto g = geometry(); double yt = rearTop(x), ys = shoulder(x), yf = fold(x); auto P = [&](double y, int s) { return onSide(x, y, s); };
  g->quad(P(ys, -1), P(ys, 1), P(yt, 1), P(yt, -1)); g->quad(P(yf, -1), P(yf, 1), P(ys, 1), P(ys, -1)); g->quad(P(SILL, -1), P(SILL, 1), P(yf, 1), P(yf, -1)); facing(g, {-1, 0, 0}); for (auto& v : g->v) { v.uv[0] = (float)(v.p[2] / 2.1 + 0.5); v.uv[1] = (float)clamp((v.p[1] - SILL) / (yt - SILL)); } b.add(g, m.s.nose);
  b.box({0.016, 0.075, 1.72}, {x - 0.004, 1.125, 0}, m.gloss, 0.004); b.box({0.016, 0.030, 1.66}, {x - 0.010, 1.125, 0}, m.tail, 0.004); b.box({0.10, 0.17, 1.92}, {x - 0.02, 0.45, 0}, m.clad, 0.02); b.box({0.02, 0.05, 0.9}, {x - 0.075, 0.45, 0}, m.black, 0.006);
  for (double y : {0.60, 1.05}) b.add(ribbon({{x, y, -0.86}, {x, y, 0.86}}, {{-1, 0, 0}, {-1, 0, 0}}, 0.006, 0.002), m.ink); for (int s : {-1, 1}) { b.add(ribbon({{x, 0.60, s * 0.86}, {x, 1.05, s * 0.86}}, {{-1, 0, 0}, {-1, 0, 0}}, 0.006, 0.002), m.ink); inkLine(b, {P(SILL, s), P(yf, s), P(ys, s), P(yt, s)}, m.ink, 0.006, 0.7); }
  inkLine(b, {P(yt, -1), P(yt, 1)}, m.ink, 0.006, 0.7); mat4 F = mat4::compose({x - 0.008, 0.80, 0}, quat::axis({0, 1, 0}, -PI / 2), {1, 1, 1}); b.add(roundBoxGeo(0.332, 0.177, 0.012, 0.005), m.gloss, F); b.add(planeGeo(0.31, 0.155), m.plate, F * mat4::translate({0, 0, 0.0075}));
}
/** Slim camera blade instead of a mirror. */
static void sideCamera(const TruckMats& m, int side, Bag& b) {
  vec3 foot = onSide(1.22, shoulder(1.22) - 0.02, side), tip = foot + vec3{-0.07, 0.070, side * 0.17}; std::vector<std::vector<vec3>> R; for (int i = 0; i <= 8; i++) { double u = i / 8.; vec3 o = mix(foot, tip, u); double w = lerp(0.075, 0.050, u), h = lerp(0.014, 0.020, u); R.push_back({o + vec3{w, 0, 0}, o + vec3{w * 0.3, h, 0}, o + vec3{-w, h * 0.8, 0}, o + vec3{-w, -h * 0.8, 0}, o + vec3{w * 0.3, -h, 0}}); } b.add(loftGeo(R, true, 25, side < 0), m.clad);
  // a small wedge of its own at the end: black, with a steel lid and a lens looking back
  auto pod = extrudeGeo(rk::Shape({{0.085, -0.004}, {0.030, 0.030}, {-0.060, 0.030}, {-0.060, -0.030}, {0.050, -0.030}}), {.depth = 0.125, .bevel = 0.006}); b.add(pod, m.clad, mat4::translate(tip + vec3{0, 0, side > 0 ? -0.02 : -0.105})); vec3 c = tip + vec3{0, 0, side * 0.0425}; b.box({0.090, 0.008, 0.118}, c + vec3{-0.015, 0.033, 0}, m.trim, 0.003); b.box({0.006, 0.040, 0.095}, c + vec3{-0.061, 0, 0}, m.gloss, 0.002); inkLine(b, {c + vec3{0.05, -0.030, -0.06}, c + vec3{0.05, -0.030, 0.06}}, m.ink, 0.004);
}
void buildTruckBody(const TruckMats& m, TruckBody& t) {
  Bag& b = t.fixed; Mat lining = surf("#5d5563", {.pattern = Pat::None, .rough = 0.95, .sheen = "#4a4450", .local = true}); house(m, lining, b); flanks(m, t); nose(m, b); tail(m, b); for (int s : {1, -1}) sideCamera(m, s, b);
  // folds and outer edges in ink: fine where the light falls, full on the shade side
  for (int s : {1, -1}) { double heavy = s > 0 ? 1.35 : 1.0; inkLine(b, {onTop(CORNER_X, s * SHOULDER_Z), onTop(PEAK_X, s * railZ(PEAK_X))}, m.ink, 0.0060 * heavy); inkLine(b, {onTop(PEAK_X, s * railZ(PEAK_X)), onTop(BACK_X, s * railZ(BACK_X))}, m.ink, 0.0060 * heavy, 0.7); inkLine(b, {onTop(BACK_X, s * railZ(BACK_X)), onTop(TAIL_X, s * railZ(TAIL_X))}, m.ink, 0.0060 * heavy);
    std::vector<vec3> sh, n; for (int i = 0; i <= 60; i++) { double x = lerp(TAIL_X, CORNER_X, i / 60.); sh.push_back(onSide(x, shoulder(x) - 0.002, s)); n.push_back(sideNormal(x, 1.5, s)); } b.add(penRibbon(sh, n, taper(0.0075, 0.5), 0.0020), m.ink); for (auto& p : sh) p.y += 0.0085; b.add(penRibbon(sh, n, taper(0.0050, 0.3), 0.0012), m.gleam); }
  for (double x : {PEAK_X, BACK_X}) inkLine(b, {onTop(x, -railZ(x)), onTop(x, railZ(x))}, m.ink, 0.0045, 0.5);
  topSeam(b, m.ink, {{1.62, -0.70}, {2.36, -0.76}, {2.60, -0.58}, {2.60, 0.58}, {2.36, 0.76}, {1.62, 0.70}}, 0.0055); topSeam(b, m.gleam, {{1.66, -0.688}, {2.34, -0.748}}, 0.004, 0.1);
  // four slim lights in a black strip over the windscreen, and three slanted slots behind the rear window
  { const double tilt = -std::atan2(frontTop(0) - frontTop(1), 1); b.box({0.070, 0.020, 1.02}, onTop(PEAK_X + 0.045, 0, 0.006), m.gloss, 0.006, {0, 0, tilt}); for (double z : {-0.36, -0.12, 0.12, 0.36}) b.box({0.022, 0.010, 0.19}, onTop(PEAK_X + 0.062, z, 0.016), m.lamp, 0.003, {0, 0, tilt}); }
  for (int s : {1, -1}) for (int i = 0; i < 3; i++) { double x = -1.85 - i * 0.105; auto g = geometry(); auto P = [&](double x, double y) { return onSide(x, y, s, 0.002); }; double lo = shoulder(x) + 0.040, hi = rearTop(x) - 0.055; g->quad(P(x, lo), P(x + 0.045, lo), P(x + 0.095, hi), P(x + 0.050, hi)); b.add(facing(g, sideNormal(x, 1.5, s)), m.gloss); }
  // underside and the black boxes behind the wheels
  b.box({3.9, 0.10, 1.2}, {0, 0.36, 0}, m.black); b.box({WHEEL_X[0] - WHEEL_X[1] - 1.24, 0.13, 1.76}, {(WHEEL_X[0] + WHEEL_X[1]) / 2, 0.40, 0}, m.black); b.box({0.75, 0.3, 1.24}, {2.2, 0.5, 0}, m.black); b.box({0.5, 0.35, 1.24}, {-2.33, 0.55, 0}, m.black);
}

// ================================================================== glass
static Tex paneTex(bool screen, double tint) {
  return tex(1024, 512, [=](Canvas& c) { c.clear(); auto g = c.createLinearGradient(0, 0, 0, 512); g.addColorStop(0, rgba("#141826", tint)); g.addColorStop(1, rgba("#3c4660", tint * 0.7)); c.fillStyle(g); c.fillRect(0, 0, 1024, 512);
    auto streak = [&](double x, double w, double a) { const int n = 24; for (int i = 0; i < n; i++) { double u = (i + 0.5) / n, x0 = x + w * i / n; c.fillStyle(rgba("#e6eeff", a * smoothstep(0, 0.12, u) * smoothstep(0, 0.4, 1 - u))); c.beginPath(); c.moveTo(x0, 512); c.lineTo(x0 + w / n + 0.6, 512); c.lineTo(x0 + w / n + 260.6, 0); c.lineTo(x0 + 260, 0); c.fill(); } };
    if (screen) { streak(120, 90, 0.13); streak(250, 26, 0.11); streak(560, 140, 0.11); streak(740, 30, 0.09); } else { streak(90, 130, 0.16); streak(270, 34, 0.14); streak(620, 90, 0.10); } });
}
N truckGlass(N& windscreen, N& driver) {
  auto mat = [](bool screen, double tint, const char* key) { return surf("#ffffff", {.pattern = Pat::None, .rough = 0.1, .side = Side::Double, .map = paneTex(screen, tint), .local = true, .blend = Blend::Alpha, .depthWrite = false, .unlit = true, .key = std::string("tpane") + key}); };
  Mat clear = mat(true, 0.20, "screen"), light = mat(false, 0.22, "side"), dark = mat(false, 0.55, "rear"); auto root = group();
  auto pane = [&](const std::vector<vec2>& hole, const std::function<vec3(vec2)>& at, Mat m) { auto g = shapeGeo(rk::Shape(hole)); double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9; for (auto& p : hole) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); y0 = std::min(y0, p.y); y1 = std::max(y1, p.y); } for (auto& v : g->v) { vec2 q{v.p[0], v.p[1]}; vec3 p = at(q); v.uv[0] = (float)((q.x - x0) / (x1 - x0)); v.uv[1] = (float)((q.y - y0) / (y1 - y0)); v.p[0] = (float)p.x; v.p[1] = (float)p.y; v.p[2] = (float)p.z; } g->computeNormals(5); auto n = mesh(g, m); n->cast = n->receive = false; n->order = 6; root->add(n); return n; };
  windscreen = pane(screenHole(), [](vec2 q) { return onTop(q.x, q.y, -0.012); }, clear); pane(backHole(), [](vec2 q) { return onTop(q.x, q.y, -0.012); }, dark); for (int s : {1, -1}) pane(roofHole(s), [](vec2 q) { return onTop(q.x, q.y, -0.012); }, dark);
  for (int s : {1, -1}) { auto at = [=](vec2 q) { return onSide(q.x, q.y, s, -0.014); }; pane(rearWindow(), at, dark); std::vector<vec2> doorPart, tip; const double cut = DOOR1 + 0.02;  // the pane of the door ends at the thin post, the small one in front of it stays
    auto all = frontWindow(); for (size_t i = 0; i < all.size(); i++) { vec2 a = all[i], b = all[(i + 1) % all.size()]; (a.x <= cut ? doorPart : tip).push_back(a); if ((a.x <= cut) != (b.x <= cut)) { vec2 x = a + (b - a) * ((cut - a.x) / (b.x - a.x)); doorPart.push_back(x); tip.push_back(x); } } pane(tip, at, light); auto n = pane(doorPart, at, light); if (s < 0) driver = n; }
  return root;
}

// ================================================================== wheels
/** One wheel, outer face toward +z: blocky tyre, and a flat cover of five folded blades. */
void truckWheel(const TruckMats& m, WheelBags& W) {
  const double r = WHEEL_R, h = 0.145, s = 0.300; auto alongZ = [](Geo g) { g->rotateX(PI / 2); return g; }; auto lathe = [&](std::vector<vec2> p, int n) { return alongZ(latheGeo(p, n)); };
  W.turning.add(lathe({{s, -h * 0.8}, {r - 0.05, -h}, {r - 0.012, -h * 0.90}, {r - 0.010, -h * 0.4}, {r - 0.012, h * 0.90}, {r - 0.05, h}, {r - 0.056, h * 1.015}, {r - 0.062, h}, {s + 0.045, h}, {s + 0.040, h * 1.015}, {s + 0.034, h}, {s, h * 0.80}}, 72), m.tyre);
  for (int i = 0; i < 30; i++) for (int e : {-1, 1}) { mat4 at = mat4::rotate(quat::axis({0, 0, 1}, 2 * PI * (i + (e > 0) * 0.5) / 30)); W.turning.add(roundBoxGeo(0.058, 0.030, h * 0.62, 0.006, 2), m.tyre, at * mat4::translate({0, r - 0.015, e * h * 0.52}) * mat4::rotate(quat::axis({0, 1, 0}, 0.35 * e))); W.turning.add(roundBoxGeo(0.040, 0.045, 0.016, 0.004, 2), m.tyre, at * mat4::translate({0, r - 0.040, e * h * 0.985})); }  // tread blocks and shoulder lugs
  auto barrel = lathe({{0.001, -0.06}, {s - 0.008, -0.06}, {s - 0.004, 0.03}, {s - 0.001, h * 0.8}}, 48); W.turning.add(barrel, m.barrel); auto back = std::make_shared<Geometry>(*barrel); back->flip(); W.turning.add(back, m.barrel);
  W.turning.add(lathe({{s + 0.014, h * 0.7}, {s + 0.014, h * 0.94}, {s + 0.006, h * 1.01}, {s - 0.012, h * 0.98}, {s - 0.018, h * 0.72}}, 72), m.trim); W.turning.add(lathe({{0.06, 0.0}, {0.215, 0.0}, {0.215, 0.022}, {0.06, 0.022}}, 48), m.disc);
  { rk::Shape c; for (int side = 0; side < 2; side++) for (int i = 0; i <= 10; i++) { double a = PI / 2 + lerp(0.45, 1.35, (side ? 10 - i : i) / 10.), R = side ? 0.14 : 0.235; c.p.push_back({std::cos(a) * R, std::sin(a) * R}); } W.still.add(extrudeGeo(c, {.depth = 0.04, .bevel = 0.007}), m.red, mat4::translate({0, 0, 0.004})); }
  for (int i = 0; i < 5; i++) {  // a blade: wide at the rim, its two halves folded along the middle
    mat4 at = mat4::rotate(quat::axis({0, 0, 1}, 2 * PI * i / 5 + PI / 2)); auto P = [&](double R, double a, double z) { return vec3{std::cos(a) * R, std::sin(a) * R, z}; }; const double R0 = 0.075, R1 = s - 0.014, a0 = 0.42, a1 = 0.40, skew = 0.16; std::vector<std::vector<vec3>> R; for (int j = 0; j <= 8; j++) { double u = j / 8., q = lerp(R0, R1, u), w = lerp(a0, a1, u), k = skew * u; R.push_back({P(q, k - w, 0.05), P(q, k - w, lerp(0.098, 0.108, u)), P(q, k - w * 0.45, lerp(0.104, 0.115, u)), P(q, k + 0.06, lerp(0.112, 0.128, u)), P(q, k + w * 0.62, lerp(0.100, 0.108, u)), P(q, k + w * 0.72, 0.05)}); }
    auto g = loftGeo(R, false, 8); double nz = 0; for (auto& v : g->v) nz += v.n[2]; if (nz < 0) g->flip(); W.spokes.add(g, m.alloy, at);
    std::vector<vec3> e, n; for (int j = 0; j <= 12; j++) { double u = j / 12., q = lerp(R0 + 0.01, R1 - 0.004, u); e.push_back(P(q, skew * u + 0.06, lerp(0.112, 0.128, u))); n.push_back({0, 0, 1}); } W.spokes.add(penRibbon(e, n, taper(0.006, 0.4), 0.0012), m.hole, at); }
  W.turning.add(lathe({{0.080, 0.06}, {0.080, 0.112}, {0.072, 0.120}, {0.001, 0.122}}, 6), m.barrel); W.turning.add(lathe({{0.040, 0.120}, {0.038, 0.126}, {0.001, 0.127}}, 6), m.trim);
  std::vector<vec3> p, n; for (int i = 0; i <= 96; i++) { double a = 2 * PI * i / 96; p.push_back({std::cos(a) * (s + 0.020), std::sin(a) * (s + 0.020), h * 1.012}); n.push_back({0, 0, 1}); } W.still.add(penRibbon(p, n, [](double u) { return 0.004 + 0.010 * std::pow(0.5 - 0.5 * std::sin(2 * PI * u - 0.5), 1.5); }, 0.0014), m.barrel);  // drawn line round the rim: heavy underneath; it does not turn
}
Geo truckSmear() { auto g = gridGeo(72, 10, [&](double u, double v) { double a = 2 * PI * u, R = lerp(0.082, 0.288, v); return vec3{std::cos(a) * R, std::sin(a) * R, lerp(0.114, 0.131, v)}; }); double z = 0; for (auto& v : g->v) z += v.n[2]; if (z < 0) g->flip(); return g; }
}  // namespace rk::truckkit
