#include "canvas.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <mutex>
#ifdef _WIN32
// No zlib on this system: the picture goes into the PNG unpacked. Same functions, only the ones savePNG uses.
using uLong = unsigned long; using uLongf = unsigned long; using Bytef = unsigned char;
static uLong compressBound(uLong n) { return n + (n / 65535 + 1) * 5 + 6; }
static uLong crc32(uLong c, const Bytef* d, size_t n) { static const auto T = [] { std::array<uint32_t, 256> t{}; for (uint32_t i = 0; i < 256; i++) { uint32_t v = i; for (int k = 0; k < 8; k++) v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1; t[i] = v; } return t; }(); uint32_t v = ~(uint32_t)c; while (n--) v = T[(v ^ *d++) & 255] ^ (v >> 8); return (uint32_t)~v; }
static void compress2(Bytef* o, uLongf* n, const Bytef* d, uLong len, int) {
  Bytef* const o0 = o; *o++ = 0x78; *o++ = 0x01; uint32_t a = 1, b = 0; for (uLong i = 0; i < len; i++) { a = (a + d[i]) % 65521; b = (b + a) % 65521; }
  for (uLong i = 0; i < len;) { uLong m = std::min<uLong>(65535, len - i); *o++ = i + m == len; *o++ = m & 255; *o++ = m >> 8; *o++ = ~m & 255; *o++ = (~m >> 8) & 255; memcpy(o, d + i, m); o += m; i += m; }
  *o++ = b >> 8; *o++ = b; *o++ = a >> 8; *o++ = a; *n = (uLongf)(o - o0);
}
#else
#include <zlib.h>
#endif

namespace rk {
// ------------------------------------------------------------------ colour
Rgba::Rgba(const char* s) {
  std::string t = s; auto h = [&](size_t i, size_t n) { return (float)(std::stoi(t.substr(i, n), nullptr, 16) / (n == 1 ? 15.0 : 255.0)); };
  if (t == "white") { r = g = b = 1; return; } if (t == "black") { return; } if (t == "transparent") { a = 0; return; }
  if (t[0] == '#') { if (t.size() < 7) { r = h(1, 1); g = h(2, 1); b = h(3, 1); } else { r = h(1, 2); g = h(3, 2); b = h(5, 2); if (t.size() == 9) a = h(7, 2); } return; }
  size_t p = t.find('('); if (p == std::string::npos) return; float v[4] = {0, 0, 0, 1}; int n = 0; const char* q = s + p + 1;
  while (n < 4 && *q && *q != ')') { char* e; v[n++] = strtof(q, &e); q = e; while (*q == ',' || *q == ' ') q++; }
  r = v[0] / 255; g = v[1] / 255; b = v[2] / 255; a = v[3];
}
Rgba mixHex(Rgba a, Rgba b, double t) { float k = (float)t; return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k, a.a + (b.a - a.a) * k}; }
Rgba rgba(Rgba c, double a) { c.a = (float)a; return c; }

