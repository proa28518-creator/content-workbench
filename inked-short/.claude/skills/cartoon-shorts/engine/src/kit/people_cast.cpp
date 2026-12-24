// Our own people. A character is plain data: torso cut, clothes (a small drawing), hair grown on the head ball, glasses.
#include <stdexcept>
#include "people_int.h"

namespace rk::people {
// ------------------------------------------------------------------ clothes. Origin at the neck, x = 0 the middle of the torso, everything outside the torso is cut away
static double front(double yaw) { return clamp(yaw, -1.1, 1.1) * 46; }   // where the middle of the chest is after a turn
static void fold(Canvas& c, vec2 a, vec2 b, vec2 e, double w, Rgba col) { taper(c, a, b, e, 0.6, w, 0.4, col); }
static void trousers(Canvas& c, double y, const char* col) { c.fillStyle(Rgba(col)); c.fillRect(-150, y, 300, 200); penStroke(c, {{-90, y - 1}, {0, y + 1.5}, {90, y}}, Rgba(INK), 4.2, 0.7); }

/** Teal zip jacket, collar open over a cream tee. */
static void tealJacket(Canvas& c, const Body& b, double yaw) {
  const Rgba seam("#0c5458"), dark("#127a7c"), deep("#0e6468"), light("#3cc0b8"), ink(INK); const double h = b.h, x = front(yaw), hem = h * 0.8, end = h * 0.9;
  weave(c, b, deep, light, 3); trousers(c, end, "#2c3148");
  c.fillStyle(dark); c.fillRect(-150, hem, 300, end - hem); for (int i = -14; i < 15; i++) { double u = i * 8 + x * 0.6; line(c, {{u, hem + 3}, {u * 0.98, end - 2}}, rgba(seam, 0.5), 1.5, false); } penStroke(c, {{-80, hem - 1}, {0, hem + 2}, {80, hem - 1}}, seam, 2.4, 0.8);
  // raglan seams, from the collar to under the arms
  penStroke(c, {{x - 30, 4}, {x * 0.5 - 40, 36}, {-b.wm - 2, 74}}, rgba(seam, 0.85), 2.1); penStroke(c, {{x + 30, 4}, {x * 0.5 + 40, 36}, {b.wm + 2, 74}}, rgba(seam, 0.85), 2.1);
  // folds: where the elbow pushes and above the band
  fold(c, {-b.wm - 2, 88}, {-b.wm + 16, 96}, {-b.wm + 34, 94}, 3.6, rgba(deep, 0.8)); fold(c, {-b.wm - 2, 98}, {-b.wm + 10, 108}, {-b.wm + 22, 108}, 3, rgba(deep, 0.7)); fold(c, {b.wm + 2, 92}, {b.wm - 14, 101}, {b.wm - 32, 99}, 3.6, rgba(deep, 0.8)); fold(c, {b.wm + 2, 103}, {b.wm - 9, 112}, {b.wm - 20, 112}, 3, rgba(deep, 0.7));
  fold(c, {x * 0.9 - 7, hem - 3}, {x * 0.9 - 12, hem - 14}, {x * 0.9 - 9, hem - 28}, 3, rgba(deep, 0.7)); fold(c, {x * 0.9 + 9, hem - 3}, {x * 0.9 + 15, hem - 11}, {x * 0.9 + 13, hem - 22}, 3, rgba(deep, 0.7));
  // pockets: slanted openings low, a zipped one on the chest
  for (int s : {-1, 1}) { double px = x * 0.8 + s * 34; penStroke(c, {{px - s * 5, hem - 46}, {px + s * 1.5, hem - 30}, {px + s * 6, hem - 13}}, seam, 4.4, 0.35); penStroke(c, {{px - s * 7.4, hem - 44}, {px + s * 3.4, hem - 13}}, rgba(light, 0.75), 1.3, 0.2); }
  { double px = x * 0.85 + 31; penStroke(c, {{px - 12, 66.6}, {px + 11, 61.6}}, seam, 4.6, 0.6); line(c, {{px - 10, 65.2}, {px + 9, 61}}, Rgba("#d7dde0"), 1.3, false); line(c, {{px + 10, 62}, {px + 11, 72}}, Rgba("#f08a3c"), 3.4, false); }
  // zip down the front
  double zx = x * 0.9; penStroke(c, {{x, 52}, {zx, hem}, {zx, end}}, seam, 5.8, 0.8); c.setLineDash({2.6, 2.6}); line(c, {{x, 54}, {zx, hem}, {zx, end}}, Rgba("#dfe4e6"), 3); c.setLineDash({});
  // tee in the open collar, then the two collar flaps
  piece(c, [&] { poly(c, {{x - 27, -20}, {x + 27, -20}, {x + 1, 58}, {x - 1, 58}}); }, Rgba("#f7efdd"), ink, 1, 1); penStroke(c, {{x - 22, 6}, {x, 23}, {x + 22, 6}}, Rgba("#cdbf9f"), 2.6);
  for (int s : {-1, 1}) { Pts f{{x + s * 24, -20, 1}, {x + s * 42, -16, 1}, {x + s * 40, 14}, {x + s * 28, 44, 1}, {x + s * 2.5, 59, 1}, {x + s * 13, 24}}; piece(c, [&] { curve(c, f); }, Rgba("#1c9b99"), Rgba("#123a40"), 1.1, 2.6); penStroke(c, {{x + s * 36, -8}, {x + s * 34, 14}, {x + s * 25, 36}}, rgba(light, 0.6), 1.7, 0.1); }
  line(c, {{zx - 1, 60}, {zx - 2, 74}}, ink, 6, false); line(c, {{zx - 1, 61}, {zx - 2, 73}}, Rgba("#f08a3c"), 3.2, false);                                          // orange pull
}
/** Long coral coat with a wide scarf. */
static void coralCoat(Canvas& c, const Body& b, double yaw) {
  const Rgba seam("#8e2f33"), ink(INK); const double h = b.h, x = front(yaw); weave(c, b, seam, Rgba("#ff9d8c"), 5, 1.3); penStroke(c, {{x + 7, 30}, {x + 8.5, h * 0.5}, {x + 9, h}}, seam, 3, 0.7); for (int i = 0; i < 3; i++) for (int s : {-1, 1}) button(c, x + s * 13 + 2, h * (0.4 + i * 0.15), 4.4, Rgba("#f6dfb4"));
  for (int s : {-1, 1}) { piece(c, [&] { c.beginPath(); c.roundRect(x * 0.8 + s * 36 - 14, h * 0.62, 28, 9, 3); }, Rgba("#dd5a54"), seam, 0.7, 1.4); } penStroke(c, {{-80, h * 0.55}, {-b.wm + 26, h * 0.52}}, rgba(seam, 0.7), 2.6, 0.2); penStroke(c, {{80, h * 0.5}, {b.wm - 20, h * 0.47}}, rgba(seam, 0.7), 2.6, 0.2);
  Pts w{{-60, -20, 1}, {60, -20, 1}, {50, 24}, {x + 14, 40}, {x - 20, 38}, {-52, 20}}; piece(c, [&] { curve(c, w); }, Rgba("#f2b53c"), ink, 1.3, 3); penStroke(c, {{-46, 8}, {x, 24}, {48, 6}}, Rgba("#b9791c"), 2.4, 0.2); piece(c, [&] { poly(c, {{x - 26, 34}, {x - 4, 38}, {x - 8, 92}, {x - 30, 88}}); }, Rgba("#f2b53c"), ink, 1.2, 2.6); for (int i = 0; i < 3; i++) line(c, {{x - 26 + i * 7, 79}, {x - 27 + i * 7, 90}}, Rgba("#b9791c"), 2.2, false);
}
/** Mustard cardigan over a shirt with a bow tie. */
static void cardigan(Canvas& c, const Body& b, double yaw) {
  const Rgba seam("#7a5210"), ink(INK); const double h = b.h, x = front(yaw); trousers(c, h * 0.9, "#4a4038"); for (int i = -10; i < 11; i++) { double u = i * 12 + x * 0.6; line(c, {{u * 0.86, 0}, {u, h * 0.8}}, rgba(seam, 0.24), i % 2 ? 1.2 : 2.0); } c.fillStyle(Rgba("#c78f22")); c.fillRect(-150, h * 0.81, 300, h * 0.09); penStroke(c, {{-90, h * 0.81}, {0, h * 0.815}, {90, h * 0.81}}, seam, 2.2, 0.8);
  piece(c, [&] { poly(c, {{x - 28, -20}, {x + 28, -20}, {x + 2, h * 0.46}, {x - 2, h * 0.46}}); }, Rgba("#e9eef6"), ink, 1.1, 1.4); penStroke(c, {{x, h * 0.46}, {x + 0.6, h * 0.7}, {x, h * 0.9}}, seam, 2.8, 0.6); for (int i = 0; i < 3; i++) button(c, x + 7, h * (0.53 + i * 0.11), 4.2, Rgba("#7a4d24"));
  for (int s : {-1, 1}) { piece(c, [&] { curve(c, {{x, 26, 1}, {x + s * 20, 15, 1}, {x + s * 21, 37, 1}}); }, Rgba("#b8342f"), ink, 1.2, 2.2); } piece(c, [&] { c.beginPath(); c.ellipse(x, 26, 5, 5.4, 0, 0, 2 * PI); }, Rgba("#c63f38"), ink, 1.1, 1.6);
}
/** Cream shirt with navy stripes and a small collar. */
static void stripedShirt(Canvas& c, const Body& b, double yaw) {
  const Rgba ink(INK); const double h = b.h, x = front(yaw); for (int i = 0; i < 6; i++) { double y = h * (0.2 + i * 0.125); line(c, {{-100, y - 5}, {x * 0.4, y + 3}, {100, y - 5}}, Rgba("#2f4a86"), 9.5); } trousers(c, h * 0.9, "#3a3f55");
  for (int s : {-1, 1}) { piece(c, [&] { curve(c, {{x, 14, 1}, {x + s * 32, -18, 1}, {x + s * 38, 14, 1}, {x + s * 16, 36, 1}}); }, Rgba("#f7efdf"), ink, 1.1, 2.4); } penStroke(c, {{x, 14}, {x + 0.5, 36}, {x, 58}}, ink, 2.6, 0.3); button(c, x + 6, 42, 2.8, Rgba("#d8cdb4"));
}

// ------------------------------------------------------------------ hair
/** Copper hair with short sides and a quiff that sweeps to the picture's right. */
static Hair quiff() {
  Hair h; h.on = true; h.col = "#b4552a"; h.dark = "#6e2f18"; h.hi = "#d9783a"; h.volume = 3; h.top = 3;
  h.line = {{-175, 58}, {-140, 54}, {-114, 46}, {-96, 37}, {-82, 27}, {-73, 12}, {-66, -14}, {-58, -44}, {-36, -61}, {-8, -67}, {22, -71}, {44, -68}, {58, -48}, {66, -14}, {73, 12}, {82, 27}, {96, 37}, {114, 46}, {140, 54}, {175, 58}};
  // the quiff: its lower edge lies just over the hairline. Two depths per point (turned left, turned right) keep the crest leaning forward over the forehead from either side
  Lock q; q.sway = 1; q.p = {{-68, -49, 60, 1, 34}, {-79, -84, 62, 0, -14}, {-52, -119, 58, 0, 0}, {-6, -142, 44, 0, 22}, {44, -146, 18, 0, 44}, {82, -128, -6, 1, 56}, {70, -118, 4, 0, 58}, {95, -104, -4, 1, 54}, {79, -84, 22, 0, 60}, {72, -54, 50, 1, 60}, {44, -67, 72, 0, 74}, {4, -63, 88, 0, 88}, {-36, -58, 80, 0, 66}};
  q.shine = {{-56, -92, 60, 0, 4}, {-22, -121, 48, 0, 20}, {28, -135, 26, 0, 40}, {54, -132, 12, 0, 46}, {20, -120, 40, 0, 44}, {-22, -103, 58, 0, 26}};
  q.strands = {{{-56, -66, 66, 0, 40}, {-26, -102, 58, 0, 30}, {36, -121, 34, 0, 46}}, {{-26, -66, 82, 0, 66}, {8, -94, 66, 0, 58}, {64, -106, 24, 0, 58}}, {{16, -72, 86, 0, 84}, {38, -87, 66, 0, 70}, {66, -90, 36, 0, 62}}}; h.locks.push_back(q);
  h.strands = {{{-80, -30, 0}, {-86, -8, 0}, {-88, 10, 0}}, {{80, -30, 0}, {86, -8, 0}, {88, 10, 0}}, {{-104, -52, 0}, {-112, -20, 0}, {-120, 14, 0}}, {{104, -52, 0}, {112, -20, 0}, {120, 14, 0}}}; return h;
}
/** Dark bob with a full fringe. */
static Hair bob() {
  Hair h; h.on = true; h.col = "#3f3552"; h.dark = "#231c33"; h.hi = "#6a5c8c"; h.volume = 9; h.top = 7;
  h.line = {{-175, 96}, {-120, 96}, {-84, 92}, {-60, 84, 1}, {-56, 40}, {-54, -6}, {-50, -34, 1}, {-28, -38}, {0, -36}, {28, -39}, {50, -34, 1}, {54, -6}, {56, 40}, {60, 84, 1}, {84, 92}, {120, 96}, {175, 96}};
  Lock b; b.behind = true; b.p = {{-100, -20, 0}, {-60, -60, -30}, {60, -60, -30}, {100, -20, 0}, {112, 46, -10}, {108, 92, -20, 1}, {60, 102, -50}, {0, 104, -60}, {-60, 102, -50}, {-108, 92, -20, 1}, {-112, 46, -10}}; h.locks.push_back(b);
  h.strands = {{{-34, -100, 0}, {-32, -70, 0}, {-30, -44, 0}}, {{-10, -102, 0}, {-8, -70, 0}, {-8, -44, 0}}, {{16, -102, 0}, {14, -70, 0}, {12, -44, 0}}, {{38, -98, 0}, {34, -70, 0}, {32, -46, 0}}, {{-78, -20, 0}, {-80, 30, 0}, {-78, 74, 0}}, {{78, -20, 0}, {80, 30, 0}, {78, 74, 0}}}; return h;
}
/** Tight dark curls. */
static Hair curls() {
  Hair h; h.on = true; h.col = "#4c352c"; h.dark = "#2a1b18"; h.hi = "#775243"; h.volume = 10; h.top = 14; h.bumps = 17; h.bump = 9;
  h.line = {{-175, 56}, {-130, 50}, {-104, 26}, {-94, 16, 1}, {-78, 18, 1}, {-70, -14}, {-60, -40}, {-46, -40}, {-38, -56}, {-22, -50}, {-10, -62}, {8, -52}, {22, -62}, {38, -50}, {50, -52}, {62, -36}, {70, -14}, {78, 18, 1}, {94, 16, 1}, {104, 26}, {130, 50}, {175, 56}};
  rng r(5); for (int i = 0; i < 40; i++) { double lon = -156 + (i % 10) * 34 + (i / 10 % 2) * 17 + r() * 8, y = -92 + (i / 10) * 30 + r() * 8, a0 = r() * 6; if (std::fabs(lon) < 74 && y > -58) continue; std::vector<P3> s; for (int k = 0; k <= 5; k++) { double a = a0 + k * 0.75; s.push_back({lon + std::cos(a) * 6, y + std::sin(a) * 6, 0}); } h.strands.push_back(s); }
  // close up
  h.ragged = 5;
  /** One curl drawn flat on the head at (longitude, latitude): a hook that rolls in. a0: where the pen lands, turns: how far it goes round (negative = the other way). */
  auto hook = [](double lon, double lat, double r, double a0, double turns, double in, double lift) { std::vector<P3> s; const double L = rad(lon), B = rad(lat), R = 104; const vec3 C{R * std::cos(B) * std::sin(L), -R * std::sin(B), R * std::cos(B) * std::cos(L)}, X{std::cos(L), 0, -std::sin(L)}, Y{std::sin(B) * std::sin(L), std::cos(B), std::sin(B) * std::cos(L)};
    for (int k = 0; k <= 12; k++) { double u = k / 12.0, a = a0 + turns * 2 * PI * u, q = r * 1.25 * lerp(1, in, u) + lift; vec3 p = C + X * (std::cos(a) * q) + Y * (std::sin(a) * q * 0.86); s.push_back({p.x, p.y, p.z}); } return s; };
  const double at[][5] = {{-46, 47, 15, 2.6, 0.62}, {-16, 56, 17, 3.4, 0.66}, {20, 49, 15, -0.4, -0.62}, {49, 55, 16, 0, -0.6}, {-74, 40, 14, 2.8, 0.6}, {80, 34, 15, 0.2, -0.62}, {2, 80, 15, 3, 0.55}, {-100, 14, 14, 2.6, 0.6}, {104, 6, 14, 0.4, -0.6}, {-118, 44, 16, 2.8, 0.6}, {122, 42, 16, 0.2, -0.6}, {-140, 4, 16, 2.6, 0.6}, {146, 6, 16, 0.4, -0.6}, {180, 34, 18, 3, 0.6}};   // few and big, like the strokes in the house style
  for (auto& c : at) { h.closeStrands.push_back(hook(c[0], c[1], c[2], c[3], c[4], 0.4, 0)); h.closeShine.push_back(hook(c[0], c[1], c[2], c[4] > 0 ? 3.6 : -0.45, c[4] > 0 ? 0.26 : -0.26, 1, 6)); }
  return h;
}

// ------------------------------------------------------------------ extras on the head
static void moustache(Canvas& c, double yaw, double pitch) {
  vec3 p = onHead(0, 42, yaw, pitch); double k = clamp(p.z / 106, 0.2, 1.0); at(c, {.x = p.x, .y = p.y, .sx = k, .sy = 1}, [&] {
    for (int s : {-1, 1}) { curve(c, {{0, -7, 1}, {s * 16.0, -11}, {s * 34.0, -2}, {s * 44.0, 9, 1}, {s * 26.0, 13}, {s * 8.0, 9}, {0, 3, 1}}); paint(c, bothInk(Rgba("#e3dfe2"), Rgba(INK), 5)); line(c, {{s * 9.0, -2}, {s * 20.0, 0}, {s * 32.0, 6}}, Rgba("#a49dab"), 2); } });
}
/** White hair over the ears of a bald head. */
static void tufts(Canvas& c, double yaw, double pitch) {
  for (int s : {-1, 1}) { vec3 p = turnHead({s * 98.0, -6, 8}, yaw, pitch); if (p.z < -46) continue; double w = 0.55 + 0.45 * std::fabs(p.z) / 100; at(c, {.x = p.x, .y = p.y, .sx = s * w, .sy = 1}, [&] {
    Pts t{{-14, -30, 1}, {6, -36}, {16, -22}, {24, -8}, {17, 6}, {18, 22}, {4, 30}, {-10, 24, 1}, {-6, 4}, {-12, -10}}; curve(c, t); paint(c, bothInk(Rgba("#dcd8de"), Rgba(INK), 2 * THIN)); curve(c, t); paint(c, fillInk(Rgba("#dcd8de"))); line(c, {{-4, -20}, {8, -14}, {6, 2}}, Rgba("#a49dab"), 2.6); line(c, {{4, 4}, {8, 14}, {0, 22}}, Rgba("#a49dab"), 2.6); }); }
}
static void earrings(Canvas& c, double yaw, double pitch) { for (int s : {-1, 1}) { vec3 p = turnHead({s * 90.0, 60, 34}, yaw, pitch); if (p.z > 10) ell(c, p.x, p.y, 6, 8, 0, bothInk(Rgba("#f6c33c"), Rgba(INK), 3.4)); } }

/** A straw boater: a round brim, a flat round crown with a ribbon. Drawn as the solid it is (discs become ellipses), so it is a whole hat from every side. Origin = middle of the head it sits on. */
void drawHat(Canvas& c, double yaw, const Light& L, double tumble) {
  const Rgba ink(INK), straw("#f0d497"), brimCol("#e9c987"), weaveCol("rgba(168,124,60,.5)"), red("#b8342f"); const double E = rad(tumble), k = std::sin(E), up = std::cos(E), flat = std::max(0.035, std::fabs(k)), x0 = yaw * 7, y0 = -66, BRIM = 126, FOOT = 69, TOP = 64, TALL = 64; const bool left = std::cos(rad(L.ang)) < 0;
  /** The hat at height h over the brim is a circle; f: which half of it, +1 the near one (low when we look from above). */
  auto level = [&](double h) { return y0 - h * up; }; auto wide = [&](double h) { return lerp(FOOT, TOP, h / TALL) - 9 * std::pow(clamp((h - TALL + 14) / 14), 2.2); };      // the upper edge is rounded off
  const double near = k * up >= 0 ? 1 : -1; auto ring = [&](double h, double r, const Ink& i) { ell(c, x0, level(h), r, r * flat, 0, i); };
  auto wall = [&](double h0, double h1) { Pts p; const int n = 28; for (int i = 0; i <= n; i++) { double a = PI * i / n; p.push_back({x0 - std::cos(a) * wide(h0), level(h0) + near * std::sin(a) * wide(h0) * flat}); } for (int i = 0; i <= 8; i++) { double h = lerp(h0, h1, i / 8.0); p.push_back({x0 + wide(h), level(h)}); } for (int i = n; i >= 0; i--) { double a = PI * i / n; p.push_back({x0 - std::cos(a) * wide(h1), level(h1) + near * std::sin(a) * wide(h1) * flat}); } for (int i = 8; i >= 0; i--) { double h = lerp(h0, h1, i / 8.0); p.push_back({x0 - wide(h), level(h)}); } poly(c, p); };
  auto shade = [&] { Gradient g = c.createLinearGradient(left ? x0 + 74 : x0 - 74, 0, left ? x0 - 78 : x0 + 78, 0); g.addColorStop(0, "rgba(255,250,225,.35)").addColorStop(0.45, "rgba(120,80,60,0)").addColorStop(1, "rgba(84,58,96,.5)"); c.fillStyle(Paint(g)); c.fill(); };
  auto brim = [&] { for (double d : {5.0, 2.5, 0.0}) ell(c, x0, y0 + d, BRIM, BRIM * flat, 0, bothInk(ink, ink, 2 * THIN)); ring(0, BRIM, fillInk(brimCol)); for (int i = 1; i < 4; i++) ring(0, BRIM - i * 15, strokeInk(weaveCol, 1.8)); };
  auto crown = [&] {
    for (double h = 0; h <= TALL; h += 2) ring(h, wide(h), bothInk(ink, ink, 2 * THIN)); for (double h = 0; h <= TALL; h += 1) ring(h, wide(h), fillInk(straw));                                          // the solid: a stack of discs, so its outline is always right
    if (std::fabs(up) < 0.08) return; wall(0, TALL); shade(); auto front = [&](double h, Rgba col, double w) { Pts p; for (int i = 0; i <= 28; i++) { double a = PI * i / 28; p.push_back({x0 - std::cos(a) * wide(h), level(h) + near * std::sin(a) * wide(h) * flat}); } line(c, p, col, w); };       // the side of the crown we can see
    for (double h : {34.0, 43.0, 52.0}) front(h, weaveCol, 1.8); wall(3, 25); paint(c, fillInk(red)); wall(3, 25); shade(); for (double h : {3.0, 25.0}) front(h, ink, 2.4);
  };
  if (k >= 0) {                                                                                         // from above: brim, crown, and the flat oval top nearest to us
    brim(); crown(); const double t = TALL - 3; ring(t, wide(t) - 1, bothInk(Rgba("#f7e0a8"), rgba(ink, 0.55), 2)); for (double q : {0.72, 0.44}) if (flat > 0.12) ring(t, wide(t) * q, strokeInk(weaveCol, 1.8));
  } else {                                                                                              // from below: the crown behind, the brim, and the hollow in it
    crown(); brim(); ring(0, FOOT - 3, bothInk(Rgba("#7a4f3a"), ink, 5)); ell(c, x0, y0, FOOT - 5, (FOOT - 5) * flat, 0, {}); clipped(c, [&] { ell(c, x0, level(TALL * 0.8), TOP - 6, (TOP - 6) * flat, 0, bothInk(Rgba("#a9794f"), Rgba("#5b382b"), 3)); ell(c, x0, y0, FOOT - 5, (FOOT - 5) * flat, 0, strokeInk(Rgba("#e6dcc8"), 9)); });      // sweat band, and the inside of the top
  }
}

// ------------------------------------------------------------------ the cast
static const std::map<std::string, Cast>& cast() {
  static const std::map<std::string, Cast> lib = [] {
    std::map<std::string, Cast> m; auto add = [&](Cast c) { m[c.name] = std::move(c); };
    { Cast c; c.name = "max"; c.body = {.wt = 56, .wm = 62, .wb = 65, .h = 182, .col = "#1fa5a1"}; c.hair = quiff(); c.glasses.on = true; c.eyeX = 34; c.eyeY = 4; c.eyeS = 1.12; c.browY = -14; c.mouthY = 8; c.legs = 256; c.cut = {{{1.9, -12}, {1.9, 30}, {1.4, 12}, {1.7, -20}, {0.9, 9}}}; c.outfit = tealJacket; add(c); }
    { Cast c; c.name = "ivy"; c.body = {.wt = 48, .wm = 62, .wb = 76, .h = 236, .cr = 0.8, .ch = 0.08, .col = "#e8625a"}; c.hair = bob(); c.legs = 210; c.outfit = coralCoat; c.extra = earrings; c.eyeY = 2; c.browTop = -33; add(c); }
    { Cast c; c.name = "gus"; c.body = {.wt = 60, .wm = 80, .wb = 84, .h = 190, .cr = 0.64, .ch = 0.18, .col = "#dfa632"}; c.legs = 226; c.h = 0.94; c.cut = {{{1.9, -28}, {2.6, -15}, {1.2, -25}, {1.8, 27}, {0.9, -20}}}; c.outfit = cardigan; c.extra = [](Canvas& k, double y, double p) { tufts(k, y, p); moustache(k, y, p); }; c.mouthY = 11; c.browY = -4; add(c); }
    { Cast c; c.name = "leo"; c.body = {.wt = 58, .wm = 64, .wb = 66, .h = 186, .col = "#f3ead8"}; c.hair = curls(); c.legs = 260; c.cut = {{{2.2, 3}, {2.0, 20}, {1.6, 8}, {1.4, -30}, {0.8, 4}}}; c.outfit = stripedShirt; add(c); }
    return m;
  }();
  return lib;
}
const Cast& castOf(const std::string& name) { auto it = cast().find(name); if (it != cast().end()) return it->second; std::string s; for (auto& q : cast()) s += (s.empty() ? "" : ", ") + q.first; throw std::runtime_error("nobody called '" + name + "'. Have: " + s); }
std::vector<std::string> castNames() { std::vector<std::string> r; for (auto& q : cast()) r.push_back(q.first); return r; }
}  // namespace rk::people
