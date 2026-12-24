// The ground: calm tarmac, worn paint, pavements with kerbs, covers and drains.
#include "city_parts.h"

namespace rk {
using namespace city;
namespace {
/** Paint film with chipped edges and thin spots. across = v 0..1, along = u, wear 1 = old, 0 = fresh. */
Tex paintFilm(bool ends, double wear = 1) {
  static std::map<double, Tex> T[2]; Tex& t = T[ends][wear]; if (t) return t;
  return t = tex(1024, 128, [&](Canvas& c) {
    for (int y = 0; y < 128; y++) for (int x = 0; x < 1024; x++) {
      double u = x / 1024.0, v = (y + 0.5) / 128, e = std::min(v, 1 - v) * 128; if (ends) e = std::min(e, std::min(u, 1 - u) * 1024 * 0.5);
      double chip = tileNoise(u * 90, v * 12, 90, 21) * 0.6 + tileNoise(u * 230, v * 30, 230, 22) * 0.4, worn = tileNoise(u * 14, v * 3, 14, 23), fine = tileNoise(u * 400, v * 60, 400, 24);
      double a = smoothstep(0.5, 3.5, e - chip * 8 + 2.5); a *= 1 - 0.85 * wear * smoothstep(0.66, 0.78, chip * 0.75 + worn * 0.42) * smoothstep(0.35, 0.6, fine); a *= 0.93 + 0.07 * fine;
      uint8_t w = (uint8_t)clamp(a * 255, 0, 255); uint8_t* p = &c.px[(y * 1024 + x) * 4]; p[0] = p[1] = p[2] = p[3] = w;
    }
  }, true);
}
Mat paintMat(const std::string& col, bool ends) {
  if (col == KERB_YELLOW) { static Mat m; if (!m) { m = uniqueMat(col, {.pattern = Pat::Paint, .map = paintFilm(ends, 0.25), .blend = Blend::Alpha, .depthWrite = false, .offset = -3}); m->col.b = -0.07; } return m; }  // blue below zero: strong sun would wash the yellow out to cream
  return surf(col, {.pattern = Pat::Paint, .map = paintFilm(ends), .blend = Blend::Alpha, .depthWrite = false, .offset = -3}); }
/** Flat quad on the road from a to b, w wide. */
void strip(Geometry& g, vec2 a, vec2 b, double w, double y, double u0, double u1) {
  vec2 d = b - a; double L = length(d); vec2 n{-d.y / L * w / 2, d.x / L * w / 2};
  quadUV(g, {a.x + n.x, y, a.y + n.y}, {b.x + n.x, y, b.y + n.y}, {b.x - n.x, y, b.y - n.y}, {a.x - n.x, y, a.y - n.y}, {u0, 0}, {u1, 1});
}
N layer(Bag& b, int order) { N n = b.node(false); for (auto& k : n->kids) k->order = order; return n; }
}  // namespace

/** Grain of the tarmac, 1.6 m square, repeating: rolled chips of 1 to 2 cm, some pale, some with a dark gap beside them. It averages out to one tone, so it is strong at the lens and gone after a few metres. */
static Tex tarmacGrain() {
  static Tex t; if (t) return t;
  return t = tex(1024, 1024, [](Canvas& c) {
    for (int y = 0; y < 1024; y++) for (int x = 0; x < 1024; x++) {
      double u = x / 1024.0, v = y / 1024.0, chips = tileNoise(u * 96, v * 96, 96, 31), fine = tileNoise(u * 210, v * 210, 210, 32), patchy = tileNoise(u * 9, v * 9, 9, 33);
      double k = 0.95 + (0.035 + 0.055 * patchy) * (chips - 0.5) + 0.07 * (fine - 0.5) - 0.06 * smoothstep(0.80, 0.95, tileNoise(u * 120, v * 120, 120, 34)); uint8_t w = (uint8_t)clamp(k * 255, 0, 255), *p = &c.px[(y * 1024 + x) * 4]; p[0] = p[1] = p[2] = w; p[3] = 255; }
  }, true);
}

N asphalt(double x0, double z0, double x1, double z1, double y) {
  Geo g = geometry(); int nx = std::max(1, (int)((x1 - x0) / 40)), nz = std::max(1, (int)((z1 - z0) / 40));
  for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) { double a = lerp(x0, x1, (double)i / nx), b = lerp(x0, x1, (i + 1.0) / nx), c = lerp(z0, z1, (double)j / nz), d = lerp(z0, z1, (j + 1.0) / nz); quadUV(*g, {a, y, d}, {b, y, d}, {b, y, c}, {a, y, c}, {a / 1.6, -d / 1.6}, {b / 1.6, -c / 1.6}); }
  // by day the style shows a smooth road with coarse grain only near the lens. The sun is pinkish, so the paint leans green to come out grey
  N m = mesh(g, surf("#5a6156", {.pattern = Pat::Asphalt, .map = tarmacGrain(), .key = "road"})); m->cast = false; return m;
}

N roadLine(vec2 a, vec2 b, double w, const std::string& col, double len, double gap) {
  Bag g; vec2 d = b - a; double L = length(d); d = d * (1 / L);
  if (len <= 0) strip(g[paintMat(col, false)], a, b, w, 0.004, 0, L / 6); else for (double s = 0; s < L; s += len + gap) strip(g[paintMat(col, true)], a + d * s, a + d * std::min(L, s + len), w, 0.004, 0, 1);
  return layer(g, 2);
}
N zebra(double x0, double x1, double z0, double z1) { Bag g; for (double z = z0; z + 0.55 <= z1 + 0.01; z += 1.1) strip(g[paintMat("#f2eee4", true)], {x0, z + 0.275}, {x1, z + 0.275}, 0.55, 0.004, 0, 1); return layer(g, 2); }