// ------------------------------------------------------------------ TrueType
static std::string gFontDir;
struct Font::Impl {
  std::vector<uint8_t> d; std::map<std::string, uint32_t> t; int upm = 1000, nGlyph = 0, nHM = 0, locFmt = 0; uint32_t cmap = 0; int cmapFmt = 0; mutable std::map<uint32_t, Glyph> cache; mutable std::mutex mu;
  uint16_t u16(uint32_t o) const { return o + 1 < d.size() ? d[o] << 8 | d[o + 1] : 0; } int16_t i16(uint32_t o) const { return (int16_t)u16(o); } uint32_t u32(uint32_t o) const { return (uint32_t)u16(o) << 16 | u16(o + 2); }
  int gid(uint32_t c) const {
    if (cmapFmt == 12) { uint32_t n = u32(cmap + 12); for (uint32_t i = 0; i < n; i++) { uint32_t o = cmap + 16 + i * 12; if (c >= u32(o) && c <= u32(o + 4)) return u32(o + 8) + c - u32(o); } return 0; }
    int seg = u16(cmap + 6) / 2; uint32_t e = cmap + 14, s = e + seg * 2 + 2, dl = s + seg * 2, ro = dl + seg * 2;
    for (int i = 0; i < seg; i++) if (c <= u16(e + i * 2)) { if (c < u16(s + i * 2)) return 0; uint16_t r = u16(ro + i * 2); if (!r) return (c + u16(dl + i * 2)) & 0xffff; int g = u16(ro + i * 2 + r + (c - u16(s + i * 2)) * 2); return g ? (g + u16(dl + i * 2)) & 0xffff : 0; }
    return 0;
  }
  void outline(int g, std::vector<std::vector<std::array<double, 3>>>& out, int depth = 0) const {
    uint32_t lo = t.at("loca"), gl = t.at("glyf"), a = locFmt ? u32(lo + g * 4) : u16(lo + g * 2) * 2, b = locFmt ? u32(lo + g * 4 + 4) : u16(lo + g * 2 + 2) * 2; if (a == b || depth > 5) return; uint32_t o = gl + a; int nc = i16(o); o += 10;
    if (nc >= 0) {
      std::vector<int> ends(nc); for (int i = 0; i < nc; i++) ends[i] = u16(o + i * 2); o += nc * 2; o += 2 + u16(o); int n = nc ? ends[nc - 1] + 1 : 0; std::vector<uint8_t> f(n);
      for (int i = 0; i < n;) { uint8_t v = d[o++]; f[i++] = v; if (v & 8) { int r = d[o++]; while (r-- && i < n) f[i++] = v; } }
      std::vector<double> X(n), Y(n); int v = 0; for (int i = 0; i < n; i++) { if (f[i] & 2) { int q = d[o++]; v += f[i] & 16 ? q : -q; } else if (!(f[i] & 16)) { v += i16(o); o += 2; } X[i] = v; } v = 0; for (int i = 0; i < n; i++) { if (f[i] & 4) { int q = d[o++]; v += f[i] & 32 ? q : -q; } else if (!(f[i] & 32)) { v += i16(o); o += 2; } Y[i] = v; }
      int s = 0; for (int e : ends) { std::vector<std::array<double, 3>> c; for (int i = s; i <= e; i++) c.push_back({X[i] / upm, Y[i] / upm, (double)(f[i] & 1)}); s = e + 1; if (c.size() > 1) out.push_back(c); }
    } else for (;;) {
      int fl = u16(o), gi = u16(o + 2); o += 4; double dx, dy, m[4] = {1, 0, 0, 1}; if (fl & 1) { dx = i16(o); dy = i16(o + 2); o += 4; } else { dx = (int8_t)d[o]; dy = (int8_t)d[o + 1]; o += 2; }
      auto f2 = [&] { double q = i16(o) / 16384.0; o += 2; return q; }; if (fl & 8) m[0] = m[3] = f2(); else if (fl & 0x40) { m[0] = f2(); m[3] = f2(); } else if (fl & 0x80) { m[0] = f2(); m[1] = f2(); m[2] = f2(); m[3] = f2(); }
      std::vector<std::vector<std::array<double, 3>>> sub; outline(gi, sub, depth + 1); for (auto& c : sub) { for (auto& p : c) { double x = p[0], y = p[1]; p[0] = m[0] * x + m[2] * y + dx / upm; p[1] = m[1] * x + m[3] * y + dy / upm; } out.push_back(c); }
      if (!(fl & 0x20)) break;
    }
  }
};
const Font& Font::get(const std::string& file) {
  static std::map<std::string, Font> all; static std::mutex mu; std::lock_guard<std::mutex> lk(mu); auto it = all.find(file); if (it != all.end()) return it->second;
  Font f; f.impl = std::make_shared<Impl>(); auto& I = *f.impl; const char* env = getenv("RK_ROOT"); std::string path = std::string(env ? env : ".") + "/assets/fonts/" + file + ".ttf"; std::ifstream in(path, std::ios::binary);
  if (!in) { fprintf(stderr, "font not found: %s\n", path.c_str()); exit(1); } I.d.assign(std::istreambuf_iterator<char>(in), {});
  int n = I.u16(4); for (int i = 0; i < n; i++) { uint32_t o = 12 + i * 16; I.t[std::string((char*)&I.d[o], 4)] = I.u32(o + 8); }
  I.upm = I.u16(I.t["head"] + 18); I.locFmt = I.u16(I.t["head"] + 50); I.nHM = I.u16(I.t["hhea"] + 34); I.nGlyph = I.u16(I.t["maxp"] + 4); f.ascent = I.i16(I.t["hhea"] + 4) / (double)I.upm; f.descent = -I.i16(I.t["hhea"] + 6) / (double)I.upm;
  uint32_t c = I.t["cmap"]; int m = I.u16(c + 2); for (int i = 0; i < m; i++) { uint32_t o = c + I.u32(c + 4 + i * 8 + 4); int fm = I.u16(o); if (fm == 4 && I.cmapFmt != 12) { I.cmap = o; I.cmapFmt = 4; } if (fm == 12) { I.cmap = o; I.cmapFmt = 12; } }
  return all[file] = f;
}
const Font::Glyph& Font::glyph(uint32_t cp) const {
  std::lock_guard<std::mutex> lk(impl->mu); auto it = impl->cache.find(cp); if (it != impl->cache.end()) return it->second; Glyph g; int id = impl->gid(cp); uint32_t hm = impl->t.at("hmtx"); g.advance = impl->u16(hm + std::min(id, impl->nHM - 1) * 4) / (double)impl->upm; impl->outline(id, g.contours); return impl->cache[cp] = g;
}

