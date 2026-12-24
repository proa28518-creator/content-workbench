// The car seen from the road: panels, pillars, roof, lamps, grille, seams, mirrors, glass.
#include "car_parts.h"

namespace rk::carkit {
using Line2 = std::vector<vec2>;
static Line2 smooth2(const Line2& p, int steps = 8) { std::vector<vec3> q; for (auto& a : p) q.push_back({a.x, a.y, 0}); Line2 o; for (auto& a : catmull(q, steps)) o.push_back({a.x, a.y}); return o; }

// ================================================================== panels
/** Lower body: columns along the car, each running from the sill (or the edge of a wheel arch) over the shoulder to the middle. Open where the cabin sits. */
static Geo panels(const Skin& S, int detail) {
  const BodyShape& B = S.B; struct Col { double q, v0; }; std::vector<Col> C; std::vector<double> Q;
  const int ends = detail == 2 ? 48 : detail ? 12 : 7, mid = detail == 2 ? 70 : detail ? 26 : 12, na = detail == 2 ? 20 : detail ? 8 : 5;
  double xa = B.xf0 - B.sweepF[0] - 0.1, xb = B.xr0 + B.sweepR[0] + 0.1;  // the cabin opening
  for (int i = 0; i <= ends; i++) { Q.push_back(i / (double)ends); Q.push_back(2 + i / (double)ends); }
  for (int i = 1; i < mid; i++) Q.push_back(1 + i / (double)mid);
  Q.push_back(S.qOfX(xa)); Q.push_back(S.qOfX(xb));
  for (double q : Q) { double x = S.station(q).x; bool in = false; for (double w : B.wx) in |= std::fabs(x - w) < B.arch + 0.004; if (!in) C.push_back({q, 0}); }
  for (double w : B.wx) for (int i = 0; i <= na; i++) {  // two columns at each end of an arch: down to the sill, and only down to the arch
    double a = PI * (1 - i / (double)na), q = S.qOfX(w + B.arch * std::cos(a)), v = S.vOfY(q, B.r + B.arch * std::sin(a));
    if (!i) C.push_back({q - 1e-7, 0}); C.push_back({q, v}); if (i == na) C.push_back({q + 1e-7, 0});
  }
  std::sort(C.begin(), C.end(), [](const Col& a, const Col& b) { return a.q < b.q; });
  std::vector<double> up; for (double v = 7.5; v <= 15.001; v += detail == 2 ? 0.25 : detail ? 0.5 : 1.25) up.push_back(std::min(v, 15.));
  int ns = detail == 2 ? 20 : detail ? 7 : 4, rows = ns + (int)up.size(); auto g = geometry();
  for (int side = 1; side >= -1; side -= 2) {
    uint32_t base = (uint32_t)g->v.size();
    for (auto& c : C) for (int j = 0; j < rows; j++) { vec3 p = S.at(c.q, j < ns ? lerp(c.v0, 7.5, j / (double)ns) : up[j - ns], side); g->vert(p, {0, 1, 0}, {p.x, p.y}); }
    for (size_t i = 0; i + 1 < C.size(); i++) {
      if (C[i + 1].q - C[i].q < 1e-6) continue; double x = (S.station(C[i].q).x + S.station(C[i + 1].q).x) / 2;
      for (int j = 0; j + 1 < rows; j++) { if (j >= ns && up[j - ns] >= Skin::BELT - 0.01 && x < xa && x > xb) continue; uint32_t a = base + (uint32_t)(i * rows + j), b = a + rows; g->tri(a, a + 1, b + 1); g->tri(a, b + 1, b); }
    }
  }
  outward(g); g->computeNormals(50); return g;
}
/** Pillars and window frames, 4.5 cm thick, joined to the roof skin so that the roof rail is one soft edge. */
struct HouseGeo { Geo paint, pillar, inner, roofIn, reveal, seal, edge, glassEdge, bead; };
static HouseGeo house(const House& H, int detail) {
  const double T = 0.045; auto half = H.half(detail < 2); std::vector<double> L = half; for (size_t k = half.size() - 1; k-- > 1;) L.push_back(12 - half[k]);
  auto open = H.openings(); int n = (int)L.size();
  auto fit = [](const House::Opening& o, double s) { while (s < o.a - 1e-4) s += 12; while (s > o.b + 1e-4) s -= 12; return clamp(s, o.a, o.b); };
  auto in = [&](double s) -> const House::Opening* { for (auto& o : open) for (int k = -1; k <= 1; k++) if (s + 12 * k > o.a && s + 12 * k < o.b) return &o; return nullptr; };
  HouseGeo G; auto skin = geometry(), pil = geometry(), inn = geometry(); const std::vector<double> V{-0.03, 0.06, 0.2, 0.4, 0.6, 0.8, 0.92, 1};
  auto quad = [&](Geo g, double s0, double s1, double a0, double a1, double b0, double b1, double off) { uint32_t b = (uint32_t)g->v.size(); for (auto [s, v] : {std::pair{s0, a0}, {s1, a1}, {s1, b1}, {s0, b0}}) g->vert(H.at(s, v, off), {0, 1, 0}, {s, v}); g->tri(b, b + 1, b + 2); g->tri(b, b + 2, b + 3); };
  for (int i = 0; i < n; i++) {
    double s0 = L[i], s1 = i + 1 < n ? L[i + 1] : 12, m = (s0 + s1) / 2, h = m > 6 ? 12 - m : m; auto* o = in(m); bool post = std::fabs(h - 3) < 0.22 && !o;  // the post between the side windows is black
    auto band = [&](double a0, double a1, double b0, double b1) { quad(skin, s0, s1, a0, a1, b0, b1, 0); quad(inn, s0, s1, a0, a1, b0, b1, -T); if (post) quad(pil, s0, s1, a0, a1, b0, b1, 0.0015); };
    if (o) { double t0 = fit(*o, s0), t1 = fit(*o, s1); band(-0.03, -0.03, o->lo(t0), o->lo(t1)); band(o->hi(t0), o->hi(t1), 1, 1); } else for (size_t k = 0; k + 1 < V.size(); k++) band(V[k], V[k], V[k + 1], V[k + 1]);
  }
  // roof: from the right rail to the left rail at every station, steep at the rail and flat in the middle
  auto roof = [&](double drop) {
    auto g = geometry(); int nk = detail == 2 ? 28 : detail ? 12 : 6, nt = (int)half.size(); const BodyShape& B = H.B;
    for (int i = 0; i < nt; i++) {
      vec3 a = H.edge(1, half[i]), b = H.edge(1, 12 - half[i]); double xn = clamp((a.x - B.xr1) / (B.xf1 - B.xr1)), f = std::pow(std::max(0., 1 - std::pow(std::fabs(2 * xn - 1), 2.6)), 0.8);
      for (int j = 0; j <= nk; j++) { double k = 2.0 * j / nk - 1, u = (k < 0 ? -1 : 1) * (1 - std::pow(1 - std::fabs(k), 1.9)); vec3 p{a.x, a.y + B.crown * std::pow(std::max(0., 1 - std::pow(std::fabs(u), 2.4)), 0.8) * f - drop, lerp(a.z, b.z, (u + 1) / 2) * (drop ? 0.955 : 1)}; g->vert(p, {0, 1, 0}, {p.x, p.z}); }
    }
    for (int i = 0; i + 1 < nt; i++) for (int j = 0; j < nk; j++) { uint32_t a = i * (nk + 1) + j, b = a + nk + 1; g->tri(a, a + 1, b + 1); g->tri(a, b + 1, b); }
    return outward(g, 0);
  };
  outward(skin); skin->add(*roof(0)); skin->computeNormals(60); outward(pil); pil->computeNormals(60); outward(inn); inn->flip(); inn->computeNormals(50);
  G.paint = skin; G.pillar = pil; G.inner = inn; G.roofIn = roof(T); G.roofIn->flip(); G.roofIn->computeNormals(60);
  // rubber: a flat lip round each opening and the edge that goes into the car
  G.reveal = geometry(); G.seal = geometry(); G.edge = geometry(); G.glassEdge = geometry(); G.bead = geometry();
  for (size_t w = 0; w < open.size(); w++) {
    auto& o = open[w]; std::vector<double> S; for (int turn = -1; turn <= 1; turn++) for (double s : L) { double t = s + 12 * turn; if (t >= o.a - 1e-6 && t <= o.b + 1e-6) S.push_back(clamp(t, o.a, o.b)); }
    std::sort(S.begin(), S.end()); Line2 sv; const double V[] = {0.06, 0.2, 0.4, 0.6, 0.8}; for (double s : S) sv.push_back({s, o.lo(s)}); for (double v : V) if (v > o.lo(o.b) + 0.01) sv.push_back({o.b, v}); for (size_t k = S.size(); k-- > 0;) sv.push_back({S[k], o.hi(S[k])}); for (int k = 4; k >= 0; k--) if (V[k] > o.lo(o.a) + 0.01) sv.push_back({o.a, V[k]});  // the sides follow the bulge of the glass too
    
    std::vector<vec3> P, N; vec3 mid; for (auto& q : sv) { P.push_back(H.at(q.x, q.y)); N.push_back(H.normal(q.x, q.y)); mid += P.back() / (double)sv.size(); }
    G.seal->add(*ribbon(P, N, w < 2 ? 0.010 : 0.021, 0.0018, true)); size_t c = P.size();
    if (w >= 2 && detail == 2) { std::vector<vec3> E; for (size_t k = 0; k < c; k++) { vec3 t = normalize(P[(k + 1) % c] - P[(k + c - 1) % c]), out = normalize(cross(N[k], t)); if (dot(out, P[k] - mid) < 0) out = -out; if (sv[k].y > 0.0575) E.push_back(P[k] + out * 0.0115 + N[k] * 0.0015); } G.edge->add(*tubeGeo(E, 0.0013, 6, 1)); }  // thin line round the top of the side windows
    if (w >= 2 && detail == 2) for (auto [depth, r, lift] : {std::tuple{0.007, 0.0065, 0.004}, {0.022, 0.0045, 0.0}, {0.038, 0.0085, 0.005}}) {  // rubber beads in the frame: outer lip, glass channel, thick inner lip
      std::vector<vec3> E; for (size_t k = 0; k < c; k++) { vec3 t = normalize(P[(k + 1) % c] - P[(k + c - 1) % c]), in = normalize(cross(N[k], t)); if (dot(in, P[k] - mid) > 0) in = -in; E.push_back(P[k] - N[k] * depth + in * lift); } G.bead->add(*tubeGeo(E, r, 10, 1, true)); }
    if (w >= 2 && detail == 2) { std::vector<vec3> E; for (size_t k = 0; k < c; k++) if (sv[k].y < 0.0575) E.push_back(P[k] + vec3{0, 0.0045, 0} - N[k] * 0.0215); if (E.size() > 3) G.glassEdge->add(*tubeGeo(E, 0.0017, 6, 1)); }  // top edge of the pane that is wound down
    for (size_t k = 0; k < c; k++) { size_t q = (k + 1) % c; vec3 a = P[k] + N[k] * 0.002, b = P[q] + N[q] * 0.002, d = P[k] - N[k] * (T + 0.002), e = P[q] - N[q] * (T + 0.002); if (length(b - a) < 1e-5) continue; if (dot(cross(b - a, d - a), mid - a) < 0) G.reveal->quad(b, a, d, e); else G.reveal->quad(a, b, e, d); }
  }
  G.reveal->computeNormals(40); return G;
}

// ================================================================== things stuck on the paint
/** A patch of the nose or tail: f(s, t) gives metres round the outline and height. */
static Geo patch(const Skin& S, int end, const std::function<vec2(double, double)>& f, double off, int nu, int nv) { auto g = outward(gridGeo(nu, nv, [&](double s, double t) { vec2 q = f(s, t); return S.wrap(end, q.x, q.y, off); })); g->computeNormals(60); return g; }
static Geo wrapLine(const Skin& S, int end, const Line2& uy, double w, double off = 0.0016, bool closed = false) { std::vector<vec3> p, n; for (auto& q : uy) { p.push_back(S.wrap(end, q.x, q.y)); n.push_back(S.wrapNormal(end, q.x, q.y)); } return ribbon(p, n, w, off, closed); }
static Geo flankLine(const Skin& S, int side, const Line2& xy, double w, double off = 0.0012, bool closed = false) { std::vector<vec3> p, n; for (auto& q : xy) { p.push_back(S.flank(q.x, q.y, side)); n.push_back(S.flankNormal(q.x, q.y, side)); } return ribbon(p, n, w, off, closed); }
/** The same line with a pen: finely stepped so that it lies on the curved paint without sinking in. */
static Geo flankPen(const Skin& S, int side, const Line2& xy, const Pen& w, double off = 0.0018) { std::vector<vec3> p, n; for (auto& q : xy) { p.push_back(S.flank(q.x, q.y, side)); n.push_back(S.flankNormal(q.x, q.y, side)); } return penRibbon(p, n, w, off); }
static Geo wrapTube(const Skin& S, int end, const Line2& uy, double r, double off, bool closed) { std::vector<vec3> p; for (auto& q : uy) p.push_back(S.wrap(end, q.x, q.y, off)); return tubeGeo(p, r, 8, 1, closed); }
/** Honeycomb of raised walls inside a trapezoid (half widths w0 at y0, w1 at y1). s = cell width. */
static Geo honeycomb(const Skin& S, int end, double y0, double w0, double y1, double w1, double s, double depth) {
  auto g = geometry(); double a = s / std::sqrt(3.0), th = s * 0.1; auto inside = [&](vec2 p) { return p.y > y0 && p.y < y1 && std::fabs(p.x) < lerp(w0, w1, (p.y - y0) / (y1 - y0)); };
  auto wall = [&](vec2 p, vec2 q) {  // a ridge: two sloping faces that meet at the top
    if (!inside((p + q) * 0.5)) return; vec2 d = (q - p) * (1 / length(q - p)), k{-d.y * th, d.x * th}; auto W = [&](vec2 a, double off) { return S.wrap(end, a.x, a.y, off); };
    vec3 A = W(p - k, 0.001), B = W(q - k, 0.001), C = W(q + k, 0.001), D = W(p + k, 0.001), E = W(p, depth), F = W(q, depth); g->quad(A, B, F, E); g->quad(D, E, F, C);
  };
  int ny = (int)((y1 - y0) / (a * 1.5)) + 2, nx = (int)(std::max(w0, w1) / s) + 2;
  for (int j = -1; j <= ny; j++) for (int i = -nx; i <= nx; i++) { vec2 c{(i + (j & 1) * 0.5) * s, y0 + j * a * 1.5}; auto h = [&](int k) { double t = (k + 0.5) * PI / 3; return c + vec2{std::cos(t) * a, std::sin(t) * a}; }; for (int k = 0; k < 3; k++) wall(h(k), h(k + 1)); }
  outward(g); g->computeNormals(20); return g;
}
/** Axes on the nose or tail: x to the right as seen from outside, y up, z out of the paint. */
static mat4 onEnd(const Skin& S, int end, double u, double y, double off) { vec3 n = S.wrapNormal(end, u, y), x = normalize(cross(vec3{0, 1, 0}, n)); return frame(S.wrap(end, u, y, off), x, cross(n, x), n); }
static Geo alongZ(Geo g) { g->rotateX(PI / 2); return g; }
static Line2 span(double a, double b, double y, int n = 24) { Line2 p; for (int i = 0; i <= n; i++) p.push_back({lerp(a, b, i / (double)n), y}); return p; }
/** Outline of a strip given by its lower and upper edge. */
static Line2 rimOf(const std::function<vec2(double, double)>& f, int n) { Line2 p; for (int i = 0; i <= n; i++) p.push_back(f(i / (double)n, 0)); p.push_back(f(1, 0.5)); for (int i = n; i >= 0; i--) p.push_back(f(i / (double)n, 1)); p.push_back(f(0, 0.5)); return p; }

Tex plateTex(const std::string& text) {
  return tex(1024, 512, [&](Canvas& c) {
    c.fillStyle("#eef0fa"); c.fillRect(0, 0, 1024, 512); auto g = c.createLinearGradient(0, 0, 0, 512); g.addColorStop(0, "rgba(110,150,235,.5)"); g.addColorStop(0.42, "rgba(190,205,245,.1)"); g.addColorStop(1, "rgba(255,190,140,.22)"); c.fillStyle(g); c.fillRect(0, 0, 1024, 512);
    c.strokeStyle("#26305c"); c.lineWidth(12); c.beginPath(); c.roundRect(20, 20, 984, 472, 44); c.stroke(); c.textAlign("center"); c.textBaseline("alphabetic");
    c.fillStyle("#2b57b8"); c.font("ArchivoNarrow-Bold", 84); c.letterSpacing(10); c.fillText("HARBOR BAY", 512, 118); c.fillStyle("#1d2350"); c.font("BarlowCondensed-ExtraBold", 300); c.letterSpacing(4); c.fillText(text, 512, 392); c.fillStyle("#5a6390"); c.font("ArchivoNarrow-Bold", 44); c.letterSpacing(6); c.fillText("THE TIDE STATE", 512, 458);
    c.fillStyle("#f0a51c"); c.beginPath(); c.arc(120, 92, 30, 0, 7); c.fill(); c.fillStyle("#1f9c86"); c.beginPath(); c.roundRect(866, 62, 76, 56, 10); c.fill(); c.fillStyle("#9aa3c4"); for (double x : {60., 964.}) { c.beginPath(); c.arc(x, 256, 11, 0, 7); c.fill(); }
  });
}
/** Paint by the direction a panel faces, like a cartoon cel: light on top, deep on the sides, dark underneath, with a soft band of sky where the shoulder rolls over. Top of the picture = facing up. The colours multiply the paint. */
static Tex paintRamp(color c, color pale, color full) {  // left to right: 0 = low on the side, middle = plain paint, 1 = the pale sheen of the sky
  double hi = std::max(c.r, std::max(c.g, c.b)), warm = clamp((std::min(c.r, c.g) - c.b) / std::max(1e-6, hi) * 1.4);  // yellow turns to gold in the shade, other colours only get darker
  struct At { double ny; color k; }; const At R[] = {{-1, mix(color{0.34, 0.34, 0.38}, color{0.40, 0.25, 0.10}, warm)}, {-0.35, mix(color{0.42, 0.42, 0.46}, color{0.50, 0.33, 0.12}, warm)}, {-0.06, mix(color{0.62, 0.62, 0.66}, color{0.74, 0.56, 0.18}, warm)}, {0.10, mix(color{0.70, 0.70, 0.74}, color{0.82, 0.66, 0.22}, warm)}, {0.40, mix(color{0.80, 0.80, 0.84}, color{0.90, 0.80, 0.35}, warm)}, {0.85, {1.03, 1.05, 1}}, {1, {1.03, 1.06, 1}}};
  const color low = mix(color{0.70, 0.70, 0.74}, color{0.78, 0.62, 0.35}, warm);
  return tex(32, 256, [&](Canvas& q) { for (int y = 0; y < 256; y++) for (int x = 0; x < 32; x++) { double n = 1 - 2 * (y + 0.5) / 256, u = (x + 0.5) / 32 * 2 - 1; int i = 0; while (n > R[i + 1].ny) i++; color k = mix(R[i].k, R[i + 1].k, smoothstep(R[i].ny, R[i + 1].ny, n)); auto times = [](color a, color b) { return color{a.r * b.r, a.g * b.g, a.b * b.b}; }; k = times(k, c); if (c.b < 0) k.b = c.b; k = u < 0 ? mix(k, times(k, color{low.r, low.g, c.b < 0 ? 1 : low.b}), -u) : mix(k, pale, u * smoothstep(0.1, 0.6, n)); auto e = [](double v, double full) { v = clamp(std::fabs(full) < 1e-6 ? 0 : v / full); return (float)(v <= 0.0031308 ? v * 12.92 : 1.055 * std::pow(v, 1 / 2.4) - 0.055); }; q.fillStyle(Rgba(e(k.r, full.r), e(k.g, full.g), e(k.b, full.b), 1.f)); q.fillRect(x, y, 1, 1); } });
}
/** Where on paintRamp a spot of the body looks: x = low on the side .. sky sheen, y = which way it faces. */
static vec2 paintAt(const BodyShape& B, vec3 p, double ny) {
  if (p.x > 2.1 && std::fabs(p.z) < 0.62) ny = lerp(ny, std::max(ny, 0.8), smoothstep(B.topAt(p.x) - 0.055, B.topAt(p.x) - 0.034, p.y));  // the front lip of the bonnet stays one clean tone
  double sheen = p.y > B.roof - 0.12 ? 0.75 * smoothstep(-0.65, 0.45, p.z + 0.35 * p.x) : p.x > 0.6 ? 0.95 * smoothstep(2.25, 1.0, p.x + 0.22 * p.z) : 0.5, low = smoothstep(0.74, 0.30, p.y);
  return {0.5 + 0.47 * (sheen * smoothstep(0.35, 0.8, ny) - low * smoothstep(0.5, 0.2, ny)), ny * 0.5 + 0.5};
}
Mats bodyMats(const CarOpt& o) {
  auto S = [](const std::string& c, Surf s) { s.pattern = Pat::None; s.local = true; return surf(c, s); }; auto U = [](const std::string& c, Surf s) { s.pattern = Pat::None; s.local = true; return uniqueMat(c, s); }; Mats m;
  const bool cel = o.col != "#ffffff"; Surf ps{.rough = cel ? 0.22 : 0.36, .ink = 0.5, .emit = 0.07, .sheen = "#3a3a48", .env = 0.05, .key = "paint"}; color top = hex(o.col), c = top; double grey = 0.3 * c.r + 0.6 * c.g + 0.1 * c.b; c = {lerp(grey, c.r, 1.12), lerp(grey, c.g, 1.12), lerp(grey, c.b, 1.12)};  // richer than any screen colour: strong sun washes paint out
  if (!cel) { m.paint = S(o.col, ps); if (m.paint->s.key == "paint") { m.paint->col = c; m.paint->s.key = "vivid"; } } else { double hi = std::max(c.r, std::max(c.g, c.b)); color pale = c * 1.10 + color{0.004, 0.115, 0.05} * hi, full = pale; if (c.b < 0) { full.b = c.b; pale.b = c.b * 0.62; }  // `full` is what white in the ramp stands for; a blue below zero keeps yellow deep in strong sun
    ps.sheen = "#2a261c"; ps.env = 0.03; ps.map = paintRamp(c, pale, full); m.paint = U(o.col, ps); m.paint->col = full; }
  m.gap = U(o.col, {.rough = 0.95, .offset = -3}); m.gap->col = {std::max(0.004, c.r * 0.075), std::max(0.003, c.g * 0.055), std::max(0.004, c.b * 0.06)};  // a seam is a darker shade of the paint, not black
  m.black = S("#100e14", {.rough = 0.6, .sheen = "#3a3e58"}); m.rubber = S("#0a0b12", {.rough = 0.72, .sheen = "#59607e"}); m.gloss = S("#0d0b13", {.rough = 0.25, .sheen = "#3a4060", .env = 0.12}); m.seam = S("#0b0810", {.rough = 0.95, .offset = -1});
  m.chrome = S("#c9cee0", {.rough = 0.22, .metal = 0.5, .env = 0.6}); m.dim = S("#5a5f72", {.rough = 0.3, .metal = 0.4, .env = 0.35}); m.hex = S("#121018", {.rough = 0.8, .sheen = "#2c2c3c", .env = 0.08}); m.hexBack = S("#08070b", {.rough = 0.95});
  m.led = U("#f6f8ff", {.rough = 0.9, .emit = 0.75}); m.ledDim = U("#9aa8d8", {.rough = 0.4, .emit = 0.2}); m.amber = S("#b8560a", {.rough = 0.4, .emit = 0.06}); m.blink = S("#e8780f", {.rough = 0.4, .emit = 0.12}); m.edge = S("#30323e", {.rough = 0.72, .sheen = "#5a6484"}); m.bead = S("#0a0c14", {.rough = 0.72, .sheen = "#76809f"}); m.ink = S("#1a0f06", {.rough = 0.95}); m.gleam = S("#fffdf0", {.rough = 0.95, .opacity = 0.72, .blend = Blend::Alpha, .depthWrite = false, .key = "gleam"}); m.gleamSoft = S("#fffdf0", {.rough = 0.95, .opacity = 0.40, .blend = Blend::Alpha, .depthWrite = false, .key = "gleamSoft"}); m.glassEdge = S("#2c4a55", {.rough = 0.5, .sheen = "#4a7480"}); m.red = U("#d8182c", {.rough = 0.3, .emit = 0.35}); m.redDark = S("#5a0a14", {.rough = 0.2, .env = 0.15});
  m.lens = S("#2a3c70", {.rough = 0.1, .env = 0.7}); m.mirror = S("#8b97bc", {.rough = 0.1, .env = 0.8}); m.plate = m.rearPlate = surf("#ffffff", {.pattern = Pat::None, .rough = 0.6, .map = plateTex(o.plate), .local = true, .key = "plate" + o.plate});
  m.shine = S("#fff3cf", {.map = tex(8, 128, [](Canvas& c) { c.clear(); for (int y = 0; y < 128; y++) { c.fillStyle(Rgba(1, 1, 1, (float)std::pow(std::sin(PI * (y + 0.5) / 128), 2))); c.fillRect(0, y, 8, 1); } }), .opacity = 0.10, .blend = Blend::Add, .depthWrite = false, .unlit = true, .key = "shine"});  // sky lying along the shoulder
  m.cover = S("#cfd8ff", {.rough = 0.08, .env = 0.3, .opacity = 0.03, .blend = Blend::Alpha, .depthWrite = false}); m.lining = S("#8a7362", {.rough = 0.95, .sheen = "#4a4450"}); return m;
}

static void nose(const Skin& S, const Mats& m, int detail, Bag& bag) {
  const double lift = S.B.noseTop() - 0.8; auto Y = [&](double y) { return y + lift * clamp((y - 0.25) / 0.5); }; const bool hero = detail == 2; const int fine = hero ? 3 : 1;
  // the light: one thin bright line right across, a slim lamp at each corner that wraps round to the wing
  const double u0 = 0.385, u1 = 1.02; auto top = [&](double k) { return Y(lerp(0.712, 0.726, k)); }; auto low = [&](double k) { return Y(0.626 + 0.070 * std::pow(clamp((k - 0.15) / 0.85), 2.1)); };
  bag.add(patch(S, 1, [&](double s, double t) { return vec2{lerp(-u0, u0, s), Y(lerp(0.686, 0.716, t))}; }, 0.002, 12 * fine, 1), m.gloss); bag.add(wrapLine(S, 1, span(-u0 - 0.004, u0 + 0.004, Y(0.702)), 0.013, 0.005), m.led); if (detail) for (double y : {0.6875, 0.7165}) bag.add(wrapTube(S, 1, span(-u0, u0, Y(y)), 0.0026, 0.002, false), m.chrome);
  for (int e : {-1, 1}) {
    auto at = [&](double k, double t) { return vec2{e * lerp(u0, u1, k), lerp(low(k), top(k), t)}; }; bag.add(patch(S, 1, at, 0.002, 14 * fine, 2 * fine), m.gloss);
    Line2 day, amb; int n = 10 * fine; for (int i = 0; i <= n; i++) { double k = i / (double)n; day.push_back({e * lerp(u0 + 0.004, u1 - 0.02, k), top(k) - 0.0125}); if (k > 0.52 && k < 0.93) amb.push_back({e * lerp(u0, u1, k), low(k) + 0.012}); }
    bag.add(wrapLine(S, 1, day, 0.012, 0.006), m.led); bag.add(wrapLine(S, 1, {{e * (u0 + 0.012), top(0) - 0.018}, {e * (u0 + 0.012), (top(0) + low(0)) / 2}, {e * (u0 + 0.012), low(0) + 0.008}}, 0.015, 0.0061), m.led); bag.add(wrapLine(S, 1, amb, 0.007, 0.0058), m.amber);
    if (!detail) continue; bag.add(wrapTube(S, 1, rimOf(at, n), 0.0042, 0.003, true), m.dim); if (hero) { Line2 low_; for (int i = 0; i <= 40; i++) low_.push_back({e * lerp(u0 - 0.004, u1 + 0.004, i / 40.), low(i / 40.) - 0.0052}); std::vector<vec3> p; for (auto& q : low_) p.push_back(S.wrap(1, q.x, q.y, 0.002)); bag.add(penTube(p, taper(0.0048, 0.2)), m.ink); }  // weight under the lamp
    for (double u : {u0 + 0.115, u0 + 0.235}) {  // projector lens in its bezel, with a spark
      mat4 F = onEnd(S, 1, e * u, (low(0.2) + top(0.2)) / 2 - 0.006, 0.004); auto up = [&](double z) { return F * mat4::translate({0, 0, z}); };
      bag.add(alongZ(cylinderGeo(0.029, 0.031, 0.008, 28)), m.dim, F); bag.add(torusGeo(0.0275, 0.0032, 8, 36), m.chrome, up(0.004)); bag.add(torusGeo(0.0195, 0.002, 8, 30), m.ledDim, up(0.0055)); bag.add(sphereGeo(0.0175, 20, 12), m.lens, up(0.0005) * mat4::scale({1, 1, 0.75})); bag.add(circleGeo(0.0042, 12), m.led, F * mat4::translate({-0.005, 0.0065, 0.0135}));
    }
    if (!hero) continue; for (int k = 0; k < 3; k++) { double u = u0 + 0.345 + k * 0.045; bag.add(wrapLine(S, 1, {{e * u, low(0.45) + 0.024}, {e * (u + 0.012), top(0.5) - 0.028}}, 0.005, 0.0055), m.dim); }
    bag.add(patch(S, 1, at, 0.0145, 40, 5), m.cover);
  }
  // grille, lower intake, fog lamps in their dark recesses
  auto mesh_ = [&](double y0, double w0, double y1, double w1, double cell, double depth, double rim) {
    auto f = [=](double s, double t) { return vec2{lerp(w0, w1, t) * (2 * s - 1), lerp(y0, y1, t)}; }; bag.add(patch(S, 1, f, detail == 2 ? 0.0012 : 0.012, 10 * fine, hero ? 6 : 3), m.hexBack);  // far cars have coarse panels: hold the grille clear of them
    if (detail) bag.add(wrapTube(S, 1, rimOf(f, 14), rim, 0.001, true), m.gloss); if (hero) bag.add(honeycomb(S, 1, y0, w0, y1, w1, cell, depth), m.hex);
  };
  mesh_(Y(0.350), 0.48, Y(0.608), 0.390, 0.030, 0.0075, 0.007); mesh_(0.272, 0.50, Y(0.318), 0.54, 0.019, 0.007, 0.005);
  if (hero) { rng r(7); for (int i = 0; i < 34; i++) { double y = lerp(Y(0.36), Y(0.60), r()), u = (r() * 2 - 1) * 0.37; if (std::fabs(u) < 0.19 && y < Y(0.54)) continue; bag.add(sphereGeo(lerp(0.0010, 0.0022, r()), 8, 6), m.led, onEnd(S, 1, u, y, 0.008)); } }  // sparks of sun in the mesh
  for (int e : {-1, 1}) { auto f = [&](double s, double t) { return vec2{e * lerp(0.60, 0.80, s), Y(lerp(0.276, 0.322, t)) + 0.008 * s}; }; bag.add(patch(S, 1, f, 0.002, 6 * fine, 2), m.gloss); bag.add(wrapLine(S, 1, {{e * 0.625, Y(0.296)}, {e * 0.70, Y(0.299)}, {e * 0.775, Y(0.302)}}, 0.0105, 0.005), m.led); if (detail) bag.add(wrapTube(S, 1, rimOf(f, 6), 0.0035, 0.001, true), m.gloss); }
  if (hero) { rk::Shape a, b; a.p = {{0.003, -0.020}, {0.030, -0.012}, {0.003, 0.024}}; b.p = {{-0.004, -0.020}, {-0.004, 0.014}, {-0.024, -0.014}}; for (auto* s : {&a, &b}) bag.add(extrudeGeo(*s, {.depth = 0.006, .bevel = 0.0012}), m.chrome, onEnd(S, 1, 0, Y(0.560), 0.010)); }  // own emblem: two sails
  mat4 P = onEnd(S, 1, 0, Y(0.440), 0.016) * mat4::rotate(quat::axis({1, 0, 0}, 0.06)); if (detail) bag.add(roundBoxGeo(0.332, 0.177, 0.012, 0.005), m.gloss, P); bag.add(planeGeo(0.31, 0.155), m.plate, P * mat4::translate({0, 0, 0.0075}));
}
static void tail(const Skin& S, const Mats& m, int detail, Bag& bag) {
  const double lift = S.B.tailTop() - 0.965; auto Y = [&](double y) { return y + lift * clamp((y - 0.4) / 0.4); }; const bool hero = detail == 2; const int fine = hero ? 3 : 1; const double u0 = 0.40, u1 = 1.06;
  auto top = [&](double k) { return Y(lerp(0.812, 0.842, k)); }; auto low = [&](double k) { return Y(lerp(0.728, 0.700, k)); };
  bag.add(patch(S, -1, [&](double s, double t) { return vec2{lerp(-u0, u0, s), Y(lerp(0.757, 0.785, t))}; }, 0.002, 12 * fine, 1), m.gloss); if (hero) bag.add(wrapLine(S, -1, span(-u0, u0, Y(0.771)), 0.008, 0.004), m.red);
  for (int e : {-1, 1}) {  // lamps wrap round the corner: three glowing bars behind dark red glass
    auto at = [&](double k, double t) { return vec2{e * lerp(u0, u1, k), lerp(low(k), top(k), t)}; }; bag.add(patch(S, -1, at, 0.002, 12 * fine, 2 * fine), m.redDark);
    for (int b = 0; b < 3; b++) { Line2 p; for (int i = 0; i <= 12; i++) p.push_back(at(lerp(0.04, 0.95, i / 12.), 0.2 + 0.3 * b)); bag.add(wrapLine(S, -1, p, 0.0165, 0.0065), b == 1 ? m.amber : m.red); }
    if (detail) bag.add(wrapTube(S, -1, rimOf(at, 8 * fine), 0.0045, 0.002, true), m.gloss); if (hero) bag.add(patch(S, -1, at, 0.012, 30, 4), m.cover);
    bag.add(patch(S, -1, [&](double s, double t) { return vec2{e * lerp(0.58, 0.82, s), lerp(0.375, 0.40, t)}; }, 0.003, 6, 1), m.redDark);
  }
  bag.add(patch(S, -1, [&](double s, double t) { double u = lerp(-0.86, 0.86, s); return vec2{u, lerp(0.252, 0.345 + 0.02 * std::pow(std::fabs(u) / 0.86, 3), t)}; }, 0.0025, 20 * fine, 2), m.black);
  if (detail) {  // bumper and boot shut lines, exhaust tips
    bag.add(wrapLine(S, -1, span(-1.08, 1.08, 0.505, 120), 0.005), m.seam); bag.add(wrapLine(S, -1, smooth2({{-0.655, Y(0.69)}, {-0.65, 0.65}, {-0.64, 0.58}, {-0.60, 0.535}, {-0.4, 0.53}, {0, 0.53}, {0.4, 0.53}, {0.60, 0.535}, {0.64, 0.58}, {0.65, 0.65}, {0.655, Y(0.69)}}), 0.005), m.seam);
    for (int e : {-1, 1}) { mat4 F = onEnd(S, -1, e * 0.55, 0.298, -0.012); bag.add(alongZ(cylinderGeo(0.036, 0.036, 0.09, 24, true)), m.chrome, F * mat4::scale({1.5, 0.8, 1})); bag.add(circleGeo(0.034, 24), m.hexBack, F * mat4::translate({0, 0, 0.030}) * mat4::scale({1.5, 0.8, 1})); }
  }
  mat4 P = onEnd(S, -1, 0, 0.635, 0.012); bag.add(planeGeo(0.44, 0.19), m.black, P * mat4::translate({0, 0, -0.0065})); if (detail) bag.add(roundBoxGeo(0.332, 0.177, 0.012, 0.005), m.gloss, P); bag.add(planeGeo(0.31, 0.155), m.plate, P * mat4::translate({0, 0, 0.0075}));
}
/** Door mirror. A shell open at the back: cap in body colour, black underneath, a lit slit across the front, glass set back in a dark gap, on a flat arm. */
static void doorMirror(const Skin& S, const Mats& m, int side, int detail, Bag& bag) {
  const BodyShape& B = S.B; const bool hero = detail == 2; const vec3 at{B.doorF - 0.15, B.topAt(B.doorF - 0.15) + 0.098, side * (B.W / 2 + 0.120)};
  // k = -1 at the car .. 1 at the outer end; a = angle round the section, +90 degrees at the top, 0 in front, -90 below; in = metres inside the skin
  auto skin = [&](double k, double a, double in) {
    double end = std::pow(std::max(0., 1 - std::pow(std::fabs(k), 3.4)), 1 / 3.4), h = (0.066 - in) * lerp(0.86, 1.0, smoothstep(-1, 0.4, k)) * std::max(0.02, end), d = (0.082 - in) * lerp(1.0, 0.80, (k + 1) / 2) * std::max(0.02, end), c = std::cos(a), s = std::sin(a);
    return at + vec3{d * std::pow(std::max(0., c), 0.75) - 0.020 * k - 0.012, h * (s < 0 ? -1 : 1) * std::pow(std::fabs(s), 0.80) + 0.006 * k, side * k * (0.116 - in)}; };
  auto sheet = [&](double a0, double a1, double in, Mat mat) { auto g = gridGeo(hero ? 36 : 10, hero ? 18 : 6, [&](double u, double v) { double k = std::sin((2 * u - 1) * PI / 2); return skin(k, lerp(a0, a1, v), in); }); for (size_t t = 0; t + 2 < g->i.size(); t += 3) { auto P = [&](int j) { auto& p = g->v[g->i[t + j]].p; return vec3{p[0], p[1], p[2]}; }; if (dot(cross(P(1) - P(0), P(2) - P(0)), (P(0) + P(1) + P(2)) / 3 - (at - vec3{0.05, 0, 0})) < 0) std::swap(g->i[t + 1], g->i[t + 2]); } g->computeNormals(60); bag.add(g, mat); return g; };
  sheet(rad(-46), PI / 2, 0, m.paint); sheet(-PI / 2, rad(-46), -0.0012, m.gloss); if (!detail) { sheet(-PI / 2, PI / 2, 0.004, m.black); }
  if (hero) {  // drawn outline: the back of a slightly larger shell. Hardly there on top, heavy underneath
    auto g = gridGeo(40, 22, [&](double u, double v) { double k = std::sin((2 * u - 1) * PI / 2), a = lerp(-PI / 2, PI / 2, v); return skin(k, a, -(0.0006 + 0.0046 * std::pow((1 - std::sin(a)) / 2, 1.3)) * (1 - std::pow(std::fabs(k), 10))); }); double o = 0; for (auto& v : g->v) o += dot(vec3{v.n[0], v.n[1], v.n[2]}, vec3{v.p[0], v.p[1], v.p[2]} - at + vec3{0.05, 0, 0}); if (o > 0) g->flip(); bag.add(g, m.ink); }
  auto inside = std::make_shared<Geometry>(*sheet(-PI / 2, PI / 2, 0.005, m.rubber)); inside->flip(); bag.add(inside, m.rubber);
  std::vector<vec3> rim; for (int i = 0; i <= 40; i++) rim.push_back(skin(0.992 * std::sin((i / 20. - 1) * PI / 2), PI / 2, 0.002)); for (int i = 40; i >= 0; i--) rim.push_back(skin(0.992 * std::sin((i / 20. - 1) * PI / 2), -PI / 2, 0.002)); if (hero) bag.add(penTube(rim, [](double u) { return 0.0012 + 0.0036 * smoothstep(0.44, 0.62, u) * (1 - smoothstep(0.88, 1.0, u)); }, 8, true), m.rubber); else if (detail) bag.add(tubeGeo(rim, 0.0036, 8, 1, true), m.rubber);  // thin on top, full underneath
  bag.add(roundBoxGeo(0.010, 0.088, 0.168, 0.005), m.rubber, mat4::translate(at + vec3{0.004, 0, 0})); bag.add(roundBoxGeo(0.006, 0.080, 0.160, 0.003), m.mirror, mat4::translate(at + vec3{-0.0025, 0, 0}));
  auto across = [&](double k0, double k1, double a, double w, double off, Mat mat) { std::vector<vec3> p, n; for (int i = 0; i <= 24; i++) { double k = lerp(k0, k1, i / 24.); vec3 o = skin(k, a, 0), q = normalize(cross(skin(k + 0.01, a, 0) - skin(k - 0.01, a, 0), skin(k, a + 0.02, 0) - skin(k, a - 0.02, 0))); if (q.x < 0) q = -q; p.push_back(o); n.push_back(q); } bag.add(ribbon(p, n, w, off), mat); };
  if (detail) { across(-0.10, 0.93, rad(-10), 0.0135, 0.0008, m.gloss); across(-0.06, 0.915, rad(-10), 0.0065, 0.0016, m.blink); across(-0.97, 0.97, rad(-45), 0.004, 0.0010, m.seam); }
  // flat arm from the foot of the window to the underside of the shell
  std::vector<std::vector<vec3>> R; for (int i = 0; i <= 12; i++) { double u = i / 12.; vec3 o = catmull({{at.x + 0.030, at.y - 0.104, side * (B.hw0 - 0.01)}, {at.x + 0.018, at.y - 0.094, side * (B.W / 2 - 0.05)}, {at.x + 0.006, at.y - 0.074, at.z - side * 0.110}, {at.x + 0.004, at.y - 0.048, at.z - side * 0.050}}, 4)[i]; double w = lerp(0.046, 0.030, u), h = lerp(0.017, 0.013, u); std::vector<vec3> r; for (int j = 0; j < 16; j++) { double a = 2 * PI * j / 16, c = std::cos(a), s = std::sin(a); r.push_back(o + vec3{w * c, h * (s < 0 ? -1 : 1) * std::pow(std::fabs(s), 0.7), 0}); } R.push_back(r); }
  bag.add(loftGeo(R, true, 50, side < 0), m.gloss); if (hero) bag.box({0.20, 0.052, 0.022}, {at.x + 0.045, at.y - 0.090, side * (B.hw0 + 0.004)}, m.rubber, 0.009);
}
/** The sky mirrored where the side rolls over into the bonnet and the boot: one long soft band, thin at both ends. */
static void shoulderShine(const Skin& S, const Mats& m, Bag& bag) {
  for (int side : {1, -1}) { auto g = gridGeo(120, 6, [&](double u, double v) { double q = lerp(0.62, 2.40, u), k = std::pow(std::sin(PI * clamp(u, 0.004, 0.996)), 0.45); double t = 8.35 + (v - 0.5) * 1.75 * k; const double e = 0.004; vec3 p = S.at(q, t, side), n = normalize(cross(S.at(q + e, t, side) - S.at(q - e, t, side), S.at(q, t + e, side) - S.at(q, t - e, side))); if (n.z * side < 0) n = -n; return p + n * 0.0016; }); double o = 0; for (auto& v : g->v) o += v.n[2] * side; if (o < 0) g->flip(); bag.add(g, m.shine); }
}
/** Hard-edged highlights, as a cartoonist would paint them: a hairline along the edge of the bonnet, and a fine line where the shoulder catches the sun. */
static void gleams(const Skin& S, const Mats& m, Bag& bag) {
  auto onDeck = [&](vec2 a, vec2 mid, vec2 b, double w) { std::vector<vec3> p, n; for (int i = 0; i <= 40; i++) { double u = i / 40.; vec2 q = a * ((1 - u) * (1 - u)) + mid * (2 * u * (1 - u)) + b * (u * u); vec3 o = S.deck(q.x, q.y); p.push_back(o); n.push_back(normalize(S.deck(q.x, q.y, 0.01) - o)); } bag.add(penRibbon(p, n, taper(w, 0.0), 0.0022), m.gleamSoft); };
  onDeck({2.12, -0.700}, {1.76, -0.728}, {1.26, -0.728}, 0.0040);  // the bonnet itself stays plain
  for (int side : {1, -1}) for (vec2 run : {vec2{2.24, 1.60}, vec2{1.50, 0.80}}) {  // two strokes a side, both running out over the door
    std::vector<vec3> p, n; for (int i = 0; i <= 90; i++) { double q = lerp(run.x, run.y, i / 90.), v = 9.05; const double e = 0.004; vec3 o = S.at(q, v, side), N = normalize(cross(S.at(q + e, v, side) - S.at(q - e, v, side), S.at(q, v + e, side) - S.at(q, v - e, side))); if (N.z * side < 0) N = -N; p.push_back(o); n.push_back(N); } bag.add(penRibbon(p, n, taper(0.0052, 0.0), 0.0022), m.gleam); }
}
static void flanks(const Skin& S, const House& H, const Mats& m, int detail, Bag& bag) {
  const BodyShape& B = S.B; const bool hero = detail == 2; const double b = B.bp0, r = B.wx[1] + B.arch, belt = B.topAt(0) - 0.004, gap = hero ? 0.0055 : 0.008; const int st = hero ? 8 : 3;
  for (int side : {1, -1}) {
    // shut lines
    const Line2 door{{B.doorF + 0.005, belt}, {B.doorF, 0.72}, {B.doorF - 0.012, 0.45}, {B.doorF - 0.02, 0.33}, {B.doorF - 0.045, 0.292}, {B.doorF - 0.1, 0.285}, {0.2, 0.285}, {b + 0.09, 0.285}, {b + 0.04, 0.292}, {b + 0.012, 0.33}, {b - 0.002, 0.45}, {b, 0.72}, {b + 0.004, belt}};
    if (!hero) bag.add(flankLine(S, side, smooth2(door, st), gap), m.seam);
    else {  // thin where the light falls on it, fuller along the sill; at the top it runs over the shoulder to the foot of the window
      bag.add(flankPen(S, side, smooth2(door, 24), [](double u) { return 0.0026 + 0.0030 * std::pow(std::sin(PI * u), 1.5); }), m.gap);
      for (double x : {B.doorF + 0.005, b + 0.004}) { std::vector<vec3> p, n; double q = S.qOfX(x), v0 = S.vOfY(q, belt - 0.02); for (int i = 0; i <= 20; i++) { double v = lerp(v0, 11.4, i / 20.); const double e = 0.004; vec3 o = S.at(q, v, side), N = normalize(cross(S.at(q + e, v, side) - S.at(q - e, v, side), S.at(q, v + e, side) - S.at(q, v - e, side))); if (N.y < 0) N = -N; p.push_back(o); n.push_back(N); } bag.add(penRibbon(p, n, [](double u) { return lerp(0.0026, 0.0018, u); }, 0.0018), m.gap); } }
    if (detail) { bag.add(flankLine(S, side, span(r + 0.02, b + 0.10, 0.285, 12), gap), hero ? m.gap : m.seam); bag.add(flankLine(S, side, span(B.doorF - 0.10, B.wx[0] - B.arch - 0.02, 0.285, 8), gap), hero ? m.gap : m.seam); }  // sill line, arch to arch
    if (B.four) bag.add(flankLine(S, side, smooth2({{b + 0.012, 0.31}, {b - 0.03, 0.287}, {b - 0.1, 0.285}, {r + 0.09, 0.285}, {r + 0.045, 0.30}, {r + 0.03, 0.36}, {r, 0.50}, {r - 0.09, 0.66}, {r - 0.2, 0.77}, {r - 0.23, 0.86}, {r - 0.225, belt}}, st), gap), m.seam);
    // rubber moulding under the windows, dark sill
    { std::vector<vec3> p, n; for (int i = 0; i <= 60; i++) { double s = lerp(1.18, 4.8, i / 60.); if (side < 0) s = 12 - s; p.push_back(H.at(s, -0.006)); n.push_back(H.normal(s, 0.03)); } bag.add(ribbon(p, n, 0.024, 0.003), m.rubber); }
    bag.add(flankLine(S, side, span(r + 0.004, B.wx[0] - B.arch - 0.004, B.sill + 0.026, 40), 0.046, 0.002), m.black);
    if (hero) {  // trim strip along the door: black with a bright line
      const double x0 = b + 0.03, x1 = B.doorF - 0.035, y = 0.468; std::vector<std::vector<vec3>> R; for (int i = 0; i <= 40; i++) { double u = i / 40., x = lerp(x0, x1, u), k = std::pow(clamp(std::min(u, 1 - u) * (x1 - x0) / 0.02), 0.5), h = 0.0165; std::vector<vec3> r; for (vec2 q : {vec2{-h, 0}, vec2{-h * 0.86, 0.007}, vec2{-h * 0.4, 0.0098}, vec2{h * 0.4, 0.0098}, vec2{h * 0.86, 0.007}, vec2{h, 0}}) r.push_back(S.flank(x, y + q.x * lerp(0.3, 1, k), side, q.y * k + 0.0003)); R.push_back(r); }
      auto g = loftGeo(R, false, 50); double o = 0; for (auto& v : g->v) o += v.n[2] * side; if (o < 0) g->flip(); bag.add(g, m.gloss); bag.add(flankLine(S, side, span(x0 + 0.012, x1 - 0.012, y + 0.002, 40), 0.0050, 0.0104), m.chrome); }
    for (double w : B.wx) for (int e : {-1, 1}) {  // paint behind the seam where the arch columns meet the full-height ones, so no light shows through
      std::vector<vec3> p, n; for (int i = 0; i <= 24; i++) { double x = w + e * B.arch, y = lerp(B.r, belt - 0.04, i / 24.); p.push_back(S.flank(x, y, side)); n.push_back(S.flankNormal(x, y, side)); } bag.add(ribbon(p, n, 0.008, -0.0005), m.paint); }
    for (double w : B.wx) {  // wheel arch: rolled lip, the edge behind it, the dark well
      std::vector<vec3> p; int na = hero ? 36 : 12; auto put = [&](double x, double y) { p.push_back(S.flank(x, y, side)); };
      put(w - B.arch, B.sill + 0.012); put(w - B.arch, B.r * 0.8); for (int i = 0; i <= na; i++) { double a = PI * (1 - i / (double)na); put(w + B.arch * std::cos(a), B.r + B.arch * std::sin(a)); } put(w + B.arch, B.r * 0.8); put(w + B.arch, B.sill + 0.012);
      if (detail) bag.add(tubeGeo(p, 0.0085, 8, 1), m.paint); auto in = geometry(); vec3 z{0, 0, -side * 0.12}; for (size_t i = 0; i + 1 < p.size(); i++) { in->quad(p[i], p[i + 1], p[i + 1] + z, p[i] + z); in->quad(p[i + 1], p[i], p[i] + z, p[i + 1] + z); } bag.add(in, m.black);
      const double R = B.arch + 0.01, dip = std::asin((B.r - B.sill) / R), z1 = side * (B.W / 2 - 0.07), z0 = side * (B.W / 2 - 0.52); const int nw = hero ? 40 : 16; auto well = geometry(); auto on = [&](int i, double z) { double a = lerp(-dip, PI + dip, i / (double)nw); return vec3{w + R * std::cos(a), B.r + R * std::sin(a), z}; };  // barrel and inner wall, down to the sill
      for (int i = 0; i < nw; i++) { vec3 a = on(i, z1), b = on(i + 1, z1), c = on(i + 1, z0), d = on(i, z0), o{w, B.r, z0}; if (side > 0) { well->quad(a, b, c, d); well->quad(o, d, c, o); } else { well->quad(b, a, d, c); well->quad(o, c, d, o); } } bag.add(well, m.hexBack);
    }
    // pull handles in a shallow dark cup
    std::vector<double> hx{b + 0.11}; if (B.four) hx.push_back(r - 0.09);
    for (double x : hx) { double y = belt - 0.135; if (!detail) { bag.add(flankLine(S, side, {{x, y}, {x + 0.16, y}}, 0.03), m.seam); continue; } if (hero) bag.add(flankLine(S, side, span(x - 0.012, x + 0.172, y - 0.003, 12), 0.034, 0.0009), m.seam); std::vector<vec3> p; for (int i = 0; i <= 16; i++) { double k = i / 16. * 0.16; p.push_back(S.flank(x + k, y, side, 0.004 + 0.012 * smoothstep(0, 0.03, std::min(k, 0.16 - k)))); } bag.add(tubeGeo(p, 0.0095, 10, 1), m.paint); }
    doorMirror(S, m, side, detail, bag);
    if (hero) { bag.add(flankLine(S, side, span(B.doorF + 0.048, B.doorF + 0.152, 0.701, 8), 0.030, 0.0025), m.gloss); bag.add(flankLine(S, side, span(B.doorF + 0.058, B.doorF + 0.142, 0.701, 8), 0.016, 0.0040), m.blink); if (side > 0) bag.add(flankLine(S, side, rk::Shape::roundRect(-1.98, 0.665, -1.82, 0.81, 0.03).p, 0.0032, 0.0012, true), m.gap); }  // indicator, fuel flap
  }
}
static void deckAndRoof(const Skin& S, const House& H, const Mats& m, int detail, Bag& bag) {
  const BodyShape& B = S.B; const bool hero = detail == 2; const double hl = B.L / 2;
  auto deckLine = [&](const Line2& xz, double w) { std::vector<vec3> p, n; for (auto& q : xz) { vec3 a = S.deck(q.x, q.y); p.push_back(a); n.push_back(normalize(S.deck(q.x, q.y, 0.01) - a)); } if (hero) bag.add(penRibbon(p, n, taper(w, 0.45), 0.0034), m.gap); else bag.add(ribbon(p, n, w, 0.0014), m.seam); };
  if (detail) {  // bonnet and boot shut lines
    double c = B.xf0 - B.sweepF[0]; auto h = smooth2({{c - 0.02, 0.755}, {c + 0.4, 0.742}, {hl - 0.75, 0.738}, {hl - 0.28, 0.728}, {hl - 0.150, 0.700}, {hl - 0.105, 0.635}, {hl - 0.094, 0.52}, {hl - 0.085, 0.25}, {hl - 0.082, 0}}, hero ? 20 : 4); Line2 all = h; for (size_t k = h.size() - 1; k-- > 0;) all.push_back({h[k].x, -h[k].y}); deckLine(all, hero ? 0.0046 : 0.008);
    if (B.xr0 > -1.95) for (int e : {-1, 1}) deckLine(smooth2({{B.xr0 + B.sweepR[0] - 0.02, e * 0.70}, {-hl + 0.45, e * 0.675}, {-hl + 0.22, e * 0.64}, {-hl + 0.085, e * 0.60}}), 0.0055);
  }
  // black cowl under the windscreen and shelf under the rear window: both hide the paint that runs on inside
  auto sheet = [&](double s0, double s1, double inX, double out) { bag.add(outward(gridGeo(hero ? 30 : 8, hero ? 6 : 1, [&](double u, double v) { vec3 a = H.edge(0, lerp(s0, s1, u)); return S.deck(lerp(inX, a.x + out, v), clamp(a.z, -0.795, 0.795), 0.005); })), m.black); };
  sheet(10.85, 13.15, B.xf0 - B.sweepF[0] - 0.13, 0.024); sheet(4.85, 7.15, B.xr0 + B.sweepR[0] + 0.13, -0.03);
  if (hero) for (int w = 0; w < 2; w++) {  // wipers lying on the glass
    double s0 = w ? 12.30 : 11.55, s1 = w ? 12.93 : 12.28; std::vector<vec3> arm, blade; for (int i = 0; i <= 10; i++) { double k = i / 10.; arm.push_back(H.at(lerp(s0, (s0 + s1) / 2, k), lerp(-0.01, 0.085, k), 0.020)); blade.push_back(H.at(lerp(s0 + 0.06, s1, k), lerp(0.045, 0.11, k), 0.009)); }
    bag.add(tubeGeo(arm, 0.0055, 8), m.rubber); bag.add(tubeGeo(blade, 0.0048, 8), m.rubber); bag.add(sphereGeo(0.014, 12, 8), m.rubber, mat4::translate(arm[0]));
  }
  if (detail) { auto fin = roundBoxGeo(0.15, 0.045, 0.028, 0.012, 4); for (auto& v : fin->v) { double k = (v.p[1] + 0.0225) / 0.045; v.p[0] = (float)(v.p[0] * (1 - 0.55 * k) - 0.03 * k); v.p[2] *= (float)(1 - 0.5 * k); } bag.add(fin, m.gloss, mat4::translate({B.xr1 + 0.26, B.roof + B.crown * 0.92, 0})); }  // aerial
  if (B.xr0 < -1.95 && B.roof < 1.6) bag.add(roundBoxGeo(0.24, 0.032, B.hw1 * 1.80, 0.014, 4), m.paint, mat4::compose({B.xr1 - 0.03, B.roof + 0.000, 0}, euler(0, 0, 0.07), {1, 1, 1}));  // estate: lip over the rear window
  else if (hero && B.xr0 > -1.95) {  // small lip on the boot lid
    std::vector<std::vector<vec3>> R; for (int i = 0; i <= 40; i++) { double z = lerp(-0.66, 0.66, i / 40.), e = std::fabs(z) / 0.66, k = 1 - std::pow(e, 4), x = -hl + 0.115 + 0.05 * e * e * e; vec3 a = S.deck(x + 0.10, z), t = S.deck(x, z), c = S.deck(x - 0.045, z); R.push_back({a - vec3{0, 0.003, 0}, mix(a, t, 0.5) + vec3{0, 0.012 * k, 0}, t + vec3{-0.004, 0.026 * k, 0}, t + vec3{-0.022, 0.024 * k, 0}, c - vec3{0, 0.004, 0}}); }
    auto g = outward(loftGeo(R, false, 70)); g->computeNormals(70); bag.add(g, m.paint);
  }
  // underside: floor pan and the dark skirt that hangs below the paint
  bag.box({B.L - 1.0, 0.10, B.W * 0.84}, {0, B.sill + 0.03, 0}, m.black); auto sk = geometry();
  for (int side : {1, -1}) for (int i = 0; i < 90; i++) { double q0 = i / 30., q1 = (i + 1) / 30., x = (S.station(q0).x + S.station(q1).x) / 2; bool arch = false; for (double w : B.wx) arch |= std::fabs(x - w) < B.arch; if (arch) continue; auto dn = [&](vec3 p) { return p + vec3{p.x > 1.9 ? -0.03 : p.x < -1.9 ? 0.03 : 0, -0.035, -side * std::min(0.035, std::fabs(p.z) * 0.2)}; }; vec3 a = S.at(q0, 0.02, side), b = S.at(q1, 0.02, side); sk->quad(a, b, dn(b), dn(a)); }
  outward(sk); sk->computeNormals(60); bag.add(sk, m.black);
}
void buildBody(const BodyShape& B, const Mats& m, int detail, Bag& bag) {
  Skin S(B); House H{B}; bag.add(panels(S, detail), m.paint); auto h = house(H, detail); bag.add(h.paint, m.paint); bag.add(h.pillar, m.gloss); bag.add(h.seal, m.rubber); bag.add(h.edge, m.edge); if (detail == 2) { bag.add(h.glassEdge, m.glassEdge); bag.add(h.bead, m.bead); }
  if (detail) { bag.add(h.inner, m.lining); bag.add(h.roofIn, m.lining); bag.add(h.reveal, m.rubber); }
  nose(S, m, detail, bag); tail(S, m, detail, bag); flanks(S, H, m, detail, bag); deckAndRoof(S, H, m, detail, bag); if (detail == 2) { shoulderShine(S, m, bag); gleams(S, m, bag); }
  for (auto& p : bag.parts) if (p.first == m.paint) for (auto& v : p.second->v) { vec2 q = paintAt(B, {v.p[0], v.p[1], v.p[2]}, v.n[1]); v.uv[0] = (float)q.x; v.uv[1] = (float)q.y; }  // paintRamp looks up which way the paint faces
}

// ================================================================== glass
/** What glass looks like in this style: a faint milky film, a few slanted light streaks, a black printed edge. Rear windows are tinted. */
static Tex glassTex(bool screen, bool dark) {
  int W = screen ? 1536 : 768, H = 512; return tex(W, H, [=](Canvas& c) {
    c.clear(); auto g = c.createLinearGradient(0, 0, 0, H); if (dark) { g.addColorStop(0, "rgba(20,24,38,.78)"); g.addColorStop(0.55, "rgba(34,42,62,.60)"); g.addColorStop(1, "rgba(44,54,78,.48)"); } else { g.addColorStop(0, "rgba(146,156,192,.15)"); g.addColorStop(0.5, "rgba(146,156,192,.15)"); g.addColorStop(1, "rgba(140,150,186,.16)"); } c.fillStyle(g); c.fillRect(0, 0, W, H);
    double k = W / 768.; auto streak = [&](double x, double w, float a) {  // slanted light with soft edges
      x *= k; w *= k; const int n = 24; for (int i = 0; i < n; i++) { double u = (i + 0.5) / n, x0 = x + w * i / n; c.fillStyle(Rgba(0.90f, 0.93f, 1.f, (float)(a * smoothstep(0, 0.22, u) * smoothstep(0, 0.22, 1 - u)))); c.beginPath(); c.moveTo(x0, H); c.lineTo(x0 + w / n, H); c.lineTo(x0 + w / n + H * 0.62, 0); c.lineTo(x0 + H * 0.62, 0); c.fill(); } };
    if (screen) { streak(178, 46, 0.055f); streak(238, 15, 0.045f); streak(395, 78, 0.055f); streak(488, 24, 0.04f); streak(590, 120, 0.05f); } else { streak(60, 130, 0.08f); streak(210, 30, 0.07f); }  // on the windscreen: the middle, clear of both faces
    double e = screen ? 15 : 14; c.fillStyle("#0b0a10"); c.fillRect(0, 0, W, e); c.fillRect(0, H - e * 1.5, W, e * 1.5); c.fillRect(0, 0, e, H); c.fillRect(W - e, 0, e, H);
  });
}
N buildGlass(const BodyShape& B, bool openDriver, bool dark) {
  House H{B}; auto g = group(); auto open = H.openings(); size_t driver = 3 + B.side.size(); static std::map<int, Mat> made;
  auto mat = [&](bool screen, bool dk) { Mat& m = made[screen * 2 + dk]; if (!m) m = surf("#ffffff", {.pattern = Pat::None, .rough = 0.1, .side = Side::Double, .map = glassTex(screen, dk), .local = true, .blend = Blend::Alpha, .depthWrite = false, .unlit = true, .key = std::string(screen ? "screen" : "pane") + (dk ? "tint" : "")}); return m; };
  for (size_t w = 0; w < open.size(); w++) {
    if (w == driver && openDriver) continue; auto& o = open[w]; bool big = w < 2; double e = big ? 0.03 : 0.02;
    auto n = mesh(gridGeo(big ? 40 : 14, 8, [&](double s, double t) { return H.at(lerp(o.a - e, o.b + e, s), lerp(o.v0 - 0.02, o.v1 + 0.02, t), -0.016); }), mat(big, dark && w != 0 && w != 2 && w != driver)); n->cast = n->receive = false; n->order = 6; g->add(n);
  }
  return g;
}
}  // namespace rk::carkit
