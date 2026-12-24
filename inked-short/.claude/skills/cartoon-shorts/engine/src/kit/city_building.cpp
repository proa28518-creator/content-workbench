// Brick fronts with real window reveals, cornices, shop fronts with awnings, whole buildings, towers.
#include "city_parts.h"

namespace rk {
using namespace city;

N wall(double x0, double x1, double y0, double y1, double z, const std::vector<std::array<double, 4>>& holes, double depth, Mat m) {
  Shape s = Shape::rect(x0, y0, x1, y1); for (auto& h : holes) s.hole({{h[0], h[1]}, {h[0], h[3]}, {h[2], h[3]}, {h[2], h[1]}});
  return mesh(extrudeGeo(s, {.depth = depth}), m, {0, 0, z - depth});
}

namespace {
const std::string INK = "#1d1a20";
// ------------------------------------------------------------------ windows
/** Eight window pictures in one image, 4 x 2: blinds, curtains, dark glass, a plant, a cat. One material for every window of the city. */
constexpr int WIN_KINDS = 8;
Tex windowPaint() {
  static Tex t = tex(1536, 1536, [](Canvas& c) {
    const double W = 384, H = 768;
    for (int k = 0; k < WIN_KINDS; k++) {
      c.save(); c.translate((k % 4) * W, (k / 4) * H); c.beginPath(); c.rect(0, 0, W, H); c.clip();
      auto rect = [&](double x, double y, double w, double h, Paint f) { c.fillStyle(f); c.fillRect(x, y, w, h); };
      auto g = c.createLinearGradient(0, 0, W * 0.6, H); g.addColorStop(0, "#54708a"); g.addColorStop(0.5, "#3e5268"); g.addColorStop(1, "#2f3a50"); rect(0, 0, W, H, g);
      auto shine = [&](double x, double w, double a) { c.fillStyle(Rgba(0.86f, 0.92f, 1.f, (float)a)); c.beginPath(); c.moveTo(x + 190, 0); c.lineTo(x + 190 + w, 0); c.lineTo(x + w - 90, H); c.lineTo(x - 90, H); c.fill(); };
      auto blind = [&](double u, const char* col, const char* dark, bool slats) { rect(0, 0, W, H * u, col); if (slats) for (double y = 12; y < H * u; y += 17) rect(0, y, W, 3, dark); else rect(0, H * u - 22, W, 5, dark); rect(0, H * u - 7, W, 7, dark); if (u < 1) rect(W / 2 - 2, H * u, 4, 34, "#d8d2c4"); };
      auto curtain = [&](const char* col, const char* fold) { for (int s : {0, 1}) { c.fillStyle(col); c.beginPath(); double e = s ? W : 0, d = s ? -1 : 1; c.moveTo(e, 0); c.lineTo(e + d * 150, 0); c.quadraticCurveTo(e + d * 132, H * 0.5, e + d * 74, H * 0.72); c.lineTo(e + d * 96, H); c.lineTo(e, H); c.fill(); c.strokeStyle(fold); c.lineWidth(5); for (int i = 1; i < 4; i++) { c.beginPath(); c.moveTo(e + d * i * 36, 0); c.quadraticCurveTo(e + d * i * 32, H * 0.5, e + d * i * 20, H * 0.72); c.lineTo(e + d * i * 25, H); c.stroke(); } } rect(0, 0, W, 46, col); };
      if (k == 0) blind(1, "#c4bfb2", "#c3bcab", false);
      if (k == 1) { shine(40, 110, 0.34); shine(200, 40, 0.28); blind(0.5, "#c6c1b4", "#bdb6a6", false); }
      if (k == 2) { shine(-10, 150, 0.36); shine(190, 50, 0.3); }
      if (k == 3) { shine(120, 90, 0.3); blind(0.68, "#c9c4d2", "#a9a4b8", true); }
      if (k == 4) blind(1, "#b9b5c6", "#9c98ae", true);
      if (k == 5) {  // cat on the sill, looking down at the traffic
        rect(0, 0, W, H, "#4a5a72"); shine(60, 100, 0.22); blind(0.3, "#c4bfb2", "#c3bcab", false); c.fillStyle("#211c22"); c.beginPath(); c.moveTo(120, H); c.quadraticCurveTo(112, H - 190, 190, H - 206); c.quadraticCurveTo(262, H - 190, 262, H); c.fill(); c.beginPath(); c.arc(186, H - 232, 54, 0, 7); c.fill();
        for (int s : {-1, 1}) { c.beginPath(); c.moveTo(186 + s * 52, H - 236); c.lineTo(186 + s * 46, H - 316); c.lineTo(186 + s * 8, H - 278); c.fill(); } c.fillStyle("#e9d24a"); for (int s : {-1, 1}) { c.beginPath(); c.ellipse(186 + s * 21, H - 238, 9, 12, 0, 0, 7); c.fill(); }
      }
      if (k == 6) { rect(0, 0, W, H, "#6b5a52"); shine(90, 90, 0.2); curtain("#e6ddca", "#c9bda6"); }
      if (k == 7) {  // plant
        shine(-20, 120, 0.3); blind(0.26, "#c4bfb2", "#c3bcab", false); rect(120, H - 100, 130, 100, "#b4553a"); rect(110, H - 112, 150, 24, "#c96a48"); rng r(8); for (int i = 0; i < 26; i++) { double a = -PI / 2 + (r() - 0.5) * 2.3, l = 90 + r() * 130; taper(c, {185, H - 108}, {185 + std::cos(a) * l * 0.6, H - 108 + std::sin(a) * l * 0.9}, {185 + std::cos(a) * l * 1.1, H - 108 + std::sin(a) * l}, 6, 26, 2, r() < 0.5 ? "#5f9a2c" : "#3c7426"); }
      }
      // shade the reveal throws on the glass: top and one side
      rect(0, 0, W, 44, "rgba(26,18,44,.30)"); rect(0, 0, 26, H, "rgba(26,18,44,.22)"); c.restore();
    }
  });
  return t;
}
Mat windowMat() { return surf("#b8b8bc", {.pattern = Pat::None, .rough = 0.35, .map = windowPaint(), .env = 0.10, .key = "win"}); }
void pane(Bag& b, double l, double r, double y0, double y1, double z, int kind) {
  kind %= WIN_KINDS; double u = (kind % 4) / 4.0, v = kind < 4 ? 0.5 : 0, e = 0.002; quadUV(b[windowMat()], {l, y0, z}, {r, y0, z}, {r, y1, z}, {l, y1, z}, {u + e, v + e}, {u + 0.25 - e, v + 0.5 - e});
}
/** Outline of a window opening: up the right side, over the top (flat, or a shallow arch of height rise), down the left. grow = offset outward. */
std::vector<vec2> opening(double l, double r, double b, double t, double rise, double grow, int n = 10) {
  std::vector<vec2> p{{r + grow, b}}; if (rise <= 0) { p.push_back({r + grow, t + grow}); p.push_back({l - grow, t + grow}); }
  else for (int i = 0; i <= n; i++) { double u = 1 - 2.0 * i / n; p.push_back({lerp(l - grow, r + grow, (u + 1) / 2), t - rise * u * u + grow}); }
  p.push_back({l - grow, b}); return p;
}
/** Band between two outlines of equal length, from z0 up to z1, with its edges. */
void band(Geometry& g, const std::vector<vec2>& in, const std::vector<vec2>& out, double z0, double z1) {
  for (size_t i = 0; i + 1 < in.size(); i++) {
    vec2 a = in[i], b = in[i + 1], c = out[i + 1], d = out[i]; if (length(d - c) < 1e-6) continue;
    quadUV(g, {a.x, a.y, z1}, {d.x, d.y, z1}, {c.x, c.y, z1}, {b.x, b.y, z1}); quadUV(g, {d.x, d.y, z1}, {d.x, d.y, z0}, {c.x, c.y, z0}, {c.x, c.y, z1}); quadUV(g, {a.x, a.y, z0}, {a.x, a.y, z1}, {b.x, b.y, z1}, {b.x, b.y, z0});
  }
  for (size_t i : {(size_t)0, in.size() - 1}) quadUV(g, {std::min(in[i].x, out[i].x), in[i].y, z0}, {std::max(in[i].x, out[i].x), in[i].y, z0}, {std::max(in[i].x, out[i].x), in[i].y, z1}, {std::min(in[i].x, out[i].x), in[i].y, z1});  // feet
}
/** Wall cell with one opening, front at z = 0, reveals going back by depth. */
void cell(Geometry& g, double x0, double x1, double y0, double y1, double l, double r, double b, double t, double rise, double depth) {
  auto Q = [&](double ax, double ay, double bx, double by) { if (bx - ax > 1e-6 && by - ay > 1e-6) quadUV(g, {ax, ay, 0}, {bx, ay, 0}, {bx, by, 0}, {ax, by, 0}); };
  Q(x0, y0, l, y1); Q(r, y0, x1, y1); Q(l, y0, r, b); auto o = opening(l, r, b, t, rise, 0);
  for (size_t i = 0; i + 1 < o.size(); i++) { vec2 a = o[i], c = o[i + 1]; if (a.x - c.x > 1e-6) quadUV(g, {c.x, c.y, 0}, {a.x, a.y, 0}, {a.x, y1, 0}, {c.x, y1, 0}); quadUV(g, {a.x, a.y, -depth}, {a.x, a.y, 0}, {c.x, c.y, 0}, {c.x, c.y, -depth}); }
  quadUV(g, {l, b, 0}, {r, b, 0}, {r, b, -depth}, {l, b, -depth});
}
/** Frame, sash bars and glass inside an opening. */
void sash(Bag& b, double l, double r, double y, double t, double rise, int kind, bool cross) {
  Mat ink = flat(INK); Geometry& f = b[ink]; double z = -0.15; pane(b, l, r, y, t, z - 0.03, kind);
  band(f, opening(l, r, y, t, rise, -0.055), opening(l, r, y, t, rise, 0.01), z - 0.04, z + 0.03); slabInto(f, {l, y, z - 0.04}, {r, y + 0.06, z + 0.03});
  double m = y + (t - y) * 0.5; slabInto(f, {l, m - 0.03, z - 0.04}, {r, m + 0.03, z + 0.045}); if (cross) slabInto(f, {(l + r) / 2 - 0.016, y, z - 0.04}, {(l + r) / 2 + 0.016, m, z + 0.015});
}
/** One window with its stone. style as in FrontOpt::windows. */
void window(Bag& b, const Mat& stone, double cx, double y, double w, double h, int style, int kind) {
  double l = cx - w / 2, r = cx + w / 2, t = y + h; Geometry& s = b[stone]; double rise = style == 0 ? 0.2 : 0;
  slabInto(s, {l - 0.14, y - 0.14, -0.1}, {r + 0.14, y, 0.13}); slabInto(s, {l - 0.08, y - 0.21, 0}, {r + 0.08, y - 0.14, 0.07});
  if (style == 0) { auto in = opening(l, r, t - 0.42, t, rise, 0.0), out = opening(l, r, t - 0.42, t, rise, 0.17); band(s, in, out, -0.02, 0.09); for (double x : {l - 0.17, r - 0.03}) slabInto(s, {x, t - 0.5, 0}, {x + 0.2, t - 0.4, 0.12}); sash(b, l, r, y, t, rise, kind, false); }
  if (style == 1) { slabInto(s, {l - 0.14, t, -0.02}, {r + 0.14, t + 0.24, 0.07}); quadUV(s, {cx - 0.10, t - 0.03, 0.13}, {cx + 0.10, t - 0.03, 0.13}, {cx + 0.15, t + 0.31, 0.13}, {cx - 0.15, t + 0.31, 0.13}); slabInto(s, {cx - 0.10, t - 0.03, 0}, {cx + 0.10, t + 0.31, 0.128}); sash(b, l, r, y, t, 0, kind, true); }
  if (style == 2) { double m = 0.09; slabInto(s, {l - 0.12, t, -0.02}, {r + 0.12, t + 0.2, 0.08}); slabInto(s, {cx - m, y, -0.18}, {cx + m, t, 0.03}); sash(b, l, cx - m, y, t, 0, kind, false); sash(b, cx + m, r, y, t, 0, kind + 3, false); }
  if (style == 3) { slabInto(s, {l - 0.1, t, -0.02}, {r + 0.1, t + 0.16, 0.04}); sash(b, l, r, y, t, 0, kind, false); }
}
// ------------------------------------------------------------------ cornices
void cornice(Bag& b, const FrontOpt& o, const Mat& stone) {
  double h = o.height(), w = o.w; Geometry& s = b[stone]; Mat under = flat("#6f5a45");
  if (o.top == 0) {
    slabInto(s, {-0.06, h - 0.95, 0}, {w + 0.06, h - 0.82, 0.1}); slabInto(s, {-0.05, h - 0.42, 0}, {w + 0.05, h - 0.30, 0.16}); slabInto(b[under], {-0.55, h - 0.30, -0.4}, {w + 0.55, h - 0.24, 0.62}); slabInto(s, {-0.62, h - 0.24, -0.45}, {w + 0.62, h - 0.06, 0.70}); slabInto(s, {-0.70, h - 0.06, -0.5}, {w + 0.70, h + 0.08, 0.80});
    int n = std::max(3, (int)std::round(w / 1.45)); for (int i = 0; i <= n; i++) { double x = lerp(0.12, w - 0.12, (double)i / n); slabInto(s, {x - 0.09, h - 0.62, 0}, {x + 0.09, h - 0.30, 0.42}); slabInto(s, {x - 0.09, h - 0.80, 0}, {x + 0.09, h - 0.62, 0.22}); }
  } else if (o.top == 1) {
    slabInto(s, {-0.05, h - 1.0, 0}, {w + 0.05, h - 0.86, 0.09}); slabInto(s, {-0.15, h - 0.45, -0.1}, {w + 0.15, h - 0.28, 0.24}); slabInto(s, {-0.3, h - 0.28, -0.2}, {w + 0.3, h - 0.12, 0.4}); slabInto(s, {-0.42, h - 0.12, -0.3}, {w + 0.42, h + 0.06, 0.54});
    for (double x = 0.1; x < w - 0.1; x += 0.36) slabInto(s, {x, h - 0.6, 0}, {x + 0.18, h - 0.45, 0.17});
  } else {
    slabInto(s, {-0.08, h - 0.95, 0}, {w + 0.08, h - 0.78, 0.16}); slabInto(s, {-0.1, h - 0.10, -0.3}, {w + 0.1, h + 0.05, 0.12}); double a = w / 2 - 1.9, e = w / 2 + 1.9; Mat br = b.parts.front().first; slabInto(b[br], {a, h - 0.1, -0.28}, {e, h + 0.75, 0.02}); slabInto(s, {a - 0.12, h + 0.75, -0.32}, {e + 0.12, h + 0.92, 0.14}); slabInto(s, {w / 2 - 0.95, h + 0.05, 0}, {w / 2 + 0.95, h + 0.62, 0.08});
    for (double x : {0.25, w - 0.25}) { slabInto(s, {x - 0.3, h + 0.05, -0.35}, {x + 0.3, h + 0.35, 0.18}); b.add(stone, sphereGeo(0.24, 16, 10), {x, h + 0.56, -0.08}); }
  }
}
/** Iron balconies and stairs in front of bay columns c0 and c0 + 1. */
void fireEscape(Bag& b, double x0, double x1, double y0, double floorH, int floors) {
  Mat iron = metal("#26242b"), grate = surf("#3a3840", {.pattern = Pat::Grate, .w = 0.12, .h = 0.4, .side = Side::Double}); double out = 1.05; Geometry& g = b[iron];
  for (int f = 0; f < floors; f++) {
    double y = y0 + f * floorH; quadUV(b[grate], {x0, y, out}, {x1, y, out}, {x1, y, 0.02}, {x0, y, 0.02}); slabInto(g, {x0, y - 0.07, out - 0.03}, {x1, y + 0.01, out + 0.02}); for (double x : {x0, x1}) slabInto(g, {x - 0.025, y - 0.07, 0}, {x + 0.025, y + 0.01, out});
    for (double r : {0.5, 0.95}) { slabInto(g, {x0, y + r, out - 0.02}, {x1, y + r + 0.035, out + 0.015}); for (double x : {x0, x1}) slabInto(g, {x - 0.018, y + r, 0}, {x + 0.018, y + r + 0.035, out}); }
    for (double x = x0; x <= x1 + 0.01; x += (x1 - x0) / 14) slabInto(g, {x - 0.012, y, out - 0.012}, {x + 0.012, y + 0.95, out + 0.012}); for (double x : {x0, x1}) for (double z = 0.2; z < out; z += 0.28) slabInto(g, {x - 0.012, y, z - 0.012}, {x + 0.012, y + 0.95, z + 0.012});
    for (double x : {x0 + 0.3, x1 - 0.3}) b.add(iron, stick({x, y - 0.75, 0.02}, {x, y - 0.05, out - 0.1}, 0.022, 0.022, 6));
    if (f + 1 < floors) {  // stair up to the next balcony, zigzag
      bool right = f % 2; double a = right ? x1 - 0.5 : x0 + 0.5, e = right ? x0 + 0.9 : x1 - 0.9; for (double z : {0.42, 0.92}) { vec3 p{a, y, z}, q{e, y + floorH, z}; b.add(iron, stick(p, q, 0.03, 0.03, 6)); b.add(iron, stick(p + vec3{0, 0.8, 0}, q + vec3{0, 0.8, 0}, 0.018, 0.018, 6)); }
      int n = 13; for (int i = 1; i < n; i++) { double u = (double)i / n, x = lerp(a, e, u), yy = y + floorH * u; slabInto(g, {x - 0.1, yy - 0.012, 0.42}, {x + 0.1, yy + 0.012, 0.92}); }
    } else { for (double z : {0.45, 0.8}) slabInto(g, {x1 - 0.4, y, z}, {x1 - 0.36, y + 2.6, z + 0.03}); }
  }
  for (double x : {x0 + 0.35, x0 + 0.75}) slabInto(g, {x - 0.02, y0 - 1.7, out - 0.1}, {x + 0.02, y0, out - 0.06}); for (double y = y0 - 1.6; y < y0; y += 0.3) slabInto(g, {x0 + 0.35, y, out - 0.1}, {x0 + 0.75, y + 0.03, out - 0.06});
}
// ------------------------------------------------------------------ shops
/** What stands behind the shop glass: a lit room, shelves, goods in strong colours. */
Tex shopInside(int goods, int seed) {
  static std::map<int, Tex> T; Tex& t = T[goods * 10 + seed % 2]; if (t) return t;
  return t = tex(1024, 640, [&](Canvas& c) {
    rng r(goods * 77 + seed % 2 * 13 + 5); const double W = 1024, H = 640; auto rect = [&](double x, double y, double w, double h, Paint f) { c.fillStyle(f); c.fillRect(x, y, w, h); };
    const char* back[] = {"#8d6a4e", "#5b4a3f", "#6f8a78", "#8a8296", "#5a4668", "#6c7484"}; rect(0, 0, W, H, back[goods % 6]); auto g = c.createLinearGradient(0, 0, 0, H); g.addColorStop(0, "rgba(255,226,170,.42)"); g.addColorStop(0.5, "rgba(255,226,170,.10)"); g.addColorStop(1, "rgba(20,14,34,.55)"); rect(0, 0, W, H, g);
    for (int i = 0; i < 5; i++) { double x = 110 + i * 200; rect(x - 2, 0, 4, 66, "#2a2226"); c.fillStyle("#ffe9b0"); c.beginPath(); c.arc(x, 84, 24, 0, 7); c.fill(); }
    const std::vector<const char*> hue{"#d2402f", "#e9b72b", "#2f8f5b", "#3a6fc4", "#8a48a8", "#ece4d4", "#e07a2c", "#2aa3a0"};
    if (goods == 3) {  // clothes rail and dummies
      for (int k = 0; k < 2; k++) { rect(70 + k * 500, 210, 390, 9, "#20202a"); for (int i = 0; i < 12; i++) { double x = 84 + k * 500 + i * 31, h = 150 + r() * 80; c.fillStyle(hue[(int)(r() * 8)]); c.beginPath(); c.moveTo(x, 236); c.lineTo(x + 14, 220); c.lineTo(x + 30, 238); c.lineTo(x + 33, 236 + h); c.lineTo(x - 3, 236 + h); c.fill(); } }
      for (double x : {170.0, 520.0, 860.0}) { rect(x - 4, 480, 8, 150, "#20202a"); c.fillStyle(hue[(int)(r() * 8)]); c.beginPath(); c.moveTo(x - 58, 330); c.quadraticCurveTo(x, 292, x + 58, 330); c.lineTo(x + 40, 420); c.lineTo(x + 66, 560); c.lineTo(x - 66, 560); c.lineTo(x - 40, 420); c.fill(); c.fillStyle("#efe6da"); c.beginPath(); c.arc(x, 272, 32, 0, 7); c.fill(); }
    } else for (int row = 0; row < 3; row++) {
      double y = 236 + row * 134; for (double x = 40; x < W - 60;) {
        const char* f = hue[(int)(r() * 8)];
        if (goods == 0) { double w = 60 + r() * 50; c.fillStyle(r() < 0.5 ? "#c98238" : "#e0a95a"); c.beginPath(); c.ellipse(x + w / 2, y - 22, w / 2, 26, 0, 0, 7); c.fill(); c.strokeStyle("#8a4f20"); c.lineWidth(5); for (int q = 0; q < 3; q++) { c.beginPath(); c.moveTo(x + w * (0.3 + q * 0.2), y - 40); c.lineTo(x + w * (0.22 + q * 0.2), y - 12); c.stroke(); } x += w + 12; }
        else if (goods == 1) { double w = 14 + r() * 18, h = 62 + r() * 36; rect(x, y - h, w, h, f); rect(x, y - h + 12, w, 5, "rgba(255,255,255,.45)"); x += w + 2 + (r() < 0.08 ? 40 : 0); }
        else if (goods == 2) { double w = 74; rect(x + 14, y - 34, 46, 34, "#b4553a"); for (int q = 0; q < 16; q++) { double a = r() * 6.28, d = r() * 34; c.fillStyle(q < 7 ? "#4d8a2e" : f); c.beginPath(); c.arc(x + 37 + std::cos(a) * d, y - 62 + std::sin(a) * d * 0.8, q < 7 ? 15 : 9, 0, 7); c.fill(); } x += w + 10; }
        else if (goods == 4) { double w = 84; rect(x, y - w, w, w, f); c.fillStyle("#17151b"); c.beginPath(); c.arc(x + w / 2, y - w / 2, 32, 0, 7); c.fill(); c.fillStyle(hue[(int)(r() * 8)]); c.beginPath(); c.arc(x + w / 2, y - w / 2, 12, 0, 7); c.fill(); x += w + 14; }
        else { double w = 26 + r() * 40, h = 40 + r() * 56; rect(x, y - h, w, h, f); rect(x, y - h * 0.62, w, h * 0.26, "#f2ece0"); x += w + 10; }
      }
      rect(24, y, W - 48, 13, "#3b2a22"); rect(24, y + 13, W - 48, 16, "rgba(20,10,30,.35)");
    }
  });
}
Tex signPaint(const Shop& s, double w, double h) {  // shops of the same name share one picture
  static std::map<std::string, Tex> T; Tex& t = T[s.name + s.body + s.ink]; if (t) return t; int W = 1024, H = std::clamp((int)(1024 * h / w), 64, 512); return t = tex(W, H, [&](Canvas& c) {
    c.fillStyle(sunProof(s.body, 0.72)); c.fillRect(0, 0, W, H); double m = H * 0.09; c.strokeStyle(rgba(s.ink, 0.9)); c.lineWidth(H * 0.035); c.strokeRect(m, m, W - 2 * m, H - 2 * m);
    word(c, s.name, W / 2.0 + H * 0.03, H * 0.70 + H * 0.035, H * 0.60, W * 0.86, Rgba(0.08f, 0.05f, 0.09f, 0.75f), s.font); word(c, s.name, W / 2.0, H * 0.70, H * 0.60, W * 0.86, s.ink, s.font);
  });
}
/** Round hanging sign with a drawn icon. */
Tex iconPaint(int icon, const std::string& body, const std::string& ink) {
  return tex(256, 256, [&](Canvas& c) {
    c.fillStyle(INK); c.beginPath(); c.arc(128, 128, 127, 0, 7); c.fill(); c.fillStyle(ink); c.beginPath(); c.arc(128, 128, 114, 0, 7); c.fill(); c.fillStyle(body); c.beginPath(); c.arc(128, 128, 102, 0, 7); c.fill(); Paint k(ink); c.fillStyle(k); c.strokeStyle(k); c.lineCap("round"); c.lineJoin("round");
    if (icon == 1) { c.beginPath(); c.moveTo(74, 108); c.lineTo(162, 108); c.quadraticCurveTo(160, 176, 118, 178); c.quadraticCurveTo(76, 176, 74, 108); c.fill(); c.lineWidth(12); c.beginPath(); c.arc(166, 130, 20, -1.4, 1.6); c.stroke(); c.lineWidth(8); for (double x : {98.0, 122.0, 146.0}) { c.beginPath(); c.moveTo(x, 92); c.quadraticCurveTo(x - 12, 78, x, 66); c.stroke(); } c.fillRect(70, 184, 100, 9); }
    if (icon == 2) { c.beginPath(); c.moveTo(128, 88); c.quadraticCurveTo(90, 66, 58, 80); c.lineTo(58, 172); c.quadraticCurveTo(92, 160, 128, 182); c.quadraticCurveTo(164, 160, 198, 172); c.lineTo(198, 80); c.quadraticCurveTo(166, 66, 128, 88); c.fill(); c.strokeStyle(body); c.lineWidth(7); c.beginPath(); c.moveTo(128, 90); c.lineTo(128, 180); c.stroke(); }
    if (icon == 3) { for (int i = 0; i < 6; i++) { double a = i * PI / 3; c.beginPath(); c.arc(128 + std::cos(a) * 34, 108 + std::sin(a) * 34, 22, 0, 7); c.fill(); } c.fillStyle("#e9b72b"); c.beginPath(); c.arc(128, 108, 20, 0, 7); c.fill(); c.lineWidth(10); c.beginPath(); c.moveTo(128, 160); c.lineTo(128, 206); c.stroke(); }
    if (icon == 4) { c.beginPath(); c.arc(128, 128, 66, 0, 7); c.fill(); c.strokeStyle(body); c.lineWidth(7); c.beginPath(); c.arc(128, 128, 50, 0, 7); c.stroke(); c.fillStyle(body); for (double x : {110.0, 146.0}) for (double y : {110.0, 146.0}) { c.beginPath(); c.arc(x, y, 11, 0, 7); c.fill(); } }
    if (icon == 5) { c.fillStyle("#17151b"); c.beginPath(); c.arc(128, 128, 76, 0, 7); c.fill(); c.strokeStyle("#4a4654"); c.lineWidth(3); for (double q : {64.0, 52.0, 40.0}) { c.beginPath(); c.arc(128, 128, q, 0, 7); c.stroke(); } c.fillStyle(k); c.beginPath(); c.arc(128, 128, 27, 0, 7); c.fill(); c.fillStyle("#17151b"); c.beginPath(); c.arc(128, 128, 6, 0, 7); c.fill(); }
    if (icon == 6) { c.save(); c.translate(128, 128); c.rotate(0.78); c.fillRect(-13, -52, 26, 112); c.beginPath(); c.arc(0, -56, 34, 0, 7); c.fill(); c.beginPath(); c.arc(0, 60, 24, 0, 7); c.fill(); c.fillStyle(body); c.fillRect(-12, -96, 24, 42); c.beginPath(); c.arc(0, 60, 9, 0, 7); c.fill(); c.restore(); }
  });
}
/** One thing standing in the window: bread, book, flower pot, folded clothes, record, paint tin. */
void displayItem(Bag& b, int goods, vec3 c, rng& r) {
  static const char* hue[] = {"#c23a2c", "#d9a828", "#2f8f5b", "#3a6fc4", "#cfc8ba", "#cf6e28"}; Mat m = flat(hue[(int)(r() * 6)]), m2 = flat(hue[(int)(r() * 6)]);
  if (goods == 0) { double s = 0.10 + r() * 0.03; b.add(flat("#cfc8ba"), cylinderGeo(0.17, 0.05, 0.03, 20), c + vec3{0, 0.10, 0}); b.add(flat("#cfc8ba"), cylinderGeo(0.03, 0.07, 0.09, 12), c + vec3{0, 0.045, 0}); for (int i = 0; i < 3; i++) { Geo l = sphereGeo(1, 14, 10); l->scale(s, s * 0.62, s * 0.7); b.add(flat(i % 2 ? "#c98a44" : "#b5702c"), l, c + vec3{(i - 1) * 0.085, 0.16 + (i == 1) * 0.07, 0.02 * i}); } }
  if (goods == 1) { double h = 0.26 + r() * 0.08; slabInto(b[m], c + vec3{-0.10, 0, -0.02}, c + vec3{0.10, h, 0.02}); slabInto(b[flat("#e6e0d2")], c + vec3{-0.07, h * 0.62, 0.02}, c + vec3{0.07, h * 0.84, 0.023}); }
  if (goods == 2) { b.add(flat("#a8492f"), cylinderGeo(0.11, 0.08, 0.17, 18), c + vec3{0, 0.085, 0}); b.add(flat("#3f7a2c"), icoGeo(0.13, 2), c + vec3{0, 0.25, 0}); for (int i = 0; i < 9; i++) { double a = i * 2.4, q = 0.05 + 0.10 * (i / 9.0); b.add(m, sphereGeo(0.035, 8, 6), c + vec3{std::cos(a) * q, 0.36 - q * 0.6, std::sin(a) * q}); } }
  if (goods == 3) for (int i = 0; i < 4; i++) slabInto(b[i % 2 ? m : m2], c + vec3{-0.13 + 0.01 * (i % 3), i * 0.05, -0.10}, c + vec3{0.13 - 0.01 * (i % 2), i * 0.05 + 0.043, 0.10});
  if (goods == 4) { slabInto(b[m], c + vec3{-0.15, 0, -0.01}, c + vec3{0.15, 0.30, 0.01}); Geo d = cylinderGeo(0.115, 0.115, 0.012, 28); d->rotateX(PI / 2); b.add(flat("#17151b"), d, c + vec3{0, 0.15, 0.012}); Geo e = cylinderGeo(0.042, 0.042, 0.014, 18); e->rotateX(PI / 2); b.add(m2, e, c + vec3{0, 0.15, 0.013}); }
  if (goods == 5) for (int i = 0; i < 2; i++) { b.add(i ? m2 : m, cylinderGeo(0.085, 0.085, 0.15, 20), c + vec3{0, 0.08 + i * 0.165, 0}); b.add(flat("#9aa0ac"), cylinderGeo(0.09, 0.09, 0.014, 20), c + vec3{0, 0.16 + i * 0.165, 0}); }
}
void shopUnit(Bag& b, N out, const Shop& s, double x, double h, int seed, const Mat& stone, bool detail) {
  const double w = s.w, board = 0.82, top = h - board - 0.25, back = -1.15, riser = 0.52, doorW = 1.15; Mat body = surf(sunProof(s.body, 0.72), {.pattern = Pat::None, .rough = 0.6}), dark = flat(INK), tile = flat("#8f877c"); Geometry& B = b[body];
  double a = x + 0.24, e = x + w - 0.24, d0 = s.doorRight ? e - doorW - 0.1 : a + 0.1, d1 = d0 + doorW, g0 = s.doorRight ? a : d1 + 0.12, g1 = s.doorRight ? d0 - 0.12 : e;
  for (double p : {x, x + w - 0.24}) { slabInto(B, {p, 0, -0.3}, {p + 0.24, h - 0.2, 0.09}); double q0 = p > x ? p - 0.03 : p, q1 = p > x ? p + 0.24 : p + 0.27; slabInto(B, {q0, 0, 0}, {q1, 0.4, 0.13}); slabInto(B, {q0, top - 0.02, 0}, {q1, top + 0.2, 0.15}); }  // pillars with foot and head
  slabInto(B, {a, top, -0.3}, {e, h - 0.2, 0.07}); slabInto(b[stone], {x - 0.02, h - 0.2, -0.2}, {x + w + 0.02, h, 0.26}); slabInto(B, {x, h - 0.27, 0}, {x + w, h - 0.2, 0.2});
  slabInto(B, {g0, 0, -0.26}, {g1, riser, 0.0}); int pn = std::max(1, (int)std::round((g1 - g0) / 1.2)); for (int i = 0; i < pn; i++) { double p0 = lerp(g0, g1, (double)i / pn) + 0.1, p1 = lerp(g0, g1, (i + 1.0) / pn) - 0.1; band(B, {{p1, 0.12}, {p1, riser - 0.12}, {p0, riser - 0.12}, {p0, 0.12}, {p1, 0.12}}, {{p1 + 0.03, 0.09}, {p1 + 0.03, riser - 0.09}, {p0 - 0.03, riser - 0.09}, {p0 - 0.03, 0.09}, {p1 + 0.03, 0.09}}, 0, 0.025); }
  slabInto(B, {g0 - 0.03, riser, -0.2}, {g1 + 0.03, riser + 0.07, 0.06}); double tr = top - 0.62;  // transom line
  for (int i = 0; i <= pn; i++) { double p = lerp(g0, g1, (double)i / pn); slabInto(B, {p - 0.035, riser, -0.16}, {p + 0.035, top, -0.06}); } slabInto(B, {g0, tr, -0.16}, {g1, tr + 0.06, -0.06}); int tn = pn * 3; for (int i = 1; i < tn; i++) { double p = lerp(g0, g1, (double)i / tn); slabInto(B, {p - 0.014, tr, -0.14}, {p + 0.014, top, -0.08}); }
  // room behind the glass
  Mat room = picture(shopInside(s.goods, seed), 0.16); quadUV(b[room], {a, 0, back}, {e, 0, back}, {e, top, back}, {a, top, back}); Geometry& T = b[tile]; quadUV(T, {a, 0.02, 0}, {e, 0.02, 0}, {e, 0.02, back}, {a, 0.02, back}); quadUV(T, {a, 0, back}, {a, 0, -0.2}, {a, top, -0.2}, {a, top, back}); quadUV(T, {e, 0, -0.2}, {e, 0, back}, {e, top, back}, {e, top, -0.2}); quadUV(b[flat("#e6dcc8")], {a, top, back}, {e, top, back}, {e, top, -0.3}, {a, top, -0.3}, {0, 0}, {1, 1});
  slabInto(b[flat("#b98a58")], {g0, riser - 0.06, -0.85}, {g1, riser, -0.2}); rng r(seed * 5 + s.goods);
  if (detail) for (double p = g0 + 0.28; p < g1 - 0.24; p += 0.42 + r() * 0.16) displayItem(b, s.goods, {p, riser, -0.42 - r() * 0.18}, r);
  // glass over everything, one soft diagonal reflection painted in
  static Tex shine = tex(512, 256, [](Canvas& c) { c.fillStyle("rgba(150,180,215,.13)"); c.fillRect(0, 0, 512, 256); for (auto [x, w2, al] : {std::tuple{120.0, 90.0, 0.26}, {250.0, 26.0, 0.22}, {400.0, 60.0, 0.16}}) { c.fillStyle(Rgba(0.92f, 0.96f, 1.f, (float)al)); c.beginPath(); c.moveTo(x + 70, 0); c.lineTo(x + 70 + w2, 0); c.lineTo(x + w2 - 50, 256); c.lineTo(x - 50, 256); c.fill(); } });
  Mat glass = surf("#ffffff", {.pattern = Pat::None, .rough = 0.2, .map = shine, .env = 0.16, .blend = Blend::Alpha, .depthWrite = false, .key = "shopglass"}); quadUV(b[glass], {g0, riser, -0.11}, {g1, riser, -0.11}, {g1, top, -0.11}, {g0, top, -0.11});
  // door, set back
  double z = -0.42; slabInto(b[stone], {d0 - 0.1, 0, -0.45}, {d1 + 0.1, 0.03, 0.12}); for (double p : {d0 - 0.1, d1}) slabInto(B, {p, 0, -0.5}, {p + 0.1, top, 0.0}); slabInto(B, {d0, 2.24, z - 0.05}, {d1, 2.34, z + 0.05}); Mat leafM = surf(sunProof(s.awning, 0.72), {.pattern = Pat::None, .rough = 0.6}); Geometry& D = b[leafM]; slabInto(D, {d0, 0.03, z - 0.03}, {d1, 0.62, z + 0.02}); slabInto(D, {d0, 2.08, z - 0.03}, {d1, 2.24, z + 0.02}); slabInto(D, {d0, 0.03, z - 0.03}, {d0 + 0.13, 2.24, z + 0.02}); slabInto(D, {d1 - 0.13, 0.03, z - 0.03}, {d1, 2.24, z + 0.02});
  quadUV(b[glass], {d0, 0.6, z}, {d1, 0.6, z}, {d1, top, z}, {d0, top, z}); double hx = s.doorRight ? d0 + 0.07 : d1 - 0.07; b.add(metal("#d9b25a"), stick({hx, 0.95, z + 0.08}, {hx, 1.3, z + 0.08}, 0.016, 0.016, 8));
  static Tex open = tex(256, 128, [](Canvas& c) { c.fillStyle("#f4efe6"); c.fillRect(0, 0, 256, 128); c.strokeStyle("#b3202a"); c.lineWidth(9); c.strokeRect(9, 9, 238, 110); word(c, "OPEN", 128, 92, 82, 200, "#b3202a", "BarlowCondensed-ExtraBold"); }); out->add(mesh(planeGeo(0.36, 0.18), picture(open), {(d0 + d1) / 2, 1.55, z + 0.015}));
  // name board, hanging sign, awning
  double sh = 0.6, sw = std::min(w - 0.7, s.name.size() * 0.36 + 0.9); out->add(slab({x + w / 2 - sw / 2 - 0.05, h - 0.3 - sh - 0.02, 0.05}, {x + w / 2 + sw / 2 + 0.05, h - 0.27, 0.10}, dark)); out->add(mesh(planeGeo(sw, sh), picture(signPaint(s, sw, sh)), {x + w / 2, h - 0.29 - sh / 2, 0.104}));
  if (s.icon) { vec3 c{x + 0.12, h - 0.75, 0.85}; out->add(bar({c.x, c.y + 0.42, 0.1}, {c.x, c.y + 0.42, 1.2}, 0.035, metal(INK))); Geo disc = cylinderGeo(0.36, 0.36, 0.05, 32); disc->rotateZ(PI / 2); out->add(mesh(disc, dark, c)); Mat pic = picture(iconPaint(s.icon, s.body, s.ink)); for (int k : {-1, 1}) { Geo f = circleGeo(0.36, 32); f->rotateY(k * PI / 2); out->add(mesh(f, pic, c + vec3{k * 0.027, 0, 0})); } }
  if (!s.awning.empty()) out->add(awning({.x = x + 0.28, .y = h - 1.0, .w = w - 0.56, .col = s.awning}));
}
}  // namespace

N awning(const AwningOpt& o) {
  Bag b; Mat m[2] = {surf(sunProof(o.col, 0.72), {.pattern = Pat::None, .side = Side::Double, .key = "awn"}), surf(sunProof(o.col2, 0.8), {.pattern = Pat::None, .side = Side::Double, .key = "awn"})}, iron = metal("#3a3842");
  int n = std::max(3, (int)std::round(o.w / o.stripe)); if (n % 2 == 0) n++; double s = o.w / n, y1 = o.y - o.drop, val = 0.16;
  for (int i = 0; i < n; i++) {
    Geometry& g = b[m[i % 2]]; double a = o.x + i * s, e = a + s; const int K = 3;  // cloth sags a little between wall and front bar
    auto P = [&](double x, double u) { return vec3{x, lerp(o.y, y1, u) - 0.05 * std::sin(u * PI), o.out * u}; }; for (int k = 0; k < K; k++) quadUV(g, P(a, (k + 1.0) / K), P(e, (k + 1.0) / K), P(e, (double)k / K), P(a, (double)k / K));
    double z = o.out + 0.012; quadUV(g, {a, y1 - val, z}, {e, y1 - val, z}, {e, y1 + 0.015, z}, {a, y1 + 0.015, z}); uint32_t c = (uint32_t)g.v.size(); g.vert({(a + e) / 2, y1 - val, z}, {0, 0, 1}); const int q = 8; for (int k = 0; k <= q; k++) { double t = PI + PI * k / q; g.vert({(a + e) / 2 + std::cos(t) * s / 2, y1 - val + std::sin(t) * s * 0.42, z}, {0, 0, 1}); } for (int k = 0; k < q; k++) g.tri(c, c + 1 + k, c + 2 + k);
  }
  for (double x : {o.x, o.x + o.w}) { Geometry& g = b[m[0]]; uint32_t k = (uint32_t)g.v.size(); g.vert({x, o.y, 0}, {1, 0, 0}); g.vert({x, y1, 0}, {1, 0, 0}); g.vert({x, y1, o.out}, {1, 0, 0}); g.tri(k, k + 1, k + 2); b.add(iron, stick({x, y1 - 0.02, 0}, {x, y1 - 0.02, o.out}, 0.014, 0.014, 6)); }
  b.add(iron, stick({o.x, y1, o.out}, {o.x + o.w, y1, o.out}, 0.018, 0.018, 8)); return b.node();
}

N front(const FrontOpt& o) {
  Bag b; N out = group(); Mat brick = brickMat(o.brick), stone = stoneMat(o.trim); Geometry& W = b[brick]; rng r(o.seed * 19 + 5);
  const double H = o.height(), m = o.pilasters || o.quoins ? 0.85 : 0.55, dep = 0.26; int n = std::max(1, (int)std::round((o.w - 2 * m) / o.bay)); double bw = (o.w - 2 * m) / n, ww = o.windows == 2 ? std::min(2.05, bw - 0.7) : 1.22, wh = 1.95;
  auto Q = [&](double x0, double y0, double x1, double y1) { quadUV(W, {x0, y0, 0}, {x1, y0, 0}, {x1, y1, 0}, {x0, y1, 0}); };
  double y0 = o.ground, yT = y0 + o.floors * o.floorH; Q(0, y0, m, yT); Q(o.w - m, y0, o.w, yT); Q(0, yT, o.w, H);
  for (int f = 0; f < o.floors; f++) for (int i = 0; i < n; i++) {
    double x = m + i * bw, y = y0 + f * o.floorH, cx = x + bw / 2, sill = y + 0.78, k = r(); int style = o.windows == 0 && f == o.floors - 1 && (int)o.seed % 2 ? 3 : o.windows, kind = k < 0.26 ? 0 : k < 0.48 ? 1 : k < 0.62 ? 2 : k < 0.74 ? 3 : k < 0.84 ? 4 : k < 0.87 ? 5 : k < 0.94 ? 6 : 7;
    cell(W, x, x + bw, y, y + o.floorH, cx - ww / 2, cx + ww / 2, sill, sill + wh, style == 0 ? 0.2 : 0, dep); window(b, stone, cx, sill, ww, wh, style, kind);
    if (r() < 0.07 && !o.fireEscape) { slabInto(b[metal("#b9b4aa")], {cx - 0.36, sill + 0.01, -0.12}, {cx + 0.36, sill + 0.42, 0.38}); slabInto(b[flat("#6e6a68")], {cx - 0.3, sill + 0.06, 0.375}, {cx + 0.3, sill + 0.36, 0.39}); }  // air conditioner
  }
  Geometry& S = b[stone];
  if (o.belts) { slabInto(S, {-0.03, y0 + 0.0, -0.02}, {o.w + 0.03, y0 + 0.2, 0.12}); if (o.floors > 2) slabInto(S, {-0.03, yT - o.floorH - 0.02, -0.02}, {o.w + 0.03, yT - o.floorH + 0.16, 0.09}); }
  if (o.pilasters) for (int i = 0; i <= n; i++) { double x = clamp(m + i * bw, 0.3, o.w - 0.3); slabInto(W, {x - 0.24, y0, 0}, {x + 0.24, H - 0.9, 0.13}); slabInto(S, {x - 0.3, H - 1.15, 0}, {x + 0.3, H - 0.9, 0.2}); slabInto(S, {x - 0.29, y0 + 0.2, 0}, {x + 0.29, y0 + 0.55, 0.17}); }
  if (o.quoins) for (double y = y0 + 0.2, k = 0; y + 0.4 < H - 0.95; y += 0.44, k++) { double q = (int)k % 2 ? 0.42 : 0.66; slabInto(S, {-0.03, y, -0.03}, {q, y + 0.4, 0.06}); slabInto(S, {o.w - q, y, -0.03}, {o.w + 0.03, y + 0.4, 0.06}); }
  if (o.fireEscape && n >= 2) fireEscape(b, m + bw * (n / 2 - 1) + 0.25, m + bw * (n / 2 + 1) - 0.25, y0 + 0.55, o.floorH, o.floors);
  cornice(b, o, stone);
  if (o.shops.empty()) {  // plain ground floor: stone base, tall windows
    Mat base = surf(sunProof(o.trim, 0.55), {.pattern = Pat::Block, .w = 1.3, .h = 0.62, .ink = 0.45}); Geometry& G = b[base]; for (int i = 0; i < n; i++) { double x = m + i * bw, cx = x + bw / 2; cell(G, x, x + bw, 0, y0, cx - ww / 2, cx + ww / 2, 0.95, 3.2, 0, dep); sash(b, cx - ww / 2, cx + ww / 2, 0.95, 3.2, 0, (i * 5 + (int)o.seed) % 5, true); slabInto(S, {cx - ww / 2 - 0.12, 0.82, -0.1}, {cx + ww / 2 + 0.12, 0.95, 0.1}); }
    quadUV(G, {0, 0, 0}, {m, 0, 0}, {m, y0, 0}, {0, y0, 0}); quadUV(G, {o.w - m, 0, 0}, {o.w, 0, 0}, {o.w, y0, 0}, {o.w - m, y0, 0}); slabInto(S, {-0.05, 0, -0.05}, {o.w + 0.05, 0.35, 0.08});
  } else {
    double sum = 0; for (auto& s : o.shops) sum += s.w; double x = 0, k = o.w / sum; int i = 0; for (Shop s : o.shops) { s.w *= k; shopUnit(b, out, s, x, y0, (int)o.seed + i++, stone, o.detail); x += s.w; }
  }
  out->add(b.node()); return out;
}

N waterTower(vec3 at, double s) {
  N g = group(); Mat wood = surf("#8a6238", {.pattern = Pat::Planks, .w = 9, .h = 0.22, .ink = 0.6, .local = false}), iron = metal("#26242b"), cap = flat("#6a4a2a"); Bag b;
  for (int i = 0; i < 20; i++) { double a = i * 2 * PI / 20; Geo p = boxGeo(0.40, 2.3, 0.08); p->translate(0, 3.25, 1.18).rotateY(a); b.add(flat(i % 3 ? "#8a6238" : "#7a5430"), p); }
  for (double y : {2.3, 3.0, 3.7, 4.25}) { Geo t = torusGeo(1.235, 0.025, 6, 28); t->rotateX(PI / 2).translate(0, y, 0); b.add(iron, t); } b.add(cap, coneGeo(1.4, 0.85, 24), {0, 4.8, 0}); for (int i = 0; i < 4; i++) { double a = PI / 4 + i * PI / 2; vec3 p{std::cos(a) * 1.15, 0, std::sin(a) * 1.15}, q{std::cos(a) * 1.0, 2.1, std::sin(a) * 1.0}; b.add(iron, stick(p, q, 0.06, 0.06, 8)); double e = a + PI / 2; b.add(iron, stick(p, {std::cos(e) * 1.0, 2.0, std::sin(e) * 1.0}, 0.025, 0.025, 6)); }
  slabInto(b[iron], {-1.15, 2.0, -1.15}, {1.15, 2.1, 1.15}); N n = b.node(); n->scl = {s, s, s}; g->add(n); return place(g, at);
}

N building(const BuildingOpt& o) {
  const FrontOpt& f = o.f; const double H = f.height(), w = f.w, d = o.depth; N g = group({front(f)}); Mat brick = brickMat(f.brick), stone = stoneMat(f.trim);
  FrontOpt e = f; e.shops.clear(); e.w = d; e.fireEscape = false; e.pilasters = false; e.seed += 3; if (e.top == 2) e.top = 1;
  auto side = [&](vec3 at, double turn, double len) { FrontOpt q = e; q.w = len; q.seed += turn; g->add(place(front(q), at, turn)); }; double r0 = o.right ? 0.3 : 0, l0 = o.left ? 0.3 : 0;
  const double skin = 0.02;  // end fronts stand 2 cm proud, so they never share a plane with the shop pillars and the parapet
  if (o.right) side({w + skin, 0, 0}, PI / 2, d); if (o.left) side({-skin, 0, -d}, -PI / 2, d); if (o.back) side({w, 0, -d - skin}, PI, w);
  // solid body behind the fronts: closes the plain sides and keeps light out. The shop rooms need more space on the ground floor
  double z = f.shops.empty() ? -0.3 : -1.2, b0 = o.back ? 0.3 : 0; g->add(slab({l0, 0, -d + b0}, {w - r0, f.ground, z}, brick)); g->add(slab({l0, f.ground - 0.05, -d + b0}, {w - r0, H - 0.55, -0.3}, brick)); if (!o.right) g->add(slab({w - 0.02, f.ground, -0.3}, {w, H - 0.55, 0}, brick)); if (!o.left) g->add(slab({0, f.ground, -0.3}, {0.02, H - 0.55, 0}, brick)); for (double x : {0.0, w - 0.05}) if (!f.shops.empty() && !(x > 0 ? o.right : o.left)) g->add(slab({x, 0, -1.25}, {x + 0.05, f.ground, 0}, brick));
  // parapet and flat roof
  auto wallTop = [&](vec3 a, vec3 b) { g->add(slab(a, b, brick)); g->add(slab({a.x - 0.05, b.y, a.z - 0.05}, {b.x + 0.05, b.y + 0.1, b.z + 0.05}, stone)); };
  wallTop({0, H - 0.6, -d}, {w, H + 0.02, -d + 0.3}); wallTop({0, H - 0.6, -d}, {0.3, H + 0.02, 0}); wallTop({w - 0.3, H - 0.6, -d}, {w, H + 0.02, 0}); g->add(slab({0, H - 0.6, -d}, {w, H - 0.5, -0.3}, surf("#a9a6a0", {.pattern = Pat::Speckle, .key = "roof"})));
  if (o.roof) {
    rng r(f.seed * 23 + 9); Bag b; double y = H - 0.5; double sx = w * (0.2 + 0.5 * r()), sz = -d * (0.35 + 0.3 * r()); slabInto(b[brick], {sx - 1.4, y, sz - 1.2}, {sx + 1.4, y + 2.4, sz + 1.2}); slabInto(b[stone], {sx - 1.55, y + 2.4, sz - 1.35}, {sx + 1.55, y + 2.52, sz + 1.35}); slabInto(b[flat("#2f5a40")], {sx - 0.45, y, sz + 1.2}, {sx + 0.45, y + 1.95, sz + 1.24});
    for (int i = 0; i < 3; i++) { double x = w * (0.12 + 0.76 * r()), q = -d * (0.15 + 0.7 * r()); b.add(metal("#33323c"), cylinderGeo(0.2, 0.2, 0.7, 12), {x, y + 0.35, q}); b.add(metal("#33323c"), coneGeo(0.32, 0.22, 12), {x, y + 0.86, q}); }
    if (w > 11) { double x = w * (sx > w / 2 ? 0.22 : 0.76), q = -d * 0.6; slabInto(b[metal("#a9adb8")], {x - 0.9, y + 0.15, q - 0.6}, {x + 0.9, y + 1.15, q + 0.6}); slabInto(b[flat("#4b4d58")], {x - 0.75, y + 0.3, q + 0.6}, {x + 0.75, y + 1.0, q + 0.62}); } g->add(b.node()); if (o.roof == 2) g->add(waterTower({w * (sx > w / 2 ? 0.25 : 0.72), H - 0.5, -d * 0.38}, 1.1));
  }
  return g;
}

N tower(vec3 at, double w, double d, double h, int kind, int top) {
  // one picture = 16 windows by 16 floors: dark bays, thin upright mullions with a thicker pier every fourth, floor bands. Almost no variation from pane to pane, that is what keeps a tower quiet. Walls are pale and glass is dark, because city haze takes away two thirds of the difference
  static Tex T[4]; kind &= 3; struct Face { const char *glass, *mullion, *band; int thin, pier, floor; }; static const Face F[] = {{"#1c3558", "#4d6b96", "#3f5c88", 5, 9, 12}, {"#0b101b", "#3c465a", "#465168", 6, 12, 18}, {"#131a27", "#86705c", "#8d7762", 0, 20, 30}, {"#0f1622", "#4c566a", "#a9adb4", 4, 8, 24}};
  if (!T[kind]) T[kind] = tex(1024, 1024, [&](Canvas& c) {
    const Face& f = F[kind]; rng r(kind * 5 + 3); c.fillStyle(f.glass); c.fillRect(0, 0, 1024, 1024);
    for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) { double k = r(); c.fillStyle(k > 0.97 ? Rgba("rgba(214,214,206,.22)") : Rgba(0.75f, 0.84f, 1.f, 0.05f * (float)r())); c.fillRect(i * 64, j * 64, 64, 64); }
    c.fillStyle(f.mullion); for (int i = 0; i < 16; i++) { int w2 = i % 4 ? f.thin : f.pier; c.fillRect(i * 64, 0, w2, 1024); } c.fillStyle(f.band); for (int j = 0; j < 16; j++) c.fillRect(0, j * 64 + 64 - f.floor, 1024, f.floor);
  }, true);
  Mat m = surf("#c8ccd6", {.pattern = Pat::None, .map = T[kind], .key = "tower"}), end = surf("#d2d6de", {.pattern = Pat::None, .map = T[kind], .key = "tower"}), cap = flat(kind == 2 ? "#7d6a58" : kind == 0 ? "#2c4f8c" : "#4a556c"); Bag b;  // matte: a gloss on the +x end would lift its glass and wipe out the window rows
  auto body = [&](double w2, double d2, double y0, double y1) {
    double X = w2 / 2, Z = d2 / 2, u = std::round(w2 / 1.9) / 16, q = std::round(d2 / 1.9) / 16, v0 = 0, v1 = std::round((y1 - y0) / 3.6) / 16;
    quadUV(b[m], {-X, y0, Z}, {X, y0, Z}, {X, y1, Z}, {-X, y1, Z}, {0, v0}, {u, v1}); quadUV(b[m], {X, y0, -Z}, {-X, y0, -Z}, {-X, y1, -Z}, {X, y1, -Z}, {0, v0}, {u, v1}); quadUV(b[end], {X, y0, Z}, {X, y0, -Z}, {X, y1, -Z}, {X, y1, Z}, {0, v0}, {q, v1}); quadUV(b[m], {-X, y0, -Z}, {-X, y0, Z}, {-X, y1, Z}, {-X, y1, -Z}, {0, v0}, {q, v1}); slabInto(b[cap], {-X - 0.15, y1, -Z - 0.15}, {X + 0.15, y1 + 0.9, Z + 0.15});
  };
  if (top == 1) { body(w, d, 0, h * 0.86); body(w * 0.78, d * 0.78, h * 0.86, h); } else if (top == 2) { body(w, d, 0, h * 0.7); body(w * 0.8, d * 0.8, h * 0.7, h * 0.88); body(w * 0.55, d * 0.55, h * 0.88, h); b.add(cap, cylinderGeo(0.15, 0.4, h * 0.12, 8), {0, h * 1.06, 0}); }
  else if (top == 3) { body(w, d, 0, h * 0.82); auto g = coneGeo(0.7071, 1, 4); g->rotateY(PI / 4); g->computeNormals(0); auto r = mesh(g, cap); g->scale(w * 0.98, h * 0.2, d * 0.98); b.add(cap, g, {0, h * 0.82 + 0.9 + h * 0.1, 0}); }  // pyramid roof
  else body(w, d, 0, h);
  return place(b.node(false), at);  // no cast shadow: one tower's shade across the next reads as a stain in the haze
}
}  // namespace rk