// ------------------------------------------------------------------ canvas state and paths
Canvas::Canvas(int w, int h) : w(w), h(h), px((size_t)w * h * 4, 0) {}
void Canvas::clear() { std::fill(px.begin(), px.end(), 0); }
void Canvas::save() { stack.push_back(S); }
void Canvas::restore() { if (!stack.empty()) { S = stack.back(); stack.pop_back(); } }
void Canvas::transform(double a, double b, double c, double d, double e, double f) { Affine m = S.m; S.m = {m.a * a + m.c * b, m.b * a + m.d * b, m.a * c + m.c * d, m.b * c + m.d * d, m.a * e + m.c * f + m.e, m.b * e + m.d * f + m.f}; }
void Canvas::setTransform(double a, double b, double c, double d, double e, double f) { S.m = {a, b, c, d, e, f}; }
void Canvas::translate(double x, double y) { transform(1, 0, 0, 1, x, y); }
void Canvas::rotate(double a) { transform(std::cos(a), std::sin(a), -std::sin(a), std::cos(a), 0, 0); }
void Canvas::scale(double x, double y) { transform(x, 0, 0, y, 0, 0); }
void Canvas::beginPath() { path.clear(); has = false; }
void Canvas::pushPoint(double x, double y) { vec2 p = map(x, y); if (path.empty() || path.back().closed) { Sub s; if (!path.empty()) s.p.push_back(path.back().p[0]); path.push_back(s); } path.back().p.push_back(p); cur = {x, y}; has = true; }
void Canvas::moveTo(double x, double y) { path.push_back({}); path.back().p.push_back(map(x, y)); cur = {x, y}; has = true; }
void Canvas::lineTo(double x, double y) { if (!has) return moveTo(x, y); pushPoint(x, y); }
void Canvas::closePath() { if (!path.empty() && path.back().p.size() > 1) path.back().closed = true; }
static double scaleOf(const Affine& m) { return std::sqrt(std::fabs(m.a * m.d - m.b * m.c)) + 1e-9; }
void Canvas::bezierCurveTo(double x1, double y1, double x2, double y2, double x, double y) {
  if (!has) moveTo(x1, y1); vec2 a = cur; double L = (std::hypot(x1 - a.x, y1 - a.y) + std::hypot(x2 - x1, y2 - y1) + std::hypot(x - x2, y - y2)) * scaleOf(S.m); int n = (int)clamp(std::ceil(std::sqrt(L) * 1.3), 4, 90);
  for (int i = 1; i <= n; i++) { double t = i / (double)n, u = 1 - t; pushPoint(u * u * u * a.x + 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t * x, u * u * u * a.y + 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t * y); }
}
void Canvas::quadraticCurveTo(double x1, double y1, double x, double y) { if (!has) moveTo(x1, y1); vec2 a = cur; bezierCurveTo(a.x + (x1 - a.x) * 2 / 3, a.y + (y1 - a.y) * 2 / 3, x + (x1 - x) * 2 / 3, y + (y1 - y) * 2 / 3, x, y); }
void Canvas::ellipse(double x, double y, double rx, double ry, double rot, double a0, double a1, bool ccw) {
  double d = a1 - a0; if (!ccw) { if (d >= 2 * PI) d = 2 * PI; else { d = std::fmod(d, 2 * PI); if (d < 0) d += 2 * PI; } } else { if (d <= -2 * PI) d = -2 * PI; else { d = std::fmod(d, 2 * PI); if (d > 0) d -= 2 * PI; } }
  int n = (int)clamp(std::ceil(std::fabs(d) * std::sqrt(std::max(rx, ry) * scaleOf(S.m)) * 1.5), 6, 400); double c = std::cos(rot), s = std::sin(rot);
  for (int i = 0; i <= n; i++) { double a = a0 + d * i / n, X = std::cos(a) * rx, Y = std::sin(a) * ry; lineTo(x + X * c - Y * s, y + X * s + Y * c); }
}
void Canvas::arc(double x, double y, double r, double a0, double a1, bool ccw) { ellipse(x, y, r, r, 0, a0, a1, ccw); }
void Canvas::rect(double x, double y, double W, double H) { moveTo(x, y); lineTo(x + W, y); lineTo(x + W, y + H); lineTo(x, y + H); closePath(); }
void Canvas::roundRect(double x, double y, double W, double H, double r) { r = std::min(r, std::min(std::fabs(W), std::fabs(H)) / 2); moveTo(x + r, y); lineTo(x + W - r, y); ellipse(x + W - r, y + r, r, r, 0, -PI / 2, 0); ellipse(x + W - r, y + H - r, r, r, 0, 0, PI / 2); ellipse(x + r, y + H - r, r, r, 0, PI / 2, PI); ellipse(x + r, y + r, r, r, 0, PI, PI * 1.5); closePath(); }

