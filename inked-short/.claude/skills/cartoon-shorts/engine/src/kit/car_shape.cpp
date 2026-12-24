// The car body as mathematics: silhouettes, cross-sections, and "where is the paint at this spot" for everything that is stuck on it.
#include "car_parts.h"

namespace rk::carkit {
// ================================================================== body types
double BodyShape::topAt(double x) const {  // smooth curve through the silhouette points
  if (x >= top.front().x) return top.front().y; if (x <= top.back().x) return top.back().y;
  size_t i = 0; while (x < top[i + 1].x) i++;
  auto slope = [&](size_t j) { vec2 a = top[j ? j - 1 : 0], b = top[std::min(top.size() - 1, j + 1)]; return (b.y - a.y) / (b.x - a.x); };
  double h = top[i + 1].x - top[i].x, u = (x - top[i].x) / h, u2 = u * u, u3 = u2 * u;
  return top[i].y * (2 * u3 - 3 * u2 + 1) + top[i + 1].y * (3 * u2 - 2 * u3) + slope(i) * h * (u3 - 2 * u2 + u) + slope(i + 1) * h * (u3 - u2);
}
const BodyShape& shapeOf(const std::string& type) {
  static const std::map<std::string, BodyShape> S = [] {
    std::map<std::string, BodyShape> m; BodyShape c;
    c.top = {{2.475, 0.8}, {2.0, 0.868}, {1.2, 0.93}, {0.3, 0.928}, {-0.9, 0.945}, {-1.7, 0.985}, {-2.475, 0.965}}; c.side = {{3.13, 4.48}};
    c.roof = 1.535; c.crown = 0.062; c.hw1 = 0.632; c.xf0 = 1.24; c.xf1 = 0.50; c.xr0 = -1.90; c.xr1 = -0.86; c.bp0 = -0.62; c.bp1 = -0.47; m["coupe"] = c;  // tall enough for a head with a quiff
    BodyShape s = c; s.four = true; s.roof = 1.445; s.crown = 0.055; s.hw1 = 0.615; s.xf0 = 1.2; s.xf1 = 0.45; s.xr0 = -1.72; s.xr1 = -0.95; s.bp0 = s.bp1 = -0.42; s.side = {{3.12, 4.62}}; m["sedan"] = s;
    BodyShape e = s; e.xr0 = -2.24; e.xr1 = -1.84; e.sweepR[0] = 0.16; e.sweepR[1] = 0.12; e.roof = 1.46; e.side = {{3.12, 3.92}, {4.02, 4.64}}; e.top = {{2.475, 0.8}, {2.0, 0.868}, {1.2, 0.93}, {0.3, 0.928}, {-0.9, 0.94}, {-1.7, 0.955}, {-2.475, 0.945}}; m["estate"] = e; m["wagon"] = e;
    BodyShape v = e; v.L = 4.9; v.W = 1.94; v.roof = 1.86; v.crown = 0.05; v.r = 0.35; v.xf0 = 1.72; v.xf1 = 0.86; v.xr0 = -2.34; v.xr1 = -2.18; v.hw0 = 0.835; v.hw1 = 0.74; v.sweepR[0] = 0.12; v.sweepR[1] = 0.1; v.bp0 = v.bp1 = -0.08; v.doorF = 1.25; v.side = {{3.1, 3.92}, {4.0, 4.7}}; v.top = {{2.45, 0.86}, {2.15, 0.95}, {1.7, 1.05}, {0.3, 1.07}, {-0.9, 1.07}, {-1.7, 1.07}, {-2.45, 1.06}}; m["van"] = v; return m; }();
  auto it = S.find(type); if (it == S.end()) { fprintf(stderr, "no car type %s. Have: coupe sedan estate van\n", type.c_str()); exit(1); } return it->second;
}

// ================================================================== lower body
// Half of a cross-section, sill to middle of the bonnet: share of the half width, share of the height. A tucked sill, a nearly flat door, a soft shoulder.
static const double RING[16][2] = {{0.86, 0}, {0.93, 0.03}, {0.965, 0.12}, {0.985, 0.3}, {1, 0.52}, {0.999, 0.66}, {0.986, 0.775}, {0.964, 0.868}, {0.935, 0.937}, {0.905, 0.976}, {0.87, 0.998}, {0.8, 1.012}, {0.66, 1.026}, {0.45, 1.038}, {0.22, 1.045}, {0, 1.047}};
static const double NOSE_ROLL = 0.036;  // how far the front edge of the bonnet is rounded off
static vec2 ring(double v) {
  v = clamp(v, 0, 15); int i = std::min(14, (int)v); double u = v - i, u2 = u * u, u3 = u2 * u, o[2];
  for (int k = 0; k < 2; k++) { double a = RING[std::max(0, i - 1)][k], b = RING[i][k], c = RING[i + 1][k], d = i < 14 ? RING[i + 2][k] : (k ? RING[14][k] : -RING[14][k]); o[k] = 0.5 * (2 * b + (c - a) * u + (2 * a - 5 * b + 4 * c - d) * u2 + (3 * b - a - 3 * c + d) * u3); }
  return {o[0], o[1]};
}
Skin::Skin(const BodyShape& b) : B(b) {  // measure the outline from the middle of the nose and of the tail backwards
  for (int e = 0; e < 2; e++) { double sum = 0; vec3 prev; arcQ[e].push_back(0); for (int i = 0; i <= 600; i++) { double q = e ? 3 - 1.6 * i / 600.0 : 1.6 * i / 600.0; vec3 p = at(q, 4, 1); if (i) { sum += std::hypot(p.x - prev.x, p.z - prev.z); arcQ[e].push_back(sum); } prev = p; } }
}
Skin::Station Skin::station(double q) const {  // nose and tail are superellipses seen from above: one gently bowed face with tight corners
  double h = B.L / 2; q = clamp(q, 0, 3);
  if (q > 1 && q < 2) return {lerp(-h + B.rear, h - B.front, q - 1), 1, 0, 0, 0};
  int e = q >= 2 ? 1 : -1; const double E = e > 0 ? 0.47 : 0.54;  /* smaller = flatter face, tighter corner */ double a = (e > 0 ? q - 2 : 1 - q) * PI / 2, d = e > 0 ? B.front : B.rear, c = std::pow(std::max(0., std::cos(a)), E), s = std::pow(std::max(0., std::sin(a)), E);
  return {e * (h - d + d * s), c, std::pow(s, 14), s, e};
}
vec3 Skin::at(double q, double v, int side) const {
  Station t = station(q); vec2 r = ring(v); double a = r.x, b = r.y, plan = 1 - 0.035 * smoothstep(0.7, 2.0, t.x) - 0.03 * smoothstep(1.1, 2.1, -t.x), s4 = std::pow(t.s, 4);
  // the nose leans back toward the road and rolls over into the bonnet; the tail is fullest at the bumper
  double back = t.end > 0 ? 0.10 * std::pow(clamp((0.62 - b) / 0.62), 2) + NOSE_ROLL * std::pow(clamp((b - 0.89) / 0.13), 2) : 0.10 * std::pow(clamp((0.42 - b) / 0.42), 2) + 0.075 * std::pow(clamp((b - 0.5) / 0.52), 1.6);
  double yb = B.sill + 0.05 * t.s * t.s * t.s, yt = B.topAt(t.x) - (t.end > 0 ? 0.022 : 0.03) * t.lip, y = lerp(yb, yt, b), z = a * B.W / 2 * t.w * plan;
  for (double wx : B.wx) { double d = std::hypot(t.x - wx, y - B.r); z += 0.016 * (1 - smoothstep(B.arch + 0.005, B.arch + 0.13, d)) * (1 - smoothstep(0.7, 0.93, b)) * std::pow(t.w, 4); }  // wheel arches swell
  return {t.x - t.end * s4 * back, y, side * z};
}
double Skin::qOfX(double x) const { double a = 0, b = 3; for (int i = 0; i < 40; i++) { double m = (a + b) / 2; (station(m).x < x ? a : b) = m; } return (a + b) / 2; }
double Skin::vOfY(double q, double y) const { double a = 0, b = BELT; for (int i = 0; i < 32; i++) { double m = (a + b) / 2; (at(q, m, 1).y < y ? a : b) = m; } return (a + b) / 2; }
vec3 Skin::wrapRaw(int end, double u, double y) const {
  auto& T = arcQ[end > 0]; double k = std::min(std::fabs(u), T.back() - 1e-6); size_t i = std::upper_bound(T.begin(), T.end(), k) - T.begin(); i = clamp((double)i, 1, T.size() - 1);
  double f = (i - 1 + (k - T[i - 1]) / std::max(1e-9, T[i] - T[i - 1])) * 1.6 / 600, q = end > 0 ? 3 - f : f; return at(q, vOfY(q, y), u < 0 ? -1 : 1);
}
vec3 Skin::wrapNormal(int end, double u, double y) const { const double e = 0.006; vec3 n = normalize(cross(wrapRaw(end, u + e, y) - wrapRaw(end, u - e, y), wrapRaw(end, u, y + e) - wrapRaw(end, u, y - e))); return n.x * end + n.z * (u < 0 ? -1 : 1) * 0.5 < 0 ? -n : n; }
vec3 Skin::wrap(int end, double u, double y, double off) const { vec3 p = wrapRaw(end, u, y); return off ? p + wrapNormal(end, u, y) * off : p; }
vec3 Skin::flankNormal(double x, double y, int side) const { const double e = 0.006; vec3 n = normalize(cross(flank(x + e, y, side) - flank(x - e, y, side), flank(x, y + e, side) - flank(x, y - e, side))); return n.z * side < 0 ? -n : n; }
vec3 Skin::flank(double x, double y, int side, double off) const { double q = qOfX(x); vec3 p = at(q, vOfY(q, y), side); return off ? p + flankNormal(x, y, side) * off : p; }
vec3 Skin::deckRaw(double x, double z) const {
  double q = qOfX(x); for (int k = 0; k < 4; k++) { Station t = station(q); q = qOfX(x + t.end * std::pow(t.s, 4) * (t.end > 0 ? NOSE_ROLL : 0.07)); }
  double a = 7, b = TOP; for (int i = 0; i < 32; i++) { double m = (a + b) / 2; (at(q, m, 1).z > std::fabs(z) ? a : b) = m; } return at(q, (a + b) / 2, z < 0 ? -1 : 1);
}
vec3 Skin::deck(double x, double z, double off) const { if (!off) return deckRaw(x, z); const double e = 0.006; vec3 n = normalize(cross(deckRaw(x, z + e) - deckRaw(x, z - e), deckRaw(x + e, z) - deckRaw(x - e, z))); if (n.y < 0) n = -n; return deckRaw(x, z) + n * off; }

// ================================================================== windows, pillars, roof
vec3 House::edge(int row, double s) const {
  s = std::fmod(std::fmod(s, 12) + 12, 12); bool left = s > 6; if (left) s = 12 - s;
  double xf = row ? B.xf1 : B.xf0, xr = row ? B.xr1 : B.xr0, hw = row ? B.hw1 : B.hw0, sf = B.sweepF[row], sr = B.sweepR[row], bp = row ? B.bp1 : B.bp0; const double c = 0.06, K = 0.93; /* tight corners keep the pillars slim */ double xA = xf - sf - c, xE = xr + sr + c, x, z;
  if (s <= 1) { z = K * hw * s; x = xf - sf * s * s; }
  else if (s <= 1.25) { double a = (s - 1) / 0.25 * PI / 2; z = hw * (K + (1 - K) * std::sin(a)); x = xA + c * std::cos(a); }
  else if (s <= 3) { x = lerp(xA, bp, (s - 1.25) / 1.75); z = hw; }
  else if (s <= 4.75) { x = lerp(bp, xE, (s - 3) / 1.75); z = hw; }
  else if (s <= 5) { double a = (1 - (s - 4.75) / 0.25) * PI / 2; z = hw * (K + (1 - K) * std::sin(a)); x = xE - c * std::cos(a); }
  else { double k = 6 - s; z = K * hw * k; x = xr + sr * k * k; }
  z *= 1 - 0.03 * std::pow(std::fabs((x - B.bp0) / 1.6), 2.2);
  double mid = (B.xf1 + B.xr1) / 2, y = row ? B.roof - 0.035 * std::pow(std::fabs((x - mid) / ((B.xf1 - B.xr1) / 2)), 2.5) : B.topAt(x) - 0.012; return {x, y, left ? -z : z};
}
vec3 House::at(double s, double v, double off) const {
  vec3 a = edge(0, s), b = edge(1, s), p = mix(a, b, v); p.z += (a.z < 0 ? -1 : 1) * 0.028 * std::sin(PI * clamp(v)) * smoothstep(0.5, 0.8, std::fabs(a.z)); p.y += 0; return off ? p + normal(s, v) * off : p;
}
vec3 House::normal(double s, double v) const { v = clamp(v, 0.02, 0.98); const double e = 0.02; vec3 n = normalize(cross(at(s, v + e) - at(s, v - e), at(s + e, v) - at(s - e, v))), p = at(s, v), out{p.x - B.bp0, 0.25, p.z * 2}; return dot(n, out) < 0 ? -n : n; }
static double cut(double d, double r) { double k = clamp(1 - d / r); return 1 - std::sqrt(1 - k * k); }  // rounded window corner
double House::Opening::lo(double s) const { return v0 + 0.035 * cut(std::min(s - a, b - s), r); }
double House::Opening::hi(double s) const { return v1 - 0.035 * cut(std::min(s - a, b - s), r); }
std::vector<House::Opening> House::openings() const {
  std::vector<Opening> o{{10.99, 13.01, 0.05, 0.05, 0.945}, {5.1, 6.9, 0.07, 0.05, 0.93}}; auto add = [&](double a, double b) { o.push_back({a, b, 0.05, 0.02, 0.925}); };
  add(13.255, 14.92); for (auto& w : B.side) add(12 + w.x, 12 + w.y); add(9.08, 10.745); for (auto& w : B.side) add(12 - w.y, 12 - w.x); return o;
}
std::vector<double> House::half(bool low) const {
  std::vector<double> s; int n = low ? 18 : 72; for (int i = 0; i <= n; i++) s.push_back(6.0 * i / n);
  auto put = [&](double x) { x = std::fmod(x + 12, 12); if (x > 6) x = 12 - x; s.push_back(x); };
  for (auto& o : openings()) for (int k = 0; k <= (low ? 1 : 7); k++) { double t = low ? k : 1 - std::cos(k / 7.0 * PI / 2); put(o.a + o.r * t); put(o.b - o.r * t); }
  std::sort(s.begin(), s.end()); std::vector<double> u; for (double x : s) if (u.empty() || x - u.back() > 1e-5) u.push_back(x); return u;
}

// ================================================================== building helpers
void Bag::add(Geo g, Mat m) { if (!g || !m) return; for (auto& p : parts) if (p.first == m) { p.second->add(*g); return; } parts.push_back({m, std::make_shared<Geometry>(*g)}); }
void Bag::box(vec3 s, vec3 c, Mat m, double r, vec3 rot) { auto g = r > 0 ? roundBoxGeo(s.x, s.y, s.z, r) : boxGeo(s.x, s.y, s.z); add(g, m, mat4::compose(c, euler(rot.x, rot.y, rot.z), {1, 1, 1})); }
N Bag::node(bool cast) const { auto g = group(); for (auto& p : parts) { auto n = mesh(p.second, p.first); n->cast = cast; g->add(n); } return g; }
Geo outward(Geo g, double y) {
  for (size_t k = 0; k + 2 < g->i.size(); k += 3) { auto P = [&](int j) { auto& p = g->v[g->i[k + j]].p; return vec3{p[0], p[1], p[2]}; }; vec3 a = P(0), b = P(1), c = P(2), m = (a + b + c) / 3; if (dot(cross(b - a, c - a), m - vec3{clamp(m.x, -1.7, 1.7), y, 0}) < 0) std::swap(g->i[k + 1], g->i[k + 2]); } return g;
}
Geo ribbon(const std::vector<vec3>& p, const std::vector<vec3>& n, double w, double off, bool closed) {
  auto g = geometry(); int c = (int)p.size(), m = closed ? c + 1 : c;
  for (int k = 0; k < m; k++) { int q = k % c; vec3 a = closed ? p[(q + c - 1) % c] : p[std::max(0, q - 1)], b = closed ? p[(q + 1) % c] : p[std::min(c - 1, q + 1)], t = normalize(b - a), s = normalize(cross(n[q], t)); vec3 o = p[q] + n[q] * off; g->vert(o - s * (w / 2), n[q], {k / (double)(m - 1), 0}); g->vert(o + s * (w / 2), n[q], {k / (double)(m - 1), 1}); if (k) { uint32_t i = k * 2; g->tri(i - 2, i, i + 1); g->tri(i - 2, i + 1, i - 1); } }
  return g;
}
Geo penRibbon(const std::vector<vec3>& p, const std::vector<vec3>& n, const Pen& width, double off) {
  auto g = geometry(); int c = (int)p.size(); for (int k = 0; k < c; k++) { double u = k / (double)(c - 1), w = width(u) / 2; vec3 t = normalize(p[std::min(c - 1, k + 1)] - p[std::max(0, k - 1)]), s = normalize(cross(n[k], t)), o = p[k] + n[k] * off; g->vert(o - s * w, n[k], {u, 0}); g->vert(o + s * w, n[k], {u, 1}); if (k) { uint32_t i = k * 2; g->tri(i - 2, i, i + 1); g->tri(i - 2, i + 1, i - 1); } } return g;
}
Geo penTube(const std::vector<vec3>& p, const Pen& radius, int seg, bool closed) {
  auto g = geometry(); int c = (int)p.size(), m = closed ? c + 1 : c; vec3 a; for (int k = 0; k < m; k++) {
    int q = k % c; vec3 t = normalize(closed ? p[(q + 1) % c] - p[(q + c - 1) % c] : p[std::min(c - 1, q + 1)] - p[std::max(0, q - 1)]); if (!k) a = std::fabs(t.y) < 0.9 ? vec3{0, 1, 0} : vec3{1, 0, 0}; a = normalize(a - t * dot(a, t)); vec3 b = cross(t, a); double r = radius(k / (double)(m - 1));  // the cross-section is carried along without twisting
    for (int j = 0; j <= seg; j++) { double w = 2 * PI * j / seg; vec3 d = a * std::cos(w) + b * std::sin(w); g->vert(p[q] + d * r, d, {k / (double)(m - 1), j / (double)seg}); if (k && j) { uint32_t i = k * (seg + 1) + j, h = i - seg - 1; g->tri(h - 1, h, i); g->tri(h - 1, i, i - 1); } } } return g;
}
mat4 frame(vec3 p, vec3 x, vec3 y, vec3 z) { mat4 m; double v[16] = {x.x, x.y, x.z, 0, y.x, y.y, y.z, 0, z.x, z.y, z.z, 0, p.x, p.y, p.z, 1}; std::copy(v, v + 16, m.m); return m; }
}  // namespace rk::carkit
