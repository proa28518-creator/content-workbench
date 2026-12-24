// Mesh builders. All shapes face outward with counter-clockwise triangles.
#include "scene.h"
#include <unordered_map>

namespace rk {
static vec3 P(const Vertex& v) { return {v.p[0], v.p[1], v.p[2]}; }
static vec3 Nn(const Vertex& v) { return {v.n[0], v.n[1], v.n[2]}; }
Geo geometry() { return std::make_shared<Geometry>(); }
void Geometry::quad(vec3 a, vec3 b, vec3 c, vec3 d) {
  vec3 n = normalize(cross(b - a, c - a)); uint32_t k = (uint32_t)v.size();
  vert(a, n, {0, 0}); vert(b, n, {1, 0}); vert(c, n, {1, 1}); vert(d, n, {0, 1}); tri(k, k + 1, k + 2); tri(k, k + 2, k + 3);
}
Geometry& Geometry::apply(const mat4& m) {
  for (auto& q : v) { vec3 p = m.point(P(q)), n = normalDir(m, Nn(q)); q.p[0] = (float)p.x; q.p[1] = (float)p.y; q.p[2] = (float)p.z; q.n[0] = (float)n.x; q.n[1] = (float)n.y; q.n[2] = (float)n.z; }
  if (m.det3() < 0) for (size_t k = 0; k + 2 < i.size(); k += 3) std::swap(i[k + 1], i[k + 2]);
  return *this;
}
Geometry& Geometry::flip() { for (auto& q : v) for (float& c : q.n) c = -c; for (size_t k = 0; k + 2 < i.size(); k += 3) std::swap(i[k + 1], i[k + 2]); return *this; }
Geometry& Geometry::add(const Geometry& o) { uint32_t k = (uint32_t)v.size(); v.insert(v.end(), o.v.begin(), o.v.end()); for (uint32_t j : o.i) i.push_back(j + k); return *this; }
Geometry& Geometry::computeNormals(double crease) {
  struct Key { int x, y, z; bool operator==(const Key& o) const { return x == o.x && y == o.y && z == o.z; } }; struct H { size_t operator()(const Key& k) const { return (size_t)k.x * 73856093u ^ (size_t)k.y * 19349663u ^ (size_t)k.z * 83492791u; } };
  size_t nt = i.size() / 3; std::vector<vec3> fn(nt), fu(nt); std::unordered_map<Key, std::vector<uint32_t>, H> at; auto key = [&](uint32_t a) { return Key{(int)std::lround(v[a].p[0] * 2e4), (int)std::lround(v[a].p[1] * 2e4), (int)std::lround(v[a].p[2] * 2e4)}; };
  for (size_t t = 0; t < nt; t++) { vec3 a = P(v[i[t * 3]]), b = P(v[i[t * 3 + 1]]), c = P(v[i[t * 3 + 2]]); fn[t] = cross(b - a, c - a); fu[t] = normalize(fn[t]); for (int k = 0; k < 3; k++) at[key(i[t * 3 + k])].push_back((uint32_t)t); }
  double cs = std::cos(rad(crease)) - 1e-6; std::vector<Vertex> nv; std::vector<uint32_t> ni(i.size()); struct VK { uint32_t src; int a, b, c; bool operator<(const VK& o) const { return std::tie(src, a, b, c) < std::tie(o.src, o.a, o.b, o.c); } }; std::map<VK, uint32_t> done;
  for (size_t t = 0; t < nt; t++) for (int k = 0; k < 3; k++) {
    uint32_t s = i[t * 3 + k]; vec3 n; vec3 here = P(v[s]);
    for (uint32_t o : at[key(s)]) if (o == t || crease >= 180 || dot(fu[o], fu[t]) >= cs) { double w = 1; for (int q = 0; q < 3; q++) if (key(i[o * 3 + q]) == key(s)) { vec3 e1 = normalize(P(v[i[o * 3 + (q + 1) % 3]]) - here), e2 = normalize(P(v[i[o * 3 + (q + 2) % 3]]) - here); w = std::acos(clamp(dot(e1, e2), -1, 1)); break; } n += fu[o] * w; }
    n = normalize(n); if (length(n) < 0.5) n = fu[t]; VK vk{s, (int)std::lround(n.x * 500), (int)std::lround(n.y * 500), (int)std::lround(n.z * 500)}; auto it = done.find(vk);
    if (it == done.end()) { Vertex q = v[s]; q.n[0] = (float)n.x; q.n[1] = (float)n.y; q.n[2] = (float)n.z; it = done.emplace(vk, (uint32_t)nv.size()).first; nv.push_back(q); } ni[t * 3 + k] = it->second;
  }
  v = std::move(nv); i = std::move(ni); return *this;
}

// ------------------------------------------------------------------ basic solids
Geo boxGeo(double w, double h, double d) {
  auto g = geometry(); double x = w / 2, y = h / 2, z = d / 2;
  g->quad({-x, -y, z}, {x, -y, z}, {x, y, z}, {-x, y, z}); g->quad({x, -y, -z}, {-x, -y, -z}, {-x, y, -z}, {x, y, -z});
  g->quad({x, -y, z}, {x, -y, -z}, {x, y, -z}, {x, y, z}); g->quad({-x, -y, -z}, {-x, -y, z}, {-x, y, z}, {-x, y, -z});
  g->quad({-x, y, z}, {x, y, z}, {x, y, -z}, {-x, y, -z}); g->quad({-x, -y, -z}, {x, -y, -z}, {x, -y, z}, {-x, -y, z}); return g;
}
Geo roundBoxGeo(double w, double h, double d, double r, int seg) {  // a cube grid pushed onto a rounded box
  r = std::min(r, std::min(w, std::min(h, d)) / 2); auto g = geometry(); vec3 half{w / 2, h / 2, d / 2}, in{half.x - r, half.y - r, half.z - r}; int n = seg * 2 + 1;
  auto grid = [&](double e) { std::vector<double> a; for (int k = 0; k <= seg; k++) a.push_back(-e - r * std::cos(k / (double)seg * PI / 2)); for (int k = 0; k <= seg; k++) a.push_back(e + r * std::sin(k / (double)seg * PI / 2)); return a; };
  int U[3] = {0, 1, 2}; for (int ax = 0; ax < 3; ax++) for (int sgn = -1; sgn <= 1; sgn += 2) { int a = U[(ax + 1) % 3], b = U[(ax + 2) % 3]; auto A = grid(in[a]), B = grid(in[b]); uint32_t base = (uint32_t)g->v.size();
    for (int j = 0; j <= n; j++) for (int k = 0; k <= n; k++) { vec3 p; p[ax] = sgn * half[ax]; p[a] = A[k]; p[b] = B[j]; vec3 c{clamp(p.x, -in.x, in.x), clamp(p.y, -in.y, in.y), clamp(p.z, -in.z, in.z)}, m = normalize(p - c); g->vert(c + m * r, m, {(p[a] + half[a]) / (2 * half[a]), (p[b] + half[b]) / (2 * half[b])}); }
    for (int j = 0; j < n; j++) for (int k = 0; k < n; k++) { uint32_t q = base + j * (n + 1) + k, e = q + n + 1; if (sgn > 0) { g->tri(q, q + 1, e + 1); g->tri(q, e + 1, e); } else { g->tri(q, e + 1, q + 1); g->tri(q, e, e + 1); } } }
  return g;
}
Geo planeGeo(double w, double h, int sx, int sy) { return gridGeo(sx, sy, [=](double u, double v) { return vec3{(u - 0.5) * w, (v - 0.5) * h, 0}; }); }
Geo circleGeo(double r, int seg, double a0, double len) { auto g = geometry(); g->vert({}, {0, 0, 1}, {0.5, 0.5}); for (int k = 0; k <= seg; k++) { double a = a0 + len * k / seg, c = std::cos(a), s = std::sin(a); g->vert({c * r, s * r, 0}, {0, 0, 1}, {0.5 + c / 2, 0.5 + s / 2}); if (k) g->tri(0, k, k + 1); } return g; }
Geo ringGeo(double r0, double r1, int seg) { auto g = geometry(); for (int k = 0; k <= seg; k++) { double a = 2 * PI * k / seg, c = std::cos(a), s = std::sin(a); g->vert({c * r0, s * r0, 0}, {0, 0, 1}, {0.5 + c * r0 / r1 / 2, 0.5 + s * r0 / r1 / 2}); g->vert({c * r1, s * r1, 0}, {0, 0, 1}, {0.5 + c / 2, 0.5 + s / 2}); if (k) { uint32_t q = (k - 1) * 2; g->tri(q, q + 1, q + 3); g->tri(q, q + 3, q + 2); } } return g; }
Geo cylinderGeo(double rt, double rb, double h, int seg, bool open, double a0, double len) {
  auto g = geometry(); double sl = (rb - rt) / h, nl = std::hypot(1, sl);
  for (int k = 0; k <= seg; k++) { double a = a0 + len * k / seg, s = std::sin(a), c = std::cos(a); vec3 n{s / nl, sl / nl, c / nl}; g->vert({s * rb, -h / 2, c * rb}, n, {k / (double)seg, 0}); g->vert({s * rt, h / 2, c * rt}, n, {k / (double)seg, 1}); if (k) { uint32_t q = (k - 1) * 2; g->tri(q, q + 2, q + 3); g->tri(q, q + 3, q + 1); } }
  if (!open) for (int e = 0; e < 2; e++) { double r = e ? rt : rb, y = e ? h / 2 : -h / 2; if (r <= 0) continue; uint32_t b = (uint32_t)g->v.size(); g->vert({0, y, 0}, {0, e ? 1. : -1., 0}, {0.5, 0.5}); for (int k = 0; k <= seg; k++) { double a = a0 + len * k / seg, s = std::sin(a), c = std::cos(a); g->vert({s * r, y, c * r}, {0, e ? 1. : -1., 0}, {0.5 + s / 2, 0.5 + c / 2}); if (k) e ? g->tri(b, b + k, b + k + 1) : g->tri(b, b + k + 1, b + k); } }
  return g;
}
Geo coneGeo(double r, double h, int seg, bool open) { return cylinderGeo(0, r, h, seg, open); }
Geo sphereGeo(double r, int ws, int hs, double p0, double pl, double t0, double tl) {
  auto g = geometry(); for (int j = 0; j <= hs; j++) for (int k = 0; k <= ws; k++) { double t = t0 + tl * j / hs, a = p0 + pl * k / ws; vec3 n{-std::cos(a) * std::sin(t), std::cos(t), std::sin(a) * std::sin(t)}; g->vert(n * r, n, {k / (double)ws, 1 - j / (double)hs}); }
  for (int j = 0; j < hs; j++) for (int k = 0; k < ws; k++) { uint32_t a = j * (ws + 1) + k + 1, b = a - 1, c = b + ws + 1, d = c + 1; if (j || t0 > 0) g->tri(a, b, d); if (j < hs - 1 || t0 + tl < PI - 1e-9) g->tri(b, c, d); } return g;
}
Geo icoGeo(double r, int detail) {
  double t = (1 + std::sqrt(5.)) / 2; std::vector<vec3> p{{-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0}, {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t}, {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1}}; for (auto& q : p) q = normalize(q);
  std::vector<uint32_t> f{0, 11, 5, 0, 5, 1, 0, 1, 7, 0, 7, 10, 0, 10, 11, 1, 5, 9, 5, 11, 4, 11, 10, 2, 10, 7, 6, 7, 1, 8, 3, 9, 4, 3, 4, 2, 3, 2, 6, 3, 6, 8, 3, 8, 9, 4, 9, 5, 2, 4, 11, 6, 2, 10, 8, 6, 7, 9, 8, 1};
  for (int d = 0; d < detail; d++) { std::map<std::pair<uint32_t, uint32_t>, uint32_t> mid; auto M = [&](uint32_t a, uint32_t b) { auto k = std::minmax(a, b); auto it = mid.find(k); if (it != mid.end()) return it->second; p.push_back(normalize(p[a] + p[b])); return mid[k] = (uint32_t)p.size() - 1; }; std::vector<uint32_t> n; for (size_t k = 0; k < f.size(); k += 3) { uint32_t a = f[k], b = f[k + 1], c = f[k + 2], x = M(a, b), y = M(b, c), z = M(c, a); n.insert(n.end(), {a, x, z, b, y, x, c, z, y, x, y, z}); } f = n; }
  auto g = geometry(); for (auto& q : p) g->vert(q * r, q, {0.5 + std::atan2(q.z, q.x) / (2 * PI), 0.5 + std::asin(q.y) / PI}); g->i = f; return g;
}
Geo torusGeo(double R, double r, int rs, int ts, double arc) {
  auto g = geometry(); for (int j = 0; j <= rs; j++) for (int k = 0; k <= ts; k++) { double u = arc * k / ts, v = 2 * PI * j / rs; vec3 c{std::cos(u) * R, std::sin(u) * R, 0}, p{(R + r * std::cos(v)) * std::cos(u), (R + r * std::cos(v)) * std::sin(u), r * std::sin(v)}; g->vert(p, normalize(p - c), {k / (double)ts, j / (double)rs}); }
  for (int j = 1; j <= rs; j++) for (int k = 1; k <= ts; k++) { uint32_t a = (ts + 1) * j + k - 1, b = (ts + 1) * (j - 1) + k - 1, c = b + 1, d = a + 1; g->tri(a, b, d); g->tri(b, c, d); } return g;
}
Geo capsuleGeo(double r, double len, int seg) { std::vector<vec2> p; int n = std::max(3, seg / 2); for (int k = 0; k <= n; k++) { double a = -PI / 2 + PI / 2 * k / n; p.push_back({std::cos(a) * r, -len / 2 + std::sin(a) * r}); } for (int k = 0; k <= n; k++) { double a = PI / 2 * k / n; p.push_back({std::cos(a) * r, len / 2 + std::sin(a) * r}); } return latheGeo(p, seg); }
Geo latheGeo(const std::vector<vec2>& q, int seg, double a0, double len) {  // profile runs bottom to top for outward faces
  auto g = geometry(); int n = (int)q.size(); bool closed = std::fabs(len - 2 * PI) < 1e-9; (void)closed;
  for (int k = 0; k <= seg; k++) { double a = a0 + len * k / seg; for (int j = 0; j < n; j++) g->vert({std::sin(a) * q[j].x, q[j].y, std::cos(a) * q[j].x}, {0, 1, 0}, {k / (double)seg, j / (double)(n - 1)}); }
  for (int k = 0; k < seg; k++) for (int j = 0; j < n - 1; j++) { uint32_t a = k * n + j, b = a + n; if (q[j].x > 1e-9) g->tri(a, b, b + 1); if (q[j + 1].x > 1e-9) g->tri(a, b + 1, a + 1); } g->computeNormals(38); return g;
}
std::vector<vec3> catmull(const std::vector<vec3>& p, int steps, bool closed) {
  std::vector<vec3> o; int n = (int)p.size(), s = closed ? n : n - 1; auto at = [&](int k) { return closed ? p[((k % n) + n) % n] : k < 0 ? p[0] * 2 - p[1] : k >= n ? p[n - 1] * 2 - p[n - 2] : p[k]; }; if (n < 2) return p;
  for (int k = 0; k < s; k++) { vec3 a = at(k - 1), b = at(k), c = at(k + 1), d = at(k + 2); double t0 = 0, t1 = t0 + std::max(1e-6, std::sqrt(length(b - a))), t2 = t1 + std::max(1e-6, std::sqrt(length(c - b))), t3 = t2 + std::max(1e-6, std::sqrt(length(d - c)));
    for (int j = 0; j < steps; j++) { double t = lerp(t1, t2, j / (double)steps); vec3 A1 = a * ((t1 - t) / (t1 - t0)) + b * ((t - t0) / (t1 - t0)), A2 = b * ((t2 - t) / (t2 - t1)) + c * ((t - t1) / (t2 - t1)), A3 = c * ((t3 - t) / (t3 - t2)) + d * ((t - t2) / (t3 - t2)), B1 = A1 * ((t2 - t) / (t2 - t0)) + A2 * ((t - t0) / (t2 - t0)), B2 = A2 * ((t3 - t) / (t3 - t1)) + A3 * ((t - t1) / (t3 - t1)); o.push_back(B1 * ((t2 - t) / (t2 - t1)) + B2 * ((t - t1) / (t2 - t1))); } }
  if (!closed) o.push_back(p[n - 1]); return o;
}
Geo tubeGeo(const std::vector<vec3>& pts, double r, int seg, int steps, bool closed, bool caps) {
  auto c = pts.size() == 2 && !closed ? pts : catmull(pts, steps > 0 ? steps : 8, closed); int n = (int)c.size(); auto g = geometry(); vec3 prevT, nrm; int rings = closed ? n + 1 : n;
  for (int k = 0; k < rings; k++) { int q = k % n; vec3 t = normalize(closed ? c[(q + 1) % n] - c[(q + n - 1) % n] : c[std::min(q + 1, n - 1)] - c[std::max(q - 1, 0)]); if (!k) nrm = normalize(cross(t, std::fabs(t.y) < 0.9 ? vec3{0, 1, 0} : vec3{1, 0, 0})); else nrm = quat::between(prevT, t) * nrm; nrm = normalize(nrm - t * dot(nrm, t)); prevT = t; vec3 b = cross(t, nrm); for (int j = 0; j <= seg; j++) { double a = 2 * PI * j / seg; vec3 d = nrm * std::cos(a) + b * std::sin(a); g->vert(c[q] + d * r, d, {k / (double)(rings - 1), j / (double)seg}); } }
  for (int k = 0; k + 1 < rings; k++) for (int j = 0; j < seg; j++) { uint32_t a = k * (seg + 1) + j, b = a + seg + 1; g->tri(a, a + 1, b + 1); g->tri(a, b + 1, b); }
  if (caps && !closed) for (int e = 0; e < 2; e++) { int k = e ? n - 1 : 0; vec3 t = normalize(e ? c[n - 1] - c[n - 2] : c[0] - c[1]); uint32_t b = (uint32_t)g->v.size(); g->vert(c[k], t); for (int j = 0; j <= seg; j++) { vec3 p = P(g->v[(size_t)k * (seg + 1) + j]); g->vert(p, t); if (j) e ? g->tri(b, b + j, b + j + 1) : g->tri(b, b + j + 1, b + j); } } return g;
}
Geo gridGeo(int nu, int nv, const std::function<vec3(double, double)>& f, bool flip) {
  auto g = geometry(); const double e = 1e-4; for (int j = 0; j <= nv; j++) for (int k = 0; k <= nu; k++) { double u = k / (double)nu, v = j / (double)nv; vec3 du = f(std::min(1., u + e), v) - f(std::max(0., u - e), v), dv = f(u, std::min(1., v + e)) - f(u, std::max(0., v - e)); vec3 n = cross(du, dv); if (length(n) < 1e-14) { double u2 = clamp(u, 0.01, 0.99), v2 = clamp(v, 0.01, 0.99); n = cross(f(u2 + e, v2) - f(u2 - e, v2), f(u2, v2 + e) - f(u2, v2 - e)); } g->vert(f(u, v), normalize(n), {u, v}); }
  for (int j = 0; j < nv; j++) for (int k = 0; k < nu; k++) { uint32_t a = j * (nu + 1) + k, b = a + nu + 1; g->tri(a, a + 1, b + 1); g->tri(a, b + 1, b); } if (flip) g->flip(); return g;
}
Geo loftGeo(const std::vector<std::vector<vec3>>& R, bool closed, double crease, bool flip) {
  auto g = geometry(); int m = (int)R.size(), n = (int)R[0].size(); for (int k = 0; k < m; k++) for (int j = 0; j < n; j++) g->vert(R[k][j], {0, 1, 0}, {j / (double)(closed ? n : n - 1), k / (double)(m - 1)});
  for (int k = 0; k + 1 < m; k++) for (int j = 0; j < (closed ? n : n - 1); j++) { uint32_t a = k * n + j, b = k * n + (j + 1) % n, c = b + n, d = a + n; if (length(R[k][j] - R[k][(j + 1) % n]) > 1e-7) g->tri(a, b, c); if (length(R[k + 1][j] - R[k + 1][(j + 1) % n]) > 1e-7) g->tri(a, c, d); } if (flip) for (size_t k = 0; k + 2 < g->i.size(); k += 3) std::swap(g->i[k + 1], g->i[k + 2]); g->computeNormals(crease); return g;
}

// ------------------------------------------------------------------ flat outlines
Shape& Shape::bezierTo(double x1, double y1, double x2, double y2, double x, double y, int n) { vec2 a = p.empty() ? vec2{x1, y1} : p.back(); for (int k = 1; k <= n; k++) { double t = k / (double)n, u = 1 - t; p.push_back({u * u * u * a.x + 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t * x, u * u * u * a.y + 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t * y}); } return *this; }
Shape& Shape::quadTo(double x1, double y1, double x, double y, int n) { vec2 a = p.empty() ? vec2{x1, y1} : p.back(); for (int k = 1; k <= n; k++) { double t = k / (double)n, u = 1 - t; p.push_back({u * u * a.x + 2 * u * t * x1 + t * t * x, u * u * a.y + 2 * u * t * y1 + t * t * y}); } return *this; }
Shape& Shape::arc(double x, double y, double r, double a0, double a1, bool cw, int n) { double d = a1 - a0; if (!cw) { while (d < 0) d += 2 * PI; } else while (d > 0) d -= 2 * PI; for (int k = 0; k <= n; k++) { double a = a0 + d * k / n; p.push_back({x + std::cos(a) * r, y + std::sin(a) * r}); } return *this; }
Shape Shape::roundRect(double x0, double y0, double x1, double y1, double r, int n) { Shape s; s.arc(x1 - r, y0 + r, r, -PI / 2, 0, false, n).arc(x1 - r, y1 - r, r, 0, PI / 2, false, n).arc(x0 + r, y1 - r, r, PI / 2, PI, false, n).arc(x0 + r, y0 + r, r, PI, 1.5 * PI, false, n); return s; }
static double area(const std::vector<vec2>& p) { double a = 0; for (size_t k = 0; k < p.size(); k++) { vec2 b = p[k], c = p[(k + 1) % p.size()]; a += b.x * c.y - c.x * b.y; } return a / 2; }
// Ear clipping. Holes are first joined to the outline by a bridge: the shortest straight line that crosses nothing.
std::vector<uint32_t> triangulate(const std::vector<vec2>& outer, const std::vector<std::vector<vec2>>& holes) {
  std::vector<vec2> pt = outer; std::vector<uint32_t> ring(outer.size()); for (size_t k = 0; k < outer.size(); k++) ring[k] = (uint32_t)k;
  if (area(outer) < 0) std::reverse(ring.begin(), ring.end());
  std::vector<std::vector<uint32_t>> left;
  for (auto& h : holes) { std::vector<uint32_t> r; for (auto& q : h) { r.push_back((uint32_t)pt.size()); pt.push_back(q); } if (area(h) > 0) std::reverse(r.begin(), r.end()); left.push_back(r); }
  auto cr = [&](vec2 a, vec2 b, vec2 c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); };
  auto same = [&](vec2 a, vec2 b) { return a.x == b.x && a.y == b.y; };
  const double eps = 1e-12;
  auto onSegment = [&](vec2 p, vec2 a, vec2 b) { return std::fabs(cr(a, b, p)) < 1e-10 && p.x >= std::min(a.x, b.x) - eps && p.x <= std::max(a.x, b.x) + eps && p.y >= std::min(a.y, b.y) - eps && p.y <= std::max(a.y, b.y) + eps; };
  auto blocked = [&](vec2 a, vec2 b, const std::vector<uint32_t>& r) {  // does segment a-b touch this ring anywhere but at its own ends?
    for (size_t k = 0; k < r.size(); k++) { vec2 c = pt[r[k]], d = pt[r[(k + 1) % r.size()]];
      if (!same(c, a) && !same(c, b) && onSegment(c, a, b)) return true;
      if (same(c, a) || same(c, b) || same(d, a) || same(d, b)) continue;
      if ((cr(a, b, c) > 0) != (cr(a, b, d) > 0) && (cr(c, d, a) > 0) != (cr(c, d, b) > 0)) return true; }
    return false; };
  auto opens = [&](size_t k, vec2 m) {  // is m on the inner side of ring corner k?
    size_t n = ring.size(); vec2 a = pt[ring[(k + n - 1) % n]], b = pt[ring[k]], c = pt[ring[(k + 1) % n]];
    return cr(a, b, c) >= 0 ? cr(a, b, m) > 0 && cr(b, c, m) > 0 : cr(a, b, m) > 0 || cr(b, c, m) > 0; };
  while (!left.empty()) {
    struct Try { double d; size_t h, i, k; }; std::vector<Try> all;
    for (size_t h = 0; h < left.size(); h++) for (size_t i = 0; i < left[h].size(); i++) for (size_t k = 0; k < ring.size(); k++) all.push_back({length(pt[left[h][i]] - pt[ring[k]]), h, i, k});
    std::sort(all.begin(), all.end(), [](const Try& a, const Try& b) { return a.d < b.d; }); bool ok = false;
    for (auto& t : all) {
      vec2 a = pt[left[t.h][t.i]], b = pt[ring[t.k]]; if (!opens(t.k, a) || blocked(a, b, ring)) continue;
      bool hit = false; for (auto& r : left) if (blocked(a, b, r)) { hit = true; break; } if (hit) continue;
      std::vector<uint32_t> ins; auto& r = left[t.h]; for (size_t j = 0; j <= r.size(); j++) ins.push_back(r[(t.i + j) % r.size()]); ins.push_back(ring[t.k]);
      ring.insert(ring.begin() + t.k + 1, ins.begin(), ins.end()); left.erase(left.begin() + t.h); ok = true; break; }
    if (!ok) break; }
  std::vector<uint32_t> out; size_t k = 0, fails = 0; int loose = 0;  // loose: second pass lets points lie on the border of an ear
  while (ring.size() > 3) {
    size_t n = ring.size(); if (fails > n) { if (++loose > 2) break; fails = 0; } k %= n;
    uint32_t a = ring[(k + n - 1) % n], b = ring[k], c = ring[(k + 1) % n]; vec2 A = pt[a], B = pt[b], C = pt[c]; double q = cr(A, B, C);
    if (loose && std::fabs(q) <= eps) { ring.erase(ring.begin() + k); fails = 0; loose = 0; continue; }  // a flat corner covers nothing
    bool ear = q > eps; double lim = loose ? eps : -eps;
    if (ear) for (size_t j = 0; j < n; j++) { vec2 p = pt[ring[j]]; if (same(p, A) || same(p, B) || same(p, C)) continue; if (cr(A, B, p) >= lim && cr(B, C, p) >= lim && cr(C, A, p) >= lim) { ear = false; break; } }
    if (ear) { out.insert(out.end(), {a, b, c}); ring.erase(ring.begin() + k); fails = 0; loose = 0; k++; } else { k++; fails++; } }
  if (ring.size() == 3) out.insert(out.end(), {ring[0], ring[1], ring[2]}); return out;
}
Geo shapeGeo(const Shape& s) { auto g = geometry(); for (auto& q : s.p) g->vert({q.x, q.y, 0}, {0, 0, 1}, q); for (auto& h : s.holes) for (auto& q : h) g->vert({q.x, q.y, 0}, {0, 0, 1}, q); g->i = triangulate(s.p, s.holes); return g; }
static std::vector<vec2> inset(const std::vector<vec2>& p, double d) {  // moves a counter-clockwise outline inward by d
  size_t n = p.size(); std::vector<vec2> o(n); for (size_t k = 0; k < n; k++) { vec2 a = p[(k + n - 1) % n], b = p[k], c = p[(k + 1) % n], u = b - a, v = c - b; double lu = length(u), lv = length(v); if (lu < 1e-12) lu = 1; if (lv < 1e-12) lv = 1; vec2 m{-u.y / lu, u.x / lu}, q{-v.y / lv, v.x / lv}, s{m.x + q.x, m.y + q.y}; double l2 = s.x * s.x + s.y * s.y; double kf = l2 > 0.2 ? 2 / l2 : 1; o[k] = b + s * (d * kf); } return o;
}
static std::vector<vec2> tidy(std::vector<vec2> p, bool ccw) { std::vector<vec2> q; for (auto a : p) if (q.empty() || length(a - q.back()) > 1e-7) q.push_back(a); while (q.size() > 1 && length(q[0] - q.back()) < 1e-7) q.pop_back(); if ((area(q) > 0) != ccw) std::reverse(q.begin(), q.end()); return q; }
Geo extrudeGeo(const Shape& s0, const Extrude& o) {
  Shape s; s.p = tidy(s0.p, true); for (auto& h : s0.holes) s.holes.push_back(tidy(h, false)); std::vector<std::pair<double, double>> st;  // (z, inset)
  double b = std::min(o.bevel, o.depth / 2); if (b > 0) { for (int k = 0; k <= o.seg; k++) { double a = PI / 2 * k / o.seg; st.push_back({b - b * std::sin(a), b - b * std::cos(a)}); } std::reverse(st.begin(), st.end()); std::vector<std::pair<double, double>> f; for (int k = 0; k <= o.seg; k++) { double a = PI / 2 * (1 - k / (double)o.seg); f.push_back({b - b * std::sin(a), b - b * std::cos(a)}); } st.clear(); for (int k = 0; k <= o.seg; k++) { double a = PI / 2 * k / o.seg; st.push_back({b * (1 - std::cos(a)), b * (1 - std::sin(a))}); } for (int k = 0; k <= o.seg; k++) { double a = PI / 2 * k / o.seg; st.push_back({o.depth - b * (1 - std::sin(a)), b * (1 - std::cos(a))}); } } else st = {{0, 0}, {o.depth, 0}};
  auto g = geometry(); auto side = [&](const std::vector<vec2>& p) { uint32_t base = (uint32_t)g->v.size(); size_t n = p.size(); for (auto& q : st) { auto r = q.second > 0 ? inset(p, q.second) : p; for (auto& a : r) g->vert({a.x, a.y, q.first}, {0, 0, 1}, a); } for (size_t j = 0; j + 1 < st.size(); j++) for (size_t k = 0; k < n; k++) { uint32_t a = base + (uint32_t)(j * n + k), c = base + (uint32_t)(j * n + (k + 1) % n); g->tri(a, c, c + (uint32_t)n); g->tri(a, c + (uint32_t)n, a + (uint32_t)n); } };
  side(s.p); for (auto& h : s.holes) side(h);
  for (int e = 0; e < 2; e++) { double in = e ? st.back().second : st[0].second, z = e ? o.depth : 0; Shape c; c.p = in > 0 ? inset(s.p, in) : s.p; for (auto& h : s.holes) c.holes.push_back(in > 0 ? inset(h, in) : h); auto f = shapeGeo(c); f->translate(0, 0, z); if (!e) f->flip(); g->add(*f); }
  g->computeNormals(o.crease); return g;
}
}  // namespace rk