// ------------------------------------------------------------------ coverage: 8 sample rows per pixel row, exact horizontal coverage, non-zero winding
void Canvas::raster(const std::vector<Sub>& polys, const std::function<void(int, int, int, const float*)>& span) const {
  constexpr int SS = 8; struct E { double x, dx; int y0, y1, w; }; std::vector<E> es; int lo = h * SS, hi = 0;
  for (auto& s : polys) { size_t n = s.p.size(); if (n < 2) continue; for (size_t i = 0; i < n; i++) { vec2 a = s.p[i], b = s.p[(i + 1) % n]; if (a.y == b.y) continue; int w = 1; if (a.y > b.y) { std::swap(a, b); w = -1; }
    int y0 = (int)std::ceil(clamp(a.y, -1, h + 1) * SS - 0.5), y1 = (int)std::ceil(clamp(b.y, -1, h + 1) * SS - 0.5); y0 = std::max(y0, 0); y1 = std::min(y1, h * SS); if (y0 >= y1) continue; double k = (b.x - a.x) / (b.y - a.y); es.push_back({a.x + ((y0 + 0.5) / SS - a.y) * k, k / SS, y0, y1, w}); lo = std::min(lo, y0); hi = std::max(hi, y1); } }
  if (es.empty()) return; std::sort(es.begin(), es.end(), [](const E& a, const E& b) { return a.y0 < b.y0; });
  std::vector<float> acc(w + 2, 0.f); std::vector<int> act; size_t next = 0; int minx = w, maxx = -1; const float unit = 1.f / SS; std::vector<float> cov(w + 2);
  auto flush = [&](int y) { if (maxx < minx) return; minx = std::max(minx, 0); maxx = std::min(maxx, w - 1); float s = 0; bool any = false; for (int x = minx; x <= maxx; x++) { s += acc[x]; acc[x] = 0; cov[x] = std::min(1.f, std::max(0.f, s)); any |= cov[x] > 0.001f; } acc[maxx + 1] = 0; if (maxx + 2 <= w + 1) acc[std::min(maxx + 2, w + 1)] = 0; if (any) span(y, minx, maxx + 1, cov.data()); minx = w; maxx = -1; };
  for (int sy = lo; sy < hi; sy++) {
    if (sy % SS == 0 && sy > lo) flush(sy / SS - 1);
    while (next < es.size() && es[next].y0 <= sy) act.push_back((int)next++);
    for (size_t i = 0; i < act.size();) { if (es[act[i]].y1 <= sy) { act[i] = act.back(); act.pop_back(); } else i++; }
    for (size_t i = 1; i < act.size(); i++) { int v = act[i]; size_t j = i; while (j && es[act[j - 1]].x > es[v].x) { act[j] = act[j - 1]; j--; } act[j] = v; }
    int wind = 0; double xs = 0;
    for (int id : act) { E& e = es[id]; int was = wind; wind += e.w; if (!was && wind) xs = e.x; else if (was && !wind) {
        double a = clamp(xs, 0, w), b = clamp(e.x, 0, w); if (b > a) { int ia = (int)a, ib = (int)b; minx = std::min(minx, ia); maxx = std::max(maxx, std::min(ib, w - 1));
          // difference buffer: running sum of acc gives the covered length of each pixel
          auto edge = [&](double x, float s) { int i = (int)x; float f = (float)(x - i); acc[i] += s * (1 - f) * unit; acc[i + 1] += s * f * unit; }; edge(a, 1); edge(b, -1); } } }
    for (int id : act) es[id].x += es[id].dx;
  }
  flush((hi - 1) / SS);
}
std::vector<Canvas::Sub> Canvas::strokeOutline(const std::vector<Sub>& in) const {
  // paths are kept in device space; the pen is an ellipse there, so work in user space and map back
  Affine m = S.m; double det = m.a * m.d - m.b * m.c; if (std::fabs(det) < 1e-12) return {}; Affine v{m.d / det, -m.b / det, -m.c / det, m.a / det, 0, 0}; v.e = -(v.a * m.e + v.c * m.f); v.f = -(v.b * m.e + v.d * m.f);
  auto un = [&](vec2 p) { return vec2{v.a * p.x + v.c * p.y + v.e, v.b * p.x + v.d * p.y + v.f}; }; double r = S.lineWidth / 2, sc = scaleOf(m); int full = (int)clamp(std::ceil(2.6 * std::sqrt(r * sc) * 2.2), 8, 120); std::vector<Sub> out;
  auto emit = [&](std::vector<vec2> p) { double A = 0; for (size_t i = 0; i < p.size(); i++) { vec2 a = p[i], b = p[(i + 1) % p.size()]; A += a.x * b.y - b.x * a.y; } if (A < 0) std::reverse(p.begin(), p.end()); Sub s; s.closed = true; for (vec2 q : p) s.p.push_back(map(q.x, q.y)); out.push_back(std::move(s)); };
  auto fan = [&](vec2 c, double a0, double d) { int n = std::max(1, (int)std::ceil(std::fabs(d) / (2 * PI) * full)); std::vector<vec2> p{c}; for (int i = 0; i <= n; i++) { double a = a0 + d * i / n; p.push_back({c.x + std::cos(a) * r, c.y + std::sin(a) * r}); } emit(p); };
  auto one = [&](std::vector<vec2> p, bool closed) {
    std::vector<vec2> q; for (vec2 a : p) if (q.empty() || length(a - q.back()) > 1e-6) q.push_back(a); if (closed && q.size() > 1 && length(q[0] - q.back()) < 1e-6) q.pop_back(); size_t n = q.size();
    if (n == 1) { if (S.cap == "round") fan(q[0], 0, 2 * PI); return; } if (n < 1) return; size_t segs = closed ? n : n - 1;
    for (size_t i = 0; i < segs; i++) { vec2 a = q[i], b = q[(i + 1) % n], d = (b - a) * (1 / length(b - a)); if (!closed && S.cap == "square") { if (i == 0) a = a - d * r; if (i == segs - 1) b = b + d * r; } vec2 o{-d.y * r, d.x * r}; emit({a + o, b + o, b - o, a - o}); }
    for (size_t i = closed ? 0 : 1; i < (closed ? n : n - 1); i++) { vec2 p0 = q[(i + n - 1) % n], c = q[i], p1 = q[(i + 1) % n]; double a0 = std::atan2(c.y - p0.y, c.x - p0.x), a1 = std::atan2(p1.y - c.y, p1.x - c.x), d = std::remainder(a1 - a0, 2 * PI); if (std::fabs(d) < 1e-4) continue; double side = d > 0 ? -PI / 2 : PI / 2;
      if (S.join == "round") fan(c, a0 + side, d); else { vec2 u{c.x + std::cos(a0 + side) * r, c.y + std::sin(a0 + side) * r}, w2{c.x + std::cos(a1 + side) * r, c.y + std::sin(a1 + side) * r}; double ch = std::cos(d / 2); if (S.join == "miter" && ch > 1e-3 && 1 / ch < S.miter) { double am = a0 + side + d / 2, L = r / ch; emit({c, u, {c.x + std::cos(am) * L, c.y + std::sin(am) * L}, w2}); } else emit({c, u, w2}); } }
    if (!closed && S.cap == "round") { double a0 = std::atan2(q[1].y - q[0].y, q[1].x - q[0].x), a1 = std::atan2(q[n - 1].y - q[n - 2].y, q[n - 1].x - q[n - 2].x); fan(q[0], a0 + PI / 2, PI); fan(q[n - 1], a1 - PI / 2, PI); }
  };
  for (auto& s : in) { std::vector<vec2> p; for (vec2 a : s.p) p.push_back(un(a)); if (S.dash.empty()) { one(p, s.closed); continue; }
    if (s.closed) p.push_back(p[0]); std::vector<double> ds = S.dash; if (ds.size() % 2) ds.insert(ds.end(), S.dash.begin(), S.dash.end()); double tot = 0; for (double q : ds) tot += q; if (tot <= 0) { one(p, false); continue; } double off = std::fmod(std::fmod(S.dashOff, tot) + tot, tot); size_t k = 0; while (off >= ds[k]) { off -= ds[k]; k = (k + 1) % ds.size(); } double left = ds[k] - off; std::vector<vec2> run; if (k % 2 == 0) run.push_back(p[0]);
    for (size_t i = 0; i + 1 < p.size(); i++) { vec2 a = p[i], b = p[i + 1]; double L = length(b - a), u = 0; while (L - u > left) { u += left; vec2 q = a + (b - a) * (u / L); if (k % 2 == 0) { run.push_back(q); one(run, false); run.clear(); } else run = {q}; k = (k + 1) % ds.size(); left = ds[k]; } left -= L - u; if (k % 2 == 0) run.push_back(b); } if (k % 2 == 0 && run.size() > 1) one(run, false); }
  return out;
}

