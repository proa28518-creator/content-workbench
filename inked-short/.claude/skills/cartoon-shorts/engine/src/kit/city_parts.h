// Shared by the city_*.cpp files: small geometry and material helpers.
#pragma once
#include "city.h"
#include <map>

namespace rk::city {
const char* const KERB_YELLOW = "#c49a00";  // the painted line along the no-parking kerb
/** Plain matte paint without a pattern. */
inline Mat flat(const std::string& col, double rough = 0.92) { return surf(col, {.pattern = Pat::None, .rough = rough}); }
/** Painted or galvanised street metal: a soft sheen. */
inline Mat metal(const std::string& col) { return surf(col, {.pattern = Pat::None, .rough = 0.5, .env = 0.06}); }
/** Colour chosen by eye on a swatch, brought down for the strong sun: k = brightness, sat = colourfulness. Full sun is about 5 times paint colour, so pale stone needs this to keep its tone. */
inline std::string sunProof(const std::string& col, double k, double sat = 1) { color c = hex(col); double y = 0.2126 * c.r + 0.7152 * c.g + 0.0722 * c.b; return toHex(mix(color{y, y, y}, c, sat) * k); }
inline Mat brickMat(const std::string& col) { return surf(sunProof(col, 0.64, 0.72), {.pattern = Pat::Brick, .w = 0.42, .h = 0.14, .ink = 0.55, .joint = 0.011, .bump = 0.05, .bumpScale = 5}); }
inline Mat stoneMat(const std::string& col) { return surf(sunProof(col, 0.58, 0.95), {.pattern = Pat::Paint, .bump = 0.10, .bumpScale = 24, .key = "stone"}); }
/** Picture on a surface. key keeps two pictures apart. */
inline Mat picture(Tex t, double emit = 0, Side side = Side::Front) { return surf("#ffffff", {.pattern = Pat::None, .emit = emit, .side = side, .map = t}); }

/** Four corners, counter-clockwise from outside, with the picture corners uv0 (at a) and uv1 (at c). */
inline void quadUV(Geometry& g, vec3 a, vec3 b, vec3 c, vec3 d, vec2 uv0 = {0, 0}, vec2 uv1 = {1, 1}) {
  vec3 n = normalize(cross(b - a, c - a)); uint32_t k = (uint32_t)g.v.size();
  g.vert(a, n, uv0); g.vert(b, n, {uv1.x, uv0.y}); g.vert(c, n, uv1); g.vert(d, n, {uv0.x, uv1.y});
  g.tri(k, k + 1, k + 2); g.tri(k, k + 2, k + 3);
}
/** Box from two corners straight into a geometry (thousands of small parts without a node each). */
inline void slabInto(Geometry& g, vec3 a, vec3 b) {
  vec3 lo{std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}, hi{std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)};
  auto P = [&](int x, int y, int z) { return vec3{x ? hi.x : lo.x, y ? hi.y : lo.y, z ? hi.z : lo.z}; };
  quadUV(g, P(0, 0, 1), P(1, 0, 1), P(1, 1, 1), P(0, 1, 1)); quadUV(g, P(1, 0, 0), P(0, 0, 0), P(0, 1, 0), P(1, 1, 0));
  quadUV(g, P(1, 0, 1), P(1, 0, 0), P(1, 1, 0), P(1, 1, 1)); quadUV(g, P(0, 0, 0), P(0, 0, 1), P(0, 1, 1), P(0, 1, 0));
  quadUV(g, P(0, 1, 1), P(1, 1, 1), P(1, 1, 0), P(0, 1, 0)); quadUV(g, P(0, 0, 0), P(1, 0, 0), P(1, 0, 1), P(0, 0, 1));
}
inline void boxInto(Geometry& g, vec3 size, vec3 c) { slabInto(g, c - size * 0.5, c + size * 0.5); }
/** Tapered round stick from a to b. */
inline Geo stick(vec3 a, vec3 b, double r0, double r1, int seg = 10) {
  Geo g = cylinderGeo(r1, r0, length(b - a), seg); g->apply(mat4::compose((a + b) * 0.5, quat::between({0, 1, 0}, normalize(b - a)), {1, 1, 1})); return g;
}
/** Collects shapes by material, then hands them over as one group. b[mat] is the geometry being filled. */
struct Bag {
  std::vector<std::pair<Mat, Geo>> parts;
  Geometry& operator[](const Mat& m) { for (auto& p : parts) if (p.first == m) return *p.second; parts.push_back({m, geometry()}); return *parts.back().second; }
  void add(const Mat& m, const Geo& g) { (*this)[m].add(*g); }
  void add(const Mat& m, const Geo& g, vec3 at) { Geometry c = *g; c.translate(at.x, at.y, at.z); (*this)[m].add(c); }
  N node(bool cast = true) const { N g = group(); for (auto& p : parts) if (!p.second->i.empty()) { N m = mesh(p.second, p.first); m->cast = cast; g->add(m); } return g; }
};
// ---- drawn lines. Lines of one thickness look flat: an outer edge is heavy on the shade side and almost gone on the lit side; lines inside a shape are thin and taper out.
const vec3 SUN = normalize({0.45, 0.85, -0.75});  // the kit's daylight: high, from the -z side
/** Line colour for a surface: the same colour, nearly black, with a touch of navy. */
inline Mat inkOf(const color& c, double k = 0.10, Side side = Side::Back) { return surf(toHex(color{c.r * k + 0.005, c.g * k + 0.004, c.b * k + 0.009}), {.pattern = Pat::None, .side = side, .unlit = true, .offset = side == Side::Back ? 0.0 : -2.0, .key = "line"}); }
/** Skin a little larger than the shape, seen from inside: what sticks out past the shape is its outline. Width in metres, heavy away from the light, thin toward it. */
inline Geo shell(const Geometry& g, vec3 light, double heavy, double thin) {
  std::map<std::array<long, 3>, vec3> sum; auto key = [](const Vertex& v) { return std::array<long, 3>{std::lround(v.p[0] * 5e3), std::lround(v.p[1] * 5e3), std::lround(v.p[2] * 5e3)}; };
  for (auto& v : g.v) { vec3& s = sum[key(v)]; s = s + vec3{v.n[0], v.n[1], v.n[2]}; }
  Geo o = std::make_shared<Geometry>(g); o->gpu = 0;
  for (auto& v : o->v) { vec3 n = sum[key(v)]; double l = length(n); if (l < 1e-6) continue; n = n * (1 / l); double w = lerp(heavy, thin, smoothstep(-0.45, 0.55, dot(n, light))); v.p[0] += (float)(n.x * w); v.p[1] += (float)(n.y * w); v.p[2] += (float)(n.z * w); }
  return o;
}
/** Gives a finished prop its outline. turn = how the prop will be turned, so the heavy side falls in the shade. Pictures, glass and parts under `small` metres are left out. */
inline N inked(N root, double turn, double heavy = 0.015, double thin = 0.0015, double small = 0.12) {
  vec3 light = quat::axis({0, 1, 0}, -turn) * SUN; Bag b;
  std::function<void(const Node&, const mat4&)> walk = [&](const Node& n, const mat4& m) {
    if (n.geo && n.mat && !n.mat->s.map && n.mat->s.blend == Blend::Opaque && n.mat->s.emit == 0) {
      Geometry g = *n.geo; g.apply(m); vec3 lo{1e9, 1e9, 1e9}, hi{-1e9, -1e9, -1e9}; for (auto& v : g.v) for (int k = 0; k < 3; k++) { lo[k] = std::min(lo[k], (double)v.p[k]); hi[k] = std::max(hi[k], (double)v.p[k]); }
      if (length(hi - lo) > small) b[inkOf(n.mat->col)].add(*shell(g, light, heavy, thin));
    }
    for (auto& k : n.kids) if (!k->dynamic) walk(*k, m * k->matrix());
  };
  walk(*root, mat4{}); root->add(b.node(false)); return root;
}
/** A pen stroke on a surface: swells in the middle, runs out to nothing at both ends. up = the way the surface faces. */
inline void brush(Geometry& g, const std::vector<vec3>& pts, vec3 up, double w, double lift = 0.0012) {
  std::vector<vec3> p = catmull(pts, 6); int n = (int)p.size(); uint32_t k = (uint32_t)g.v.size();
  for (int i = 0; i < n; i++) { vec3 d = normalize(p[std::min(n - 1, i + 1)] - p[std::max(0, i - 1)]), s = normalize(cross(up, d)); double u = (double)i / (n - 1), h = w * 0.5 * std::pow(std::sin(PI * clamp(u, 0.001, 0.999)), 0.7); g.vert(p[i] + up * lift - s * h, up); g.vert(p[i] + up * lift + s * h, up); }
  for (int i = 0; i + 1 < n; i++) { uint32_t a = k + 2 * i; g.tri(a, a + 3, a + 1); g.tri(a, a + 2, a + 3); }
}
inline N place(N n, vec3 at, double turn = 0) { n->pos = at; n->rot = euler(0, turn, 0); return n; }
/** Tileable value noise, period p cells. */
inline double tileNoise(double x, double y, int p, uint32_t seed) {
  auto h = [&](int i, int j) { uint32_t a = (uint32_t)(((i % p) + p) % p) * 374761393u + (uint32_t)(((j % p) + p) % p) * 668265263u + seed * 2246822519u; a = (a ^ (a >> 13)) * 1274126177u; return ((a ^ (a >> 16)) & 0xffffff) / 16777216.0; };
  int i = (int)std::floor(x), j = (int)std::floor(y); double u = x - i, v = y - j; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
  return lerp(lerp(h(i, j), h(i + 1, j), u), lerp(h(i, j + 1), h(i + 1, j + 1), u), v);
}
/** Word fitted into a width, centred at x, baseline y. */
inline void word(Canvas& c, const std::string& s, double x, double y, double h, double w, Paint col, const std::string& font) {
  c.save(); c.fillStyle(col); c.font(font, h); c.textAlign("center"); double m = c.measureText(s); c.translate(x, y); if (m > w) c.scale(w / m, 1); c.fillText(s, 0, 0); c.restore();
}
}  // namespace rk::city
