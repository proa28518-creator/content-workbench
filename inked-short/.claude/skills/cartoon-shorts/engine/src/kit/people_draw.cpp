// Paints one frame of a figure: head, hair, torso, limbs, seat belt. Line rules:
// the figure is a thick cut-out: its whole silhouette is dragged toward the shade side, so head, hair and body get a contour of 4 units there where the light comes from and 16 opposite. limbs 5.5 % of the head's width, hands plain discs twice the arm, shade a soft blue that creeps in from the edge.
#include "people_int.h"

namespace rk::people {

// ------------------------------------------------------------------ cut-out thickness
/** Figures are thick cut-outs: seen from the side their edge shows as a band of ink. wall = how far the back face slides, in units. */
static void thickness(Canvas& c, vec2 wall, double rot, const std::function<void()>& silhouette) {
  double len = length(wall); if (len < 0.4) return; double a = rad(-rot); vec2 w{wall.x * std::cos(a) - wall.y * std::sin(a), wall.x * std::sin(a) + wall.y * std::cos(a)};
  int n = std::max(2, (int)std::ceil(len / 3)); for (int i = n; i > 0; i--) { c.save(); c.translate(w.x * i / n, w.y * i / n); silhouette(); c.restore(); }
}

// ------------------------------------------------------------------ head
/** Which way the ink side of the cut-out shows: with the shade, but always low. wall = extra when the camera looks at the figure from the side. */
static vec2 inkSide(const Light& L, vec2 wall) { double a = rad(L.ang); vec2 d{0.9 * std::cos(a), 0.44 + 0.56 * std::sin(a)}; d = d * (1 / length(d)); vec2 w = d * FAT + wall * 0.45; double l = length(w); return w * (clamp(l, FAT * 0.8, FAT) / l); }
constexpr double LOCK = 0.55;   // a lock of hair is thinner paper than the head: its shade side gets 9 units instead of 14, or a big quiff ends in a black slab
/** Radius of the head in direction a. The cut turns a little with the head, so a turning head keeps changing shape. */
static double headR(double a, const HeadCut& h, double yaw) { double r = 1; for (int n = 0; n < 5; n++) r += h.k[n][0] * 0.01 * std::cos((n + 2) * (a - rad(h.k[n][1] + yaw * 14))); return 101 * r; }
/** The paper gives: a dropped jaw makes the head longer, a hard start drags the cheeks back, where they flap. */
struct Pull { double jaw = 0, slam = 0, time = 0, yaw = 0; double at(double a) const {
  if (jaw <= 0 && slam <= 0) return 0; double down = std::max(0.0, std::sin(a)), r = jaw * std::pow(down, 3.2);
  if (slam > 0) for (int s : {-1, 1}) { double d = std::remainder(a - (s > 0 ? rad(24) : PI - rad(24)), 2 * PI) / rad(21), back = 1 - 0.75 * clamp(yaw * s * 1.4); r += slam * back * (12 + 5 * std::sin(time * 47 + s * 1.3) + 2.5 * std::sin(time * 29 + s)) * std::exp(-d * d); }
  return r; } };
static Pull pullOf(const Fig& f) { return {f.face.skin.jaw, f.slam, f.time, f.s.yaw}; }
static void headPath(Canvas& c, const HeadCut& h, double yaw, const Pull& q = {}) { radial(c, [&](double a) { return headR(a, h, yaw) + q.at(a); }, 120); }
static void shadeHead(Canvas& c, const Light& L, double rot) {   // fills the current path (much cheaper than a clip and a big rectangle)
  double a = rad(L.ang - rot); vec2 d{std::cos(a), std::sin(a)};
  Gradient g = c.createRadialGradient(-d.x * 44, -d.y * 44, 88, -d.x * 44, -d.y * 44, 156);                       // soft shade: starts near the edge, deepest on the rim
  g.addColorStop(0, rgba(L.shade, 0)).addColorStop(0.3, rgba(L.shade, L.amt * 0.12)).addColorStop(0.6, rgba(L.shade, L.amt * 0.45)).addColorStop(0.86, rgba(L.shade, L.amt * 0.95)).addColorStop(1, rgba(mixHex(L.shade, "#86aeff", 0.5), L.amt));
  c.fillStyle(Paint(g)); c.fill();
}

// ------------------------------------------------------------------ hair
static vec3 hairPoint(double lonDeg, double y) { double k = std::sqrt(std::max(0.0, 1 - y * y / 11000)), a = rad(lonDeg); return {100 * k * std::sin(a), y, 100 * k * std::cos(a)}; }
/** Smooth copy of the hairline with corners kept, as points on the head ball. */
static std::vector<vec3> hairline(const Hair& h) {
  std::vector<vec3> out; int n = (int)h.line.size(); auto P = [&](int i) { auto& q = h.line[std::clamp(i, 0, n - 1)]; return vec2{q.x, q.y}; };
  for (int i = 0; i + 1 < n; i++) for (int s = 0; s < 8; s++) {
    double t = s / 8.0, t2 = t * t, t3 = t2 * t; vec2 a = P(i - 1), b = P(i), d = P(i + 1), e = P(i + 2); if (h.line[i].corner) a = b; if (h.line[i + 1].corner) e = d;
    vec2 q = (b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * t2 + (b * 3 - a - d * 3 + e) * t3) * 0.5; out.push_back(hairPoint(q.x, q.y));
  }
  out.push_back(hairPoint(h.line.back().x, h.line.back().y)); return out;
}
/** The part of the hair cap we can see: along the visible hairline, then back over the top of the head. */
/** A brow that shoots up wrinkles the forehead: the hair over it moves up too, so brow and hair stay two shapes. */
static double lifted(double y, double up) { return y - up * smoothstep(-25, -55, y) * (1 - 0.6 * smoothstep(-75, -140, y)); }   // the hairline gives way, the crest stays under the roof
/** Seen from close by the outline of curly hair is uneven; a hard start presses it back and out, where it flutters. */
static double closeCap(const Hair& h, const Fig& f, double t, double up) {
  double r = f.close * h.ragged * (0.6 * std::sin(t * 7.3 + 1.1 + f.s.yaw * 3) + 0.45 * std::sin(t * 12.7 + 0.4)); if (f.slam > 0) { double side = std::fabs(std::cos(t)); r += f.slam * (up * -9 * (1 - side) + side * up * 15 + up * 6 * std::sin(f.time * 41 + t * 9)); } if (f.wind > 0 && h.locks.empty()) r += f.wind * up * (3 + 4 * std::sin(f.time * 23 - t * 5) + 2 * std::sin(f.time * 37 + t * 11)); return r;   // short curls tremble in the wind
}
static Pts capShape(const Hair& h, const HeadCut& cut, double yaw, double pitch, double up, const Fig* F = nullptr) {
  auto L = hairline(h); for (auto& p : L) p.y = lifted(p.y, up); std::vector<vec3> w; for (auto& p : L) w.push_back(turnHead(p, yaw, pitch));
  int n = (int)w.size(), mid = 0; for (int i = 0; i < n; i++) if (w[i].z > w[mid].z) mid = i;                    // the point facing us most, then outward both ways until the line goes behind the head
  int a = mid, b = mid; while (a > 0 && w[a - 1].z > 0) a--; while (b < n - 1 && w[b + 1].z > 0) b++;
  Pts p; for (int i = a; i <= b; i++) p.push_back({w[i].x, w[i].y});
  double a0 = std::atan2(w[b].y, w[b].x), a1 = std::atan2(w[a].y, w[a].x); while (a1 > a0) a1 -= 2 * PI; while (a0 - a1 > 2 * PI) a1 += 2 * PI;     // from the right end counter-clockwise over the top to the left end
  int m = std::max(8, (int)((a0 - a1) / 0.045)); for (int i = 0; i <= m; i++) {
    double u = i / double(m), t = lerp(a0, a1, u), up = std::max(0.0, -std::sin(t)), edge = std::min(1.0, std::min(u, 1 - u) * 9);
    double bump = h.bumps ? h.bump * (0.5 + 0.5 * std::cos(t * h.bumps + yaw * 5)) * edge : 0; double r = headR(t, cut, yaw) + (h.volume + h.top * up * up) * edge + 0.6 + bump; if (F && (F->close > 0 || F->slam > 0 || (F->wind > 0 && h.locks.empty()))) r += closeCap(h, *F, t, up) * edge; p.push_back({std::cos(t) * r, std::sin(t) * r});
  }
  return p;
}
static Pts project(const std::vector<P3>& l, const Fig& f, double yaw, double sway) {
  Pts o; for (auto& q : l) { vec3 w = turnHead({q.x, lifted(q.y, f.hairUp), yaw > 0 && q.zr < 1e8 ? q.zr : q.z}, yaw, f.s.pitch); double k = sway * std::pow(clamp((-40 - q.y) / 110), 1.3), b = f.wind * std::pow(clamp((-45 - q.y) / 100), 1.1) * sway, u = f.time * 6 * PI - q.x * 0.022;
    o.push_back({w.x + f.hairLag * k + b * (3 + 9 * std::sin(u) + 2.5 * std::sin(u * 2.3 + 1)), w.y + std::fabs(f.hairLag) * k * 0.25 + b * 3.4 * std::sin(u - 1.1), q.corner}); } return o;   // wind: 3 waves a second run through the lock from root to tip
}
/** Hair colour: flat, a soft lit side, and one harder step into shade. Fills the current path. */
static void shadeHair(Canvas& c, const Hair& h, const Light& L, double rot, double reach) {
  double a = rad(L.ang - rot); vec2 d{std::cos(a) * reach, std::sin(a) * reach};
  Gradient g = c.createLinearGradient(-d.x, -d.y, d.x, d.y); g.addColorStop(0, rgba(h.hi, 0.85)).addColorStop(0.3, rgba(h.hi, 0.1)).addColorStop(0.5, rgba(h.dark, 0)).addColorStop(0.66, rgba(h.dark, 0.12)).addColorStop(0.7, rgba(h.dark, 0.62)).addColorStop(1, rgba(h.dark, 0.85));
  c.fillStyle(Paint(g)); c.fill();
}
/** Head space -> figure height, to know when hair would touch the roof. */
struct Roof { double y0 = 0, rot = 0, ceiling = -1e9; double high(P2 p) const { return y0 + p.x * std::sin(rad(rot)) + p.y * std::cos(rad(rot)); } };
/** Pressed under a car roof, hair gets lower and wider. */
struct LockShape { Pts p; double press = 1; Pts flat(Pts q) const { for (auto& a : q) if (a.y < -58) { a.y = -58 + (a.y + 58) * press; a.x *= 1 + (1 - press) * 0.35; } return q; } };
static LockShape lockShape(const Lock& k, const Fig& f, double yaw, const Roof& roof) {
  LockShape o; Pts p = project(k.p, f, yaw, k.sway); double top = 1e9; for (auto& q : p) top = std::min(top, roof.high(q));
  if (top < roof.ceiling) o.press = clamp((roof.high({0, -58}) - roof.ceiling) / (roof.high({0, -58}) - top), 0.6, 1); o.p = o.flat(p); return o;
}
static void drawLock(Canvas& c, const Hair& h, const Lock& k, const Fig& f, double yaw, const Light& L, double rot, const Roof& roof, vec2 side) {
  const Rgba ink(INK); const LockShape s = lockShape(k, f, yaw, roof); auto path = [&] { curve(c, s.p); };
  thickness(c, side * 0.25, rot, [&] { path(); paint(c, bothInk(ink, ink, 2 * THIN)); }); path(); paint(c, bothInk(ink, ink, 2 * THIN)); path(); paint(c, fillInk(Rgba(h.col))); path(); shadeHair(c, h, L, rot, 120);
  if (!k.shine.empty()) { curve(c, s.flat(project(k.shine, f, yaw, k.sway))); paint(c, fillInk(rgba(h.hi, 0.9))); }
  int n = 0; for (auto& r : k.strands) { Pts q = s.flat(project(r, f, yaw, k.sway)); double w = n++ % 2 ? 3.6 : 5.6; if (q.size() == 3) taper(c, {q[0].x, q[0].y}, {q[1].x * 2 - (q[0].x + q[2].x) / 2, q[1].y * 2 - (q[0].y + q[2].y) / 2}, {q[2].x, q[2].y}, w * 0.7, w, 0.6, ink); else penStroke(c, q, ink, w); }   // strands: heavy at the root, run out to nothing
}
static void drawHair(Canvas& c, const Hair& h, const HeadCut& cut, const Fig& f, const Light& L, double rot, const Roof& roof, vec2 side) {
  const Rgba ink(INK); double yaw = f.s.yaw; Pts cap = capShape(h, cut, yaw, f.s.pitch, f.hairUp, &f); auto path = [&] { poly(c, cap); };
  path(); paint(c, bothInk(ink, ink, 2 * THIN)); path(); paint(c, fillInk(Rgba(h.col))); path(); shadeHair(c, h, L, rot, 105); path(); clipped(c, [&] {
    if (h.dots > 0) { rng r(7); for (int i = 0; i < 150; i++) { double lon = -170 + r() * 340, y = -85 + r() * 110; vec3 w = turnHead(hairPoint(lon, y), yaw, f.s.pitch); if (w.z > 0 && r() < h.dots) ell(c, w.x, w.y, 1.7, 1.7, 0, fillInk(rgba(h.dark, 0.65))); } }
    for (auto& s : h.strands) { Pts q; for (auto& p : s) { vec3 w = turnHead(hairPoint(p.x, p.y), yaw, f.s.pitch); if (w.z > -10) q.push_back({w.x * 1.03, w.y * 1.03}); } if (q.size() > 1) penStroke(c, q, rgba(ink, 0.8 * (h.closeStrands.empty() ? 1 : 1 - f.close)), 3.4, 0.3); }
  });
  if (f.close > 0.02 && !h.closeStrands.empty()) { path(); clipped(c, [&] {                       // close up: curls are lines that roll in, with light on their shoulders
    for (int pass = 0; pass < 2; pass++) for (auto& s : pass ? h.closeStrands : h.closeShine) { Pts q; double near = 1e9; for (auto& p : s) { vec3 w = turnHead({p.x, lifted(p.y, f.hairUp), p.z}, yaw, f.s.pitch); near = std::min(near, w.z); q.push_back({w.x * 1.04, w.y * 1.06}); } const double k = f.close * smoothstep(0, 7, near); if (k > 0.03) penStroke(c, q, rgba(pass ? ink : Rgba(h.hi), k * (pass ? 1 : 0.7)), pass ? 5.6 : 6, 0.12); } }); }
  for (auto& k : h.locks) if (!k.behind) drawLock(c, h, k, f, yaw, L, rot, roof, side);
}

static void drawHead(Canvas& c, const Cast& who, const Fig& f, const Light& L) {
  const Rgba ink(INK); const HeadAt h0 = headAt(who, f); const vec2 at0 = h0.p; const double rot = h0.rot; const Pull give = pullOf(f);
  at(c, {.x = at0.x, .y = at0.y, .rot = rot}, [&] {
    const Roof roof{at0.y, rot, f.ceiling}; const vec2 side = inkSide(L, f.wall); const Hair& hair = who.hair;
    thickness(c, side, rot, [&] {   // one contour for head and hair together
      headPath(c, who.cut, f.s.yaw, give); paint(c, bothInk(ink, ink, 2 * THIN)); if (!hair.on) return;
      poly(c, capShape(hair, who.cut, f.s.yaw, f.s.pitch, f.hairUp, &f)); paint(c, bothInk(ink, ink, 2 * THIN)); });
    thickness(c, side * LOCK, rot, [&] { if (hair.on) for (auto& k : hair.locks) { curve(c, lockShape(k, f, f.s.yaw, k.behind ? Roof{} : roof).p); paint(c, bothInk(ink, ink, 2 * THIN)); } });
    for (auto& k : hair.locks) if (hair.on && k.behind) drawLock(c, hair, k, f, f.s.yaw, L, rot, {}, {});
    headPath(c, who.cut, f.s.yaw, give); paint(c, bothInk(ink, ink, 2 * THIN)); headPath(c, who.cut, f.s.yaw, give); paint(c, fillInk(L.skin)); headPath(c, who.cut, f.s.yaw, give); shadeHead(c, L, rot);
    if (!hair.on || f.hairUp < 10) { double a = rad(L.ang - rot) + PI; Pts q; for (int i = 0; i <= 6; i++) { double b = a + (i / 6.0 - 0.5) * 1.1, r = headR(b, who.cut, f.s.yaw) - 7 - 2.5 * std::cos((i / 6.0 - 0.5) * PI); q.push_back({std::cos(b) * r, std::sin(b) * r}); } penStroke(c, q, Rgba("rgba(240,176,128,.55)"), 2.4, 0.05); }   // the light catches the edge of the paper. Under hair it does not show, so not when the hair moves up
    if (hair.on) drawHair(c, hair, who.cut, f, L, rot, roof, side);
    FaceView v; v.yaw = f.s.yaw; v.pitch = f.s.pitch; v.eyeX = who.eyeX; v.eyeY = who.eyeY; v.eyeS = who.eyeS; v.browY = who.browY; v.browTop = who.browTop; v.mouthY = who.mouthY; v.gaze = f.gaze; v.blink = f.blink; v.sweat = f.sweat; v.sweatSize = f.sweatSize; v.glassesAt = f.glasses; v.time = f.time; v.bold = f.bold; v.glasses = who.glasses; v.skin = L.skin; v.lift = std::fabs(f.hairLag) * -0.12; v.shades = f.shades; v.glint = f.glint; v.slam = f.slam; v.shadesHere = f.inHand <= 0;
    Face face = f.face; face.browL.y -= f.browL; face.browR.y -= f.browR; drawFace(c, face, v);
    if (who.extra) who.extra(c, f.s.yaw, f.s.pitch);
    if (f.hat > 0) drawHat(c, f.s.yaw, L);
  });
}

// ------------------------------------------------------------------ pen
void penStroke(Canvas& c, const Pts& p, Rgba col, double w, double ends) {
  if (p.size() < 2) return; auto q = resample(p, 22); Pts l, r; const int n = (int)q.size(); double seed = p[0].x * 0.37 + p[0].y * 0.71;
  for (int i = 0; i < n; i++) { vec2 d = q[std::min(i + 1, n - 1)] - q[std::max(i - 1, 0)]; double u = i / double(n - 1), m = std::max(1e-6, length(d)), k = w / 2 * lerp(ends, 1, std::pow(std::sin(PI * clamp(u * 0.94 + 0.03)), 0.55)) * (1 + 0.13 * std::sin(u * 5.1 + seed) + 0.07 * std::sin(u * 11.7 + seed * 2)); l.push_back({q[i].x + d.y / m * k, q[i].y - d.x / m * k}); r.push_back({q[i].x - d.y / m * k, q[i].y + d.x / m * k}); }
  std::reverse(r.begin(), r.end()); l.insert(l.end(), r.begin(), r.end()); poly(c, l); paint(c, bothInk(col, col, 0.35));
}
void piece(Canvas& c, const std::function<void()>& shape, Paint fill, Rgba ink, double thin, double heavy, vec2 toward) {
  int n = std::max(2, (int)std::ceil(heavy / 1.2)); for (int i = n; i >= 0; i--) { c.save(); c.translate(toward.x * heavy * i / n, toward.y * heavy * i / n); shape(); paint(c, bothInk(ink, ink, 2 * thin)); c.restore(); } shape(); paint(c, fillInk(fill));
}
void button(Canvas& c, double x, double y, double r, Rgba col, double squeeze) {
  ell(c, x + 0.7, y + 1.3, r * squeeze + 1.9, r + 2.1, 0, fillInk(Rgba(INK))); ell(c, x, y, r * squeeze, r, 0, fillInk(col)); ell(c, x + r * 0.2, y + r * 0.35, r * 0.62 * squeeze, r * 0.5, 0, fillInk(mixHex(col, "#000000", 0.16))); ell(c, x - r * 0.3 * squeeze, y - r * 0.35, r * 0.26 * squeeze, r * 0.26, 0, fillInk(Rgba("#ffffff")));
}
void weave(Canvas& c, const Body& b, Rgba dark, Rgba light, int seed, double amount) {
  rng r(seed); for (int i = 0, n = (int)(70 * amount); i < n; i++) { double x = (r() - 0.5) * 2.1 * b.wb, y = r() * b.h, len = 1.5 + r() * 3.5; line(c, {{x, y}, {x + len, y - 0.5 + r()}}, i % 3 ? rgba(dark, 0.32) : rgba(light, 0.45), 0.9 + r() * 0.7, false); }
}

// ------------------------------------------------------------------ torso
/** The torso is no capsule either: the side in the shade bulges a little more and lower, the lit side runs straighter. */
static void bodyPath(Canvas& c, const Body& b) {
  if (b.flap != 0 || b.ripple != 0) {                          // a coat in the wind: the hem swings out and waves
    const double h = b.h, o = 0.05 * b.wb, f = b.flap, r = b.ripple; curve(c, {{-b.wt * 0.5, -14}, {b.wt * 0.5, -14}, {b.wt, h * 0.05}, {b.wm + o * 0.6 + f * 0.2, h * 0.43}, {b.wb + o + f * 0.75 + r * 0.5, h * (1 - b.ch * 1.5)}, {b.wb * 0.98 + o + f + r, h * (1 - b.ch * 0.3) + r}, {b.wb * 0.45 + f, h * 1.0 - r}, {f, h * 1.01 + r * 0.8}, {-b.wb * 0.5 + f, h * 1.0 - r}, {-b.wb * 0.96 + f + r, h * (1 - b.ch * 0.3) + r}, {-b.wb + f * 0.75 - r * 0.5, h * (1 - b.ch * 1.3)}, {-b.wm + f * 0.2, h * 0.47}, {-b.wt, h * 0.05}}); return;
  }
  const double h = b.h, o = 0.05 * b.wb; curve(c, {{-b.wt * 0.5, -14}, {b.wt * 0.5, -14}, {b.wt, h * 0.05}, {b.wm + o * 0.6, h * 0.43}, {b.wb + o, h * (1 - b.ch * 1.5)}, {b.wb * 0.95 + o, h * (1 - b.ch * 0.52)}, {b.wb * b.cr + o, h * 0.975}, {0, h * 1.004},
    {-b.wb * b.cr, h * 0.99}, {-b.wb * 0.92, h * (1 - b.ch * 0.55)}, {-b.wb, h * (1 - b.ch * 1.3)}, {-b.wm, h * 0.47}, {-b.wt, h * 0.05}});
}
static void shadeBody(Canvas& c, const Body& b, const Light& L, double rot) {
  double a = rad(L.ang - rot); vec2 d{std::cos(a), std::sin(a)}; double W = b.wb, H = b.h;
  Gradient g = c.createLinearGradient((d.x < 0 ? 1 : -1) * W * 0.9, H * 0.42, (d.x < 0 ? -1 : 1) * W, H * 0.56);                 // shade side of the cloth
  g.addColorStop(0, rgba(L.bodyCol, 0)).addColorStop(0.42, rgba(L.bodyCol, L.body * 0.12)).addColorStop(0.60, rgba(L.bodyCol, std::min(1.0, L.body * 1.35))).addColorStop(0.72, rgba(L.bodyCol, std::min(1.0, L.body * 1.5))).addColorStop(0.86, rgba(L.bodyCol, L.body * 0.85)).addColorStop(1, rgba(L.bodyCol, std::min(1.0, L.body * 1.8)));   // satin: a dark band, a little light coming back, dark again at the edge
  c.globalCompositeOperation("multiply"); c.fillStyle(Paint(g)); bodyPath(c, b); c.fill();
  Gradient n = c.createLinearGradient(0, 0, 0, H * 0.3); n.addColorStop(0, rgba(L.bodyCol, 0.55)).addColorStop(0.45, rgba(L.bodyCol, 0.3)).addColorStop(1, rgba(L.bodyCol, 0)); c.fillStyle(Paint(n)); c.fillRect(-W * 1.3, -30, W * 2.6, H * 0.3 + 30);   // the head throws shade on the chest
  c.globalCompositeOperation("source-over");
  Gradient r = c.createLinearGradient(-d.x * W, 0, d.x * W * 0.2, 0); r.addColorStop(0, "rgba(255,246,225,.42)").addColorStop(0.6, "rgba(255,246,225,.08)").addColorStop(1, "rgba(255,246,225,0)");   // thin light inside the lit edge
  c.save(); c.translate(d.x * 5.5, 0); bodyPath(c, b); paint(c, strokeInk(Paint(r), 2.6)); c.restore();
}
static const char *STRAP = "#28272f", *STRAP_EDGE = "#a8987f";
static void strap(Canvas& c, const Pts& p, double w) { line(c, p, Rgba(STRAP_EDGE), w + 3); line(c, p, Rgba(STRAP), w); }
static void beltOnBody(Canvas& c, const Body& b, int d) {      // from the shoulder on side d across to the other hip, plus the lap part
  vec2 top{d * b.wt * 0.72, -16}, end{-d * b.wb * 0.42, b.h * 0.78}; double y = b.h * 0.84;
  poly(c, {{-d * b.wb * 0.5, y - 9}, {d * b.wb * 1.2, y - 15}, {d * b.wb * 1.2, y + 7}, {-d * b.wb * 0.5, y + 11}}); paint(c, bothInk(Rgba(STRAP), Rgba(STRAP_EDGE), 2.4));
  strap(c, {{top.x, top.y}, {(top.x + end.x) / 2 + d * 3, (top.y + end.y) / 2 + 3}, {end.x, end.y}}, 21);
  line(c, {{top.x - d * 5, top.y}, {(top.x + end.x) / 2 + d * -2, (top.y + end.y) / 2 - 1}, {end.x - d * 4, end.y - 4}}, Rgba("rgba(120,118,140,.35)"), 3);
}
static void beltBuckle(Canvas& c, const Cast& who, const Fig& f) {
  const Body& b = who.body; vec2 n = neckOf(who, f.s); int d = f.beltDir; at(c, {.x = n.x, .y = n.y, .rot = f.s.lean}, [&] {
    double x = -d * b.wb * 0.42, y = b.h * 0.84; line(c, {{x, y + 12}, {x - 1, y + 46}}, Rgba("#1c1a20"), 7, false); poly(c, {{x - 13, y - 17}, {x + 13, y - 17}, {x + 14, y + 20}, {x - 14, y + 20}}); paint(c, bothInk(Rgba("#2b2930"), Rgba("#17151a"), 4));
    c.beginPath(); c.roundRect(x - 9.5, y - 9, 19, 14, 2.5); paint(c, bothInk(Rgba("#e0202a"), Rgba("#8d1016"), 1.6)); line(c, {{x - 4.5, y - 2}, {x + 4.5, y - 2}}, Rgba("#ffd6d6"), 2.2, false); });
}
static void drawBody(Canvas& c, const Cast& who, const Fig& f, const Light& L) {
  const Rgba ink(INK); Body waving; if (f.flap != 0) { waving = who.body; waving.flap = f.flap * std::sin(f.time * 31); waving.ripple = std::fabs(f.flap) * 0.55 * std::sin(f.time * 47 + 1); } const Body& b = f.flap != 0 ? waving : who.body; vec2 n = neckOf(who, f.s);
  at(c, {.x = n.x, .y = n.y, .rot = f.s.lean}, [&] {
    auto outline = [&] { bodyPath(c, b); paint(c, bothInk(ink, ink, 2 * THIN * b.t / 5.6)); };
    thickness(c, inkSide(L, f.wall), f.s.lean, outline); outline(); bodyPath(c, b); paint(c, fillInk(Rgba(b.col)));
    bodyPath(c, b); clipped(c, [&] { if (who.outfit) who.outfit(c, b, f.s.bodyYaw); shadeBody(c, b, L, f.s.lean); if (f.belt) beltOnBody(c, b, f.beltDir); });
  });
}

// ------------------------------------------------------------------ limbs
/** A limb whose width changes from w0 to w1, with round ends and an optional hand. */
static void drawLimb(Canvas& c, const double p[LIMB][2], double w0, double w1, double hand, Rgba col, const Round& o = {}) {
  vec2 q[LIMB]; for (int i = 0; i < LIMB; i++) q[i] = {p[i][0], p[i][1]};
  Pts l, r; for (int i = 0; i < LIMB; i++) { vec2 d = q[std::min(i + 1, LIMB - 1)] - q[std::max(i - 1, 0)]; double n = length(d), w = lerp(w0, w1, i / double(LIMB - 1)) / 2; if (n < 1e-6) n = 1; l.push_back({q[i].x + d.y / n * w, q[i].y - d.x / n * w}); r.push_back({q[i].x - d.y / n * w, q[i].y + d.x / n * w}); }
  if (std::fabs(w0 - w1) < 0.3) { Pts m; for (auto& a : q) m.push_back({a.x, a.y}); line(c, m, col, w0); }
  else { std::reverse(r.begin(), r.end()); l.insert(l.end(), r.begin(), r.end()); curve(c, l); paint(c, fillInk(col)); ell(c, q[0].x, q[0].y, w0 / 2, w0 / 2, 0, fillInk(col)); ell(c, q[LIMB - 1].x, q[LIMB - 1].y, w1 / 2, w1 / 2, 0, fillInk(col)); }
  if (hand > 0) { c.save(); c.transform(o.a, o.b, o.c, o.d, q[LIMB - 1].x, q[LIMB - 1].y); ell(c, 0, 0, hand, hand, 0, fillInk(col)); c.restore(); }   // always a true circle, also on the wheel
}
constexpr double HAND = 12.4, HAND_FAR = 11.7;   // radius: the ball is twice as wide as the arm
static double wrist(double g) { return 11.6 * lerp(1, g, 0.42); }   // reaching toward the lens the ball grows, the arm only half as much, so the hand stays a hand
/** The index finger: from the ball of the hand to its tip, a little thicker at the root, with a round end. */
static void drawFinger(Canvas& c, vec2 hand, vec2 to, double ball, Rgba col) {
  if (length(to) < ball * 1.05) return; const vec2 u = to * (1 / length(to)), n{-u.y, u.x}, tip = hand + to - u * (ball * 0.36), root = hand + u * (ball * 0.35); const double w0 = ball * 0.46, w1 = ball * 0.36;
  poly(c, {{root.x + n.x * w0, root.y + n.y * w0}, {tip.x + n.x * w1, tip.y + n.y * w1}, {tip.x - n.x * w1, tip.y - n.y * w1}, {root.x - n.x * w0, root.y - n.y * w0}}); paint(c, fillInk(col)); ell(c, tip.x, tip.y, w1, w1, 0, fillInk(col));
}
static void drawArm(Canvas& c, const Fig& f, bool left) { { const auto* a = left ? f.s.armL : f.s.armR; const double g = left ? f.s.growL : f.s.growR; drawFinger(c, {a[20][0], a[20][1]}, left ? f.fingerL : f.fingerR, 12.4 * g, (left ? f.farL : f.farR) ? INK_FAR : INK); }
  bool far = left ? f.farL : f.farR; double g = left ? f.s.growL : f.s.growR; drawLimb(c, left ? f.s.armL : f.s.armR, 11.6 * lerp(1, g, 0.25), wrist(g), (far ? HAND_FAR : HAND) * g, far ? INK_FAR : INK, left ? f.ballL : f.ballR); }

vec2 neckOf(const Cast& w, const Spine& s) { double a = rad(s.lean), h = -w.body.h; return {-h * std::sin(a), s.hipY + h * std::cos(a)}; }
void drawLap(Canvas& c, const Pts& p, bool far) { double q[LIMB][2]; auto r = resample(p, LIMB); for (int i = 0; i < LIMB; i++) { q[i][0] = r[i].x; q[i][1] = r[i].y; } drawLimb(c, q, 11.6, 11.6, 0, far ? INK_FAR : INK); }
/** The sunglasses while the hand has them. Before the hand has come up with them there is nothing to see. */
static void heldShades(Canvas& c, const Cast& who, const Fig& f) {
  if (f.inHand <= 0 || (f.shades < 0.02 && f.inHand < 0.44)) return; const HeadAt h = shadesAt(who, f); at(c, {.x = h.p.x, .y = h.p.y, .rot = h.rot}, [&] { drawShades(c, h.yaw, h.pitch, std::max(1.0, f.shades), f.glint, f.shades < 0.9); });
  const auto* a = f.s.armR; const double r = 12.4 * f.s.growR; ell(c, a[LIMB - 1][0], a[LIMB - 1][1], r, r, 0, fillInk(Rgba(INK)));                // the hand closes over the arm of the glasses
}
void drawFigure(Canvas& c, const Cast& who, const Fig& f, const Light& L, Layer layer, bool bodyOn) {
  if (!bodyOn) { if (layer != Layer::Near) drawHead(c, who, f, L); return; }
  if (layer == Layer::Near) {
    auto farHand = [&](bool left) { const auto* a = left ? f.s.armL : f.s.armR; double g = left ? f.s.growL : f.s.growR, p[LIMB][2]; for (int i = 0; i < LIMB; i++) { double u = lerp(LIMB * 0.62, LIMB - 1, i / double(LIMB - 1)); int j = std::min(LIMB - 2, (int)u); for (int k = 0; k < 2; k++) p[i][k] = lerp(a[j][k], a[j + 1][k], u - j); } drawLimb(c, p, 11.6 * lerp(1, g, 0.3), wrist(g), HAND_FAR * g, INK_FAR, left ? f.ballL : f.ballR); };   // forearm and hand only: the rest stays behind the body
    if (f.farL && f.holdL) farHand(true); if (f.farR && f.holdR) farHand(false);
    if (f.nearL) drawArm(c, f, true); if (f.nearR) drawArm(c, f, false); heldShades(c, who, f); if (f.belt && !f.buckleBack) beltBuckle(c, who, f); return; }
  auto show = [&](bool near) { return layer == Layer::All || !near; };
  if (f.lap) {} else if (f.farLegR) { drawLimb(c, f.s.legR, 11.4, 11.4, 0, INK_FAR); drawLimb(c, f.s.legL, 11.4, 11.4, 0, INK); } else { drawLimb(c, f.s.legL, 11.4, 11.4, 0, f.farLegL ? INK_FAR : INK); drawLimb(c, f.s.legR, 11.4, 11.4, 0, INK); }
  if (f.farL) drawArm(c, f, true); if (f.farR) drawArm(c, f, false);
  drawBody(c, who, f, L);
  if (!f.farL && show(f.nearL)) drawArm(c, f, true); if (!f.farR && show(f.nearR) && !(f.inHand > 0 && layer == Layer::All)) drawArm(c, f, false);
  if (f.belt && (layer == Layer::All || f.buckleBack)) beltBuckle(c, who, f);     // seen through the steering wheel it lies behind rim and hands
  drawHead(c, who, f, L); if (f.inHand > 0 && layer == Layer::All) { drawArm(c, f, false); heldShades(c, who, f); }
}
}  // namespace rk::people