// ------------------------------------------------------------------ compositing
static inline Rgba sampleStops(const std::vector<std::pair<double, Rgba>>& s, double t) {
  if (s.empty()) return {0, 0, 0, 0}; if (t <= s[0].first) return s[0].second; for (size_t i = 1; i < s.size(); i++) if (t <= s[i].first) { double d = s[i].first - s[i - 1].first; float k = d > 0 ? (float)((t - s[i - 1].first) / d) : 1.f; const Rgba &a = s[i - 1].second, &b = s[i].second;  // premultiplied blend, like browsers
      float A = a.a + (b.a - a.a) * k; if (A <= 0) return {0, 0, 0, 0}; auto m = [&](float x, float y) { return (x * a.a + (y * b.a - x * a.a) * k) / A; }; return {m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), A}; } return s.back().second;
}
enum Op { OVER, ATOP, DOVER, DOUT, DIN, LIGHTER, MULT };
static Op opOf(const std::string& s) { return s == "source-atop" ? ATOP : s == "destination-over" ? DOVER : s == "destination-out" ? DOUT : s == "destination-in" ? DIN : s == "lighter" ? LIGHTER : s == "multiply" ? MULT : OVER; }
static inline void blend(uint8_t* d, float r, float g, float b, float a, Op op) {  // r g b straight, a = alpha x coverage
  float D[4] = {d[0] / 255.f, d[1] / 255.f, d[2] / 255.f, d[3] / 255.f}, s[4] = {r * a, g * a, b * a, a}, o[4];
  for (int i = 0; i < 4; i++) switch (op) { case OVER: o[i] = s[i] + D[i] * (1 - a); break; case ATOP: o[i] = s[i] * D[3] + D[i] * (1 - a); break; case DOVER: o[i] = D[i] + s[i] * (1 - D[3]); break; case DOUT: o[i] = D[i] * (1 - a); break; case DIN: o[i] = D[i] * a; break; case LIGHTER: o[i] = std::min(1.f, D[i] + s[i]); break;
      case MULT: o[i] = i == 3 ? a + D[3] * (1 - a) : s[i] * (1 - D[3]) + D[i] * (1 - a) + s[i] * D[i]; break; }
  for (int i = 0; i < 4; i++) d[i] = (uint8_t)(std::min(1.f, std::max(0.f, o[i])) * 255.f + 0.5f);
}
static void boxBlur(std::vector<float>& a, int w, int h, int r) { if (r < 1) return; std::vector<float> b(a.size()); for (int pass = 0; pass < 3; pass++) { for (int y = 0; y < h; y++) { float s = 0; for (int x = -r; x < w; x++) { if (x + r < w) s += a[y * w + x + r]; if (x - r - 1 >= 0) s -= a[y * w + x - r - 1]; if (x >= 0) b[y * w + x] = s / (2 * r + 1); } } for (int x = 0; x < w; x++) { float s = 0; for (int y = -r; y < h; y++) { if (y + r < h) s += b[(y + r) * w + x]; if (y - r - 1 >= 0) s -= b[(y - r - 1) * w + x]; if (y >= 0) a[y * w + x] = s / (2 * r + 1); } } } }
void Canvas::paintPolys(const std::vector<Sub>& polys, const Paint& p) {
  Op op = opOf(S.op); const uint8_t* cl = S.clip ? S.clip->data() : nullptr; float ga = (float)S.alpha;
  if (S.shadowBlur > 0 && S.shadowColor.a > 0) { std::vector<float> m((size_t)w * h, 0.f); raster(polys, [&](int y, int x0, int x1, const float* c) { std::copy(c + x0, c + x1, m.begin() + (size_t)y * w + x0); }); boxBlur(m, w, h, std::max(1, (int)std::lround(S.shadowBlur * 0.5 * 0.94))); Rgba k = S.shadowColor; for (int i = 0; i < w * h; i++) if (m[i] > 0.002f) blend(&px[(size_t)i * 4], k.r, k.g, k.b, k.a * ga * m[i] * (cl ? cl[i] / 255.f : 1.f), op); }
  if (!p.g) { Rgba k = p.c; if (k.a * ga <= 0 && op != DIN) return; raster(polys, [&](int y, int x0, int x1, const float* c) { uint8_t* d = &px[((size_t)y * w + x0) * 4]; const uint8_t* q = cl ? cl + (size_t)y * w : nullptr; uint8_t R = (uint8_t)std::lround(clamp(k.r) * 255), G = (uint8_t)std::lround(clamp(k.g) * 255), B = (uint8_t)std::lround(clamp(k.b) * 255); bool solid = op == OVER && k.a * ga >= 0.999f;
      for (int x = x0; x < x1; x++, d += 4) { float a = c[x] * k.a * ga; if (q) a *= q[x] / 255.f; if (a <= 0.0015f) continue; if (solid && a > 0.998f) { d[0] = R; d[1] = G; d[2] = B; d[3] = 255; } else blend(d, k.r, k.g, k.b, a, op); } }); return; }
  const Gradient& g = *p.g; Affine m = S.m; double det = m.a * m.d - m.b * m.c; if (std::fabs(det) < 1e-12) return; Affine v{m.d / det, -m.b / det, -m.c / det, m.a / det, 0, 0}; v.e = -(v.a * m.e + v.c * m.f); v.f = -(v.b * m.e + v.d * m.f);
  Rgba lut[512]; for (int i = 0; i < 512; i++) lut[i] = sampleStops(g.stops, i / 511.0); double dx = g.x1 - g.x0, dy = g.y1 - g.y0, L2 = dx * dx + dy * dy, dr = g.r1 - g.r0, A = L2 - dr * dr;
  raster(polys, [&](int y, int x0, int x1, const float* c) { uint8_t* d = &px[((size_t)y * w + x0) * 4]; const uint8_t* q = cl ? cl + (size_t)y * w : nullptr;
    for (int x = x0; x < x1; x++, d += 4) { float cv = c[x] * ga; if (q) cv *= q[x] / 255.f; if (cv <= 0.0015f) continue; double X = v.a * (x + 0.5) + v.c * (y + 0.5) + v.e - g.x0, Y = v.b * (x + 0.5) + v.d * (y + 0.5) + v.f - g.y0, t;
      if (!g.radial) t = L2 > 0 ? (X * dx + Y * dy) / L2 : 1; else if (L2 < 1e-9) t = std::fabs(dr) > 1e-9 ? (std::sqrt(X * X + Y * Y) - g.r0) / dr : 1; else { double b = X * dx + Y * dy + g.r0 * dr, cc = X * X + Y * Y - g.r0 * g.r0, D = b * b - A * cc; if (D < 0) continue; t = std::fabs(A) < 1e-9 ? cc / (2 * b) : (b + std::sqrt(D)) / A; }
      const Rgba& k = lut[(int)(clamp(t) * 511 + 0.5)]; float a = k.a * cv; if (a > 0.0015f) blend(d, k.r, k.g, k.b, a, op); } });
}
void Canvas::fill() { paintPolys(path, S.fill); }
void Canvas::stroke() { paintPolys(strokeOutline(path), S.stroke); }
void Canvas::clip() { auto m = std::make_shared<std::vector<uint8_t>>((size_t)w * h, 0); const uint8_t* o = S.clip ? S.clip->data() : nullptr; raster(path, [&](int y, int x0, int x1, const float* c) { for (int x = x0; x < x1; x++) { size_t i = (size_t)y * w + x; (*m)[i] = (uint8_t)(c[x] * (o ? o[i] : 255) + 0.5f); } }); S.clip = m; }
void Canvas::fillRect(double x, double y, double W, double H) { std::vector<Sub> s(1); s[0].closed = true; s[0].p = {map(x, y), map(x + W, y), map(x + W, y + H), map(x, y + H)}; paintPolys(s, S.fill); }
void Canvas::strokeRect(double x, double y, double W, double H) { std::vector<Sub> s(1); s[0].closed = true; s[0].p = {map(x, y), map(x + W, y), map(x + W, y + H), map(x, y + H)}; paintPolys(strokeOutline(s), S.stroke); }
void Canvas::clearRect(double x, double y, double W, double H) { auto op = S.op; S.op = "destination-out"; std::vector<Sub> s(1); s[0].closed = true; s[0].p = {map(x, y), map(x + W, y), map(x + W, y + H), map(x, y + H)}; double a = S.alpha, b = S.shadowBlur; S.alpha = 1; S.shadowBlur = 0; paintPolys(s, Paint("#000")); S.op = op; S.alpha = a; S.shadowBlur = b; }