N manhole(double x, double z, double r) {
  static Tex t = tex(512, 512, [](Canvas& c) {
    auto disc = [&](double R, const char* f) { c.fillStyle(f); c.beginPath(); c.arc(256, 256, R, 0, 7); c.fill(); };
    disc(255, "#353831"); disc(240, "#141414"); disc(230, "#33362f"); disc(218, "#171717"); disc(211, "#2b2e28");
    c.save(); c.beginPath(); c.arc(256, 256, 196, 0, 7); c.clip();
    for (int i = -9; i <= 9; i++) for (int j = -9; j <= 9; j++) { double px = 256 + i * 24 + (j & 1) * 12, py = 256 + j * 22; c.fillStyle("#141414"); c.fillRect(px - 8, py - 6, 17, 13); c.fillStyle("#3e423a"); c.fillRect(px - 8, py - 7, 16, 11); }
    c.restore(); for (double a : {0.0, PI}) { c.fillStyle("#151316"); c.beginPath(); c.arc(256 + std::cos(a) * 170, 256, 15, 0, 7); c.fill(); }
  });
  return decal(t, r * 2, r * 2, {x, 0.006, z}, {.rot = {-PI / 2, 0, 0}, .rough = 0.9, .offset = -3});
}

N pavement(double x0, double z0, double x1, double z1, double R) {
  N g = group(); double y = WALK_Y;
  std::vector<vec2> p;  // outline in (x, -z), counter-clockwise, corners rounded; dense enough for the kerb to follow
  auto corner = [&](double cx, double cy, double a0) { int n = R > 0.01 ? 10 : 0; for (int i = 0; i <= n; i++) { double a = a0 + PI / 2 * (n ? (double)i / n : 0); p.push_back({cx + std::cos(a) * R, cy + std::sin(a) * R}); } };
  corner(x1 - R, -z0 - R, 0); corner(x0 + R, -z0 - R, PI / 2); corner(x0 + R, -z1 + R, PI); corner(x1 - R, -z1 + R, 1.5 * PI);
  // slabs
  Geo top = shapeGeo(Shape(p)); top->rotateX(-PI / 2).translate(0, y, 0);
  N s = mesh(top, surf("#8d897f", {.pattern = Pat::Paving, .w = 1.5, .h = 1.5, .ink = 0.7, .inkCol = "#4a4240", .joint = 0.02, .bump = 0.05, .bumpScale = 26})); s->cast = false; g->add(s);
  // kerb: one profile swept round the outline (out = toward the road), with a joint every 1.5 m
  Geo k = geometry(), j = geometry(); const std::vector<vec2> prof{{0, 0}, {0, y - 0.025}, {-0.008, y - 0.008}, {-0.025, y + 0.002}, {-0.27, y + 0.002}, {-0.285, y - 0.012}};
  int n = (int)p.size(); std::vector<vec2> out(n);  // mitred outward direction at every point
  for (int i = 0; i < n; i++) { vec2 a = p[i] - p[(i + n - 1) % n], b = p[(i + 1) % n] - p[i]; if (length(a) < 1e-6) a = b; if (length(b) < 1e-6) b = a; vec2 na{a.y / length(a), -a.x / length(a)}, nb{b.y / length(b), -b.x / length(b)}, m = na + nb; double l = length(m); m = m * (1 / l); out[i] = m * (1 / std::max(0.5, m.x * na.x + m.y * na.y)); }
  double run = 0;
  for (int i = 0; i < n; i++) {
    int e = (i + 1) % n; vec2 a = p[i], b = p[e]; double L = length(b - a); if (L < 1e-6) continue; auto P = [&](vec2 q, vec2 o, vec2 f) { return vec3{q.x + o.x * f.x, f.y, -(q.y + o.y * f.x)}; };
    for (size_t f = 0; f + 1 < prof.size(); f++) quadUV(*k, P(a, out[i], prof[f]), P(b, out[e], prof[f]), P(b, out[e], prof[f + 1]), P(a, out[i], prof[f + 1]));
    for (double at = std::ceil(run / 1.5) * 1.5; at < run + L; at += 1.5) {  // joints: thin dark strips a hair outside the stone
      double u = (at - run) / L; vec2 q = a + (b - a) * u, o = out[i] + (out[e] - out[i]) * u, d = (b - a) * (0.007 / L);
      for (size_t f = 0; f + 1 < prof.size() - 1; f++) { vec2 c0 = prof[f], c1 = prof[f + 1]; double lift = 0.0015; auto up = [&](vec2 c) { return vec2{c.x + (c.x > -0.01 ? lift : 0), c.y + (c.y > y - 0.03 ? lift : 0)}; }; quadUV(*j, P(q - d, o, up(c0)), P(q + d, o, up(c0)), P(q + d, o, up(c1)), P(q - d, o, up(c1))); }
    }
    run += L;
  }
  N kn = mesh(k, surf("#817d73", {.pattern = Pat::Paint, .bump = 0.12, .bumpScale = 24, .key = "kerb"})); g->add(kn); N jn = mesh(j, flat("#5a524e")); jn->cast = false; g->add(jn); return g;
}
}  // namespace rk