// ------------------------------------------------------------------ text
static std::vector<uint32_t> utf8(const std::string& s) { std::vector<uint32_t> o; for (size_t i = 0; i < s.size();) { uint8_t c = s[i]; int n = c < 0x80 ? 1 : c < 0xe0 ? 2 : c < 0xf0 ? 3 : 4; uint32_t v = n == 1 ? c : c & (0xff >> (n + 1)); for (int k = 1; k < n && i + k < s.size(); k++) v = v << 6 | (s[i + k] & 63); o.push_back(v); i += n; } return o; }
double Canvas::measureText(const std::string& s) const { const Font& f = Font::get(S.font); double W = 0; for (uint32_t c : utf8(s)) W += f.glyph(c).advance * S.fontSize + S.letterSpacing; return W; }
void Canvas::textPath(const std::string& s, double x, double y) {
  const Font& f = Font::get(S.font); double k = S.fontSize, W = measureText(s); if (S.align == "center") x -= W / 2; else if (S.align == "right") x -= W; if (S.baseline == "middle") y += k * 0.355; else if (S.baseline == "top") y += k * f.ascent * 0.9; else if (S.baseline == "bottom") y -= k * f.descent;
  beginPath(); for (uint32_t c : utf8(s)) { const Font::Glyph& g = f.glyph(c); for (auto& q : g.contours) { size_t n = q.size(); auto P = [&](size_t i) { auto& a = q[i % n]; return vec2{x + a[0] * k, y - a[1] * k}; }; auto on = [&](size_t i) { return q[i % n][2] > 0.5; }; size_t st = 0; while (st < n && !on(st)) st++; vec2 a; if (st == n) { st = 0; a = (P(0) + P(n - 1)) * 0.5; moveTo(a.x, a.y); for (size_t i = 0; i < n; i++) { vec2 e = (P(i) + P(i + 1)) * 0.5; quadraticCurveTo(P(i).x, P(i).y, e.x, e.y); } closePath(); continue; }
      a = P(st); moveTo(a.x, a.y); for (size_t i = 1; i <= n; i++) { size_t j = st + i; if (on(j)) { vec2 e = P(j); lineTo(e.x, e.y); } else { vec2 e = on(j + 1) ? P(j + 1) : (P(j) + P(j + 1)) * 0.5; vec2 m = P(j); quadraticCurveTo(m.x, m.y, e.x, e.y); if (on(j + 1)) i++; } } closePath(); }
    x += g.advance * k + S.letterSpacing; }
}
void Canvas::fillText(const std::string& s, double x, double y) { textPath(s, x, y); fill(); }
void Canvas::strokeText(const std::string& s, double x, double y) { textPath(s, x, y); stroke(); }
void Canvas::drawImage(const Canvas& src, double x, double y, double W, double H) {  // box filter when shrinking, bilinear otherwise; axis-aligned or transformed
  Affine o = S.m; save(); transform(W / src.w, 0, 0, H / src.h, x, y); Affine m = S.m; double det = m.a * m.d - m.b * m.c; (void)o; if (std::fabs(det) < 1e-12) { restore(); return; } Affine v{m.d / det, -m.b / det, -m.c / det, m.a / det, 0, 0}; v.e = -(v.a * m.e + v.c * m.f); v.f = -(v.b * m.e + v.d * m.f); Op op = opOf(S.op); const uint8_t* cl = S.clip ? S.clip->data() : nullptr; int n = (int)clamp(std::ceil(std::max(std::hypot(v.a, v.b), std::hypot(v.c, v.d))), 1, 8); std::vector<Sub> s(1); s[0].closed = true; s[0].p = {map(0, 0), map(src.w, 0), map(src.w, src.h), map(0, src.h)}; double ga = S.alpha;
  raster(s, [&](int yy, int x0, int x1, const float* c) { for (int xx = x0; xx < x1; xx++) { float q[4] = {0, 0, 0, 0}; for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { double X = xx + (i + 0.5) / n, Y = yy + (j + 0.5) / n, u = v.a * X + v.c * Y + v.e - 0.5, t = v.b * X + v.d * Y + v.f - 0.5; int iu = (int)std::floor(u), it = (int)std::floor(t); float fu = (float)(u - iu), ft = (float)(t - it); for (int b = 0; b < 2; b++) for (int a = 0; a < 2; a++) { int A = (int)clamp(iu + a, 0, src.w - 1), B = (int)clamp(it + b, 0, src.h - 1); const uint8_t* z = &src.px[((size_t)B * src.w + A) * 4]; float k = (a ? fu : 1 - fu) * (b ? ft : 1 - ft); for (int e = 0; e < 4; e++) q[e] += k * z[e]; } }
      float k = 1.f / (n * n * 255), A = q[3] * k; if (A < 0.002f) continue; size_t id = (size_t)yy * w + xx; blend(&px[id * 4], q[0] * k / A, q[1] * k / A, q[2] * k / A, A * c[xx] * (float)ga * (cl ? cl[id] / 255.f : 1.f), op); } }); restore();
}

// ------------------------------------------------------------------ helpers
void curve(Canvas& c, const Pts& p, bool closed, double k) {
  int n = (int)p.size(); auto at = [&](int i) { return closed ? p[((i % n) + n) % n] : p[std::max(0, std::min(n - 1, i))]; }; c.beginPath(); c.moveTo(p[0].x, p[0].y);
  for (int i = 0; i < (closed ? n : n - 1); i++) { P2 a = at(i - 1), b = at(i), e = at(i + 1), d = at(i + 2); vec2 c1 = b.corner ? vec2{b.x + (e.x - b.x) * k, b.y + (e.y - b.y) * k} : vec2{b.x + (e.x - a.x) * k, b.y + (e.y - a.y) * k}, c2 = e.corner ? vec2{e.x - (e.x - b.x) * k, e.y - (e.y - b.y) * k} : vec2{e.x - (d.x - b.x) * k, e.y - (d.y - b.y) * k}; c.bezierCurveTo(c1.x, c1.y, c2.x, c2.y, e.x, e.y); }
  if (closed) c.closePath();
}
void poly(Canvas& c, const Pts& p, bool closed) { c.beginPath(); for (size_t i = 0; i < p.size(); i++) i ? c.lineTo(p[i].x, p[i].y) : c.moveTo(p[i].x, p[i].y); if (closed) c.closePath(); }
void paint(Canvas& c, const Ink& i) { if (i.hasFill) { c.fillStyle(i.fill); c.fill(); } if (i.hasStroke) { c.strokeStyle(i.stroke); c.lineWidth(i.w); c.lineCap(i.cap); c.lineJoin(i.join); c.stroke(); } }
void line(Canvas& c, const Pts& p, Paint s, double w, bool smooth) { smooth ? curve(c, p, false) : poly(c, p, false); paint(c, strokeInk(s, w)); }
void ell(Canvas& c, double x, double y, double rx, double ry, double rot, const Ink& i) { c.beginPath(); c.ellipse(x, y, std::max(0.01, rx), std::max(0.01, ry), rot, 0, PI * 2); c.closePath(); paint(c, i); }
void at(Canvas& c, const At& a, const std::function<void()>& fn) { c.save(); c.translate(a.x, a.y); c.rotate(rad(a.rot)); c.scale(a.s * a.sx, a.s * a.sy); fn(); c.restore(); }
void clipped(Canvas& c, const std::function<void()>& fn) { c.save(); c.clip(); fn(); c.restore(); }
void radial(Canvas& c, const std::function<double(double)>& r, int n) { c.beginPath(); for (int i = 0; i < n; i++) { double a = i / (double)n * PI * 2, q = r(a), x = std::cos(a) * q, y = std::sin(a) * q; i ? c.lineTo(x, y) : c.moveTo(x, y); } c.closePath(); }
void taper(Canvas& c, vec2 a, vec2 b, vec2 e, double w0, double wm, double w1, Paint fill, int n) {
  Pts L, R; for (int i = 0; i <= n; i++) { double t = i / (double)n, u = 1 - t, x = u * u * a.x + 2 * u * t * b.x + t * t * e.x, y = u * u * a.y + 2 * u * t * b.y + t * t * e.y, dx = 2 * u * (b.x - a.x) + 2 * t * (e.x - b.x), dy = 2 * u * (b.y - a.y) + 2 * t * (e.y - b.y), l = std::hypot(dx, dy); if (l == 0) l = 1; dx /= l; dy /= l; double w = (t < 0.5 ? lerp(w0, wm, std::sin(t * PI)) : lerp(w1, wm, std::sin(t * PI))) / 2; L.push_back({x + dy * w, y - dx * w}); R.push_back({x - dy * w, y + dx * w}); }
  std::reverse(R.begin(), R.end()); L.insert(L.end(), R.begin(), R.end()); poly(c, L); paint(c, bothInk(fill, fill, 0.9));
}
bool savePNG(const std::string& path, int w, int h, const uint8_t* q, bool pre, bool flip) {
  std::vector<uint8_t> raw((size_t)h * (w * 4 + 1)); for (int y = 0; y < h; y++) { uint8_t* o = &raw[(size_t)y * (w * 4 + 1)]; *o++ = 0; const uint8_t* s = q + (size_t)(flip ? h - 1 - y : y) * w * 4; for (int x = 0; x < w; x++, s += 4, o += 4) { int a = s[3]; for (int k = 0; k < 3; k++) o[k] = pre && a ? (uint8_t)std::min(255, s[k] * 255 / a) : s[k]; o[3] = a; } }
  uLongf n = compressBound(raw.size()); std::vector<uint8_t> z(n); compress2(z.data(), &n, raw.data(), raw.size(), 3); FILE* f = fopen(path.c_str(), "wb"); if (!f) return false; auto be = [](uint32_t v, uint8_t* o) { o[0] = v >> 24; o[1] = v >> 16; o[2] = v >> 8; o[3] = v; };
  auto chunk = [&](const char* t, const uint8_t* d, uint32_t len) { uint8_t b[4]; be(len, b); fwrite(b, 1, 4, f); fwrite(t, 1, 4, f); if (len) fwrite(d, 1, len, f); uLong c = crc32(0, (const Bytef*)t, 4); if (len) c = crc32(c, d, len); be((uint32_t)c, b); fwrite(b, 1, 4, f); };
  fwrite("\x89PNG\r\n\x1a\n", 1, 8, f); uint8_t hd[13]; be(w, hd); be(h, hd + 4); hd[8] = 8; hd[9] = 6; hd[10] = hd[11] = hd[12] = 0; chunk("IHDR", hd, 13); chunk("IDAT", z.data(), (uint32_t)n); chunk("IEND", nullptr, 0); fclose(f); return true;
}
}  // namespace rk
