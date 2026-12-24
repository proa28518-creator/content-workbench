// Ultra-modern one-piece wraparound sunglasses. One dark lens bent round the head ball, so it follows every turn and tilt; plus the hand that brings them up and sets them on the nose.
#include "people_int.h"

namespace rk::people {
constexpr double WIDE = 63, BALL = 105;                      // the lens reaches this many degrees round the head on each side; it stands 5 units off the skin
static double slipOf(double on) { return smoothstep(0, 1, (on - 1) / 0.25); }
/** Head units. Slipped down the nose they sit 17 lower and lean forward, so they look flatter. */
static double slide(double y, double on) { double k = slipOf(on); return lerp(y, 14 + (y - 14) * 0.72 + 18.5, k); }
static double topEdge(double lon) { double u = std::fabs(lon) / WIDE; return -12 + 2.2 * std::exp(-u * u * 40) - 5 * u * u; }                          // nearly straight, a hint of a dip over the nose, rising toward the temples
static double lowEdge(double lon) { double u = std::fabs(lon) / WIDE; return 33 - 12 * std::exp(-u * u * 60) - 34 * std::pow(u, 2.1); }                 // deep under the eyes, a notch for the nose, narrow at the temples
double shadesLow(double on) { return slide(33, on) + lerp(10, 4, slipOf(on)); }
double shadesTop(double lonDeg, double on) { return slide(topEdge(clamp(lonDeg, -WIDE, WIDE)), on) - 4; }
static vec3 onLens(double lon, double y, double yaw, double pitch, double r = BALL) { double a = rad(lon); return turnHead({r * std::sin(a), y, r * std::cos(a)}, yaw, pitch); }
vec2 shadesHinge(double yaw, double pitch, double on) { double lon = std::min(46.0, 80 - yaw * 0.95 * 180 / PI); vec3 p = onLens(lon, slide(25, on), yaw, pitch, BALL + 3); return {p.x, p.y}; }

void drawShades(Canvas& c, double yaw, double pitch, double on, double glint, bool inHand) {
  const Rgba ink(INK); const double turned = yaw * 0.95 * 180 / PI, k = slipOf(on);
  const double from = std::max(-WIDE, -89 - turned), to = std::min(WIDE, 89 - turned); if (to - from < 4) return;     // the part of the lens on our side of the head
  // arms, back to the ears. The hair hides their ends, in the hand they show whole
  for (int s : {-1, 1}) {
    Pts p; for (int i = 0; i <= 10; i++) { double lon = s * lerp(WIDE - 6, inHand ? 118 : 94, i / 10.0); vec3 q = onLens(lon, lerp(slide(3, on), 3 - 5 * k, i / 10.0), yaw, pitch, BALL - i * 0.3); if (q.z > (inHand ? -70 : -2)) p.push_back({q.x, q.y}); }
    if (p.size() > 1) { line(c, p, ink, 10); if (p.size() > 6) line(c, Pts(p.begin() + 1, p.end() - 3), Rgba("#46425a"), 2.2); }
  }
  Pts edge; const int n = 44; for (int i = 0; i <= n; i++) { double lon = lerp(from, to, i / double(n)); vec3 q = onLens(lon, slide(topEdge(lon), on), yaw, pitch); edge.push_back({q.x, q.y}); }
  for (int i = n; i >= 0; i--) { double lon = lerp(from, to, i / double(n)); vec3 q = onLens(lon, slide(lowEdge(lon), on), yaw, pitch, BALL + 2 + 4 * k); edge.push_back({q.x, q.y}); }
  double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9; for (auto& q : edge) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); y0 = std::min(y0, q.y); y1 = std::max(y1, q.y); }
  const double W = x1 - x0, H = y1 - y0; auto shape = [&] { poly(c, edge); };
  if (!inHand) { c.save(); c.translate(-2.5, 6.5); shape(); paint(c, fillInk(Rgba("rgba(96,92,150,.30)"))); c.restore(); }      // they throw a little shade on the cheeks
  piece(c, shape, Rgba("#10131f"), ink, 4.0, 2.6);                                                                      // heavier below, like every part that lies on top
  shape(); clipped(c, [&] {
    Gradient g = c.createLinearGradient(0, y0, 0, y1); g.addColorStop(0, "#090b14").addColorStop(0.42, "#141a30").addColorStop(0.72, "#2c3f7a").addColorStop(0.9, "#5b7fd0").addColorStop(1, "#8fb4f0"); c.fillStyle(Paint(g)); c.fillRect(x0, y0, W, H);   // mirrored: dark sky above, light from below
    // the horizon in the mirror, bent with the lens
    Pts low; for (int i = 0; i <= 20; i++) { double lon = lerp(from, to, i / 20.0); vec3 q = onLens(lon, slide(23 - 9 * std::pow(std::fabs(lon) / WIDE, 2), on), yaw, pitch); low.push_back({q.x, q.y}); } line(c, low, rgba(Rgba("#ff9a5c"), 0.55), 2.6); line(c, low, rgba(Rgba("#ffd9b0"), 0.8), 1.1);
    auto bar = [&](double x, double w, Rgba col) { poly(c, {{x + H * 0.34, y0 - 2}, {x + w + H * 0.34, y0 - 2}, {x + w - H * 0.34, y1 + 2}, {x - H * 0.34, y1 + 2}}); paint(c, fillInk(col)); };   // slanted light
    bar(x0 + W * 0.17, 13, "rgba(255,255,255,.20)"); bar(x0 + W * 0.17 + 18, 4.5, "rgba(255,255,255,.16)");
    if (glint > 0 && glint < 1) { double x = lerp(x0 - H, x1 + H * 0.5, glint), a = clamp(std::min(glint, 1 - glint) * 9); bar(x - 16, 46, rgba("#cfe2ff", 0.45 * a)); bar(x, 20, rgba("#ffffff", 0.97 * a)); bar(x + 27, 6, rgba("#ffffff", 0.8 * a)); }
  });
  Pts lip(edge.begin() + 2, edge.begin() + n - 1); for (auto& q : lip) q.y += 3.4; line(c, lip, "rgba(190,208,255,.5)", 1.7);     // light on the upper rim
  if (glint > 0.5 && glint < 1) {                                                                                       // the flash as the sun leaves the lens
    double u = (glint - 0.5) / 0.5, r = 40 * std::pow(std::sin(PI * std::pow(u, 0.75)), 0.8); vec3 q = onLens(lerp(from, to, 0.86), slide(-7, on), yaw, pitch);
    at(c, {.x = q.x, .y = q.y, .rot = 14 + u * 16}, [&] { auto star = [&](double R, double w) { Pts p; for (int i = 0; i < 8; i++) { double a = i * PI / 4, l = i % 2 ? w : (i % 4 ? R * 0.72 : R); p.push_back({std::cos(a) * l, std::sin(a) * l}); } poly(c, p); }; ell(c, 0, 0, r * 0.42, r * 0.42, 0, fillInk("rgba(255,244,214,.45)")); star(r, r * 0.15); paint(c, fillInk("#ffffff")); });
  }
}

// ------------------------------------------------------------------ in the hand
HeadAt headAt(const Cast& w, const Fig& f) {
  vec2 neck = neckOf(w, f.s); double a = rad(f.s.lean * 0.6), hx = f.s.hx, hy = -95 + f.s.hy;
  return {{neck.x + hx * std::cos(a) - hy * std::sin(a) + f.s.yaw * 6, neck.y + hx * std::sin(a) + hy * std::cos(a)}, f.s.tilt + f.s.lean * 0.5, f.s.yaw, f.s.pitch};
}
static const double FETCH = 0.42;                            // the first part of the reach goes down for them, the rest brings them up
HeadAt shadesAt(const Cast& w, const Fig& f) {
  const HeadAt h = headAt(w, f); if (f.inHand <= 0) return h; const vec2 n = neckOf(w, f.s); const double up = ease(clamp((f.inHand - FETCH) / (1 - FETCH)), "inOut"), u = clamp(f.shades), away = u > 0.5 ? 1 : up;
  HeadAt r; r.p = n + vec2{-6, 60 + 150 * (1 - away)}; r.rot = -16 + 30 * (1 - away); r.yaw = 0.28; r.pitch = -1.4;
  r.p = r.p + (h.p - r.p) * u + vec2{26 * std::sin(PI * u), 0}; r.rot = lerp(r.rot, h.rot, u) - 9 * std::sin(PI * u); r.yaw = lerp(r.yaw, h.yaw, u); r.pitch = lerp(r.pitch, h.pitch, u); return r;
}
/** An arm of natural length from its shoulder to a point: the elbow gives way outward (and down). */
void reachArm(double arm[LIMB][2], vec2 to, double side, double k) {
  const vec2 S{arm[0][0], arm[0][1]}, d = to - S; const double D = std::max(1.0, length(d)), L = std::max(lerp(132, 146, k), D * 1.03), bow = std::sqrt(L * L - D * D) * 0.5; vec2 E{0.35 * side, 1}; vec2 nrm = E - d * ((E.x * d.x + E.y * d.y) / (D * D)); { double m = length(nrm); nrm = nrm * (clamp(m * 2.5) / std::max(1e-6, m)); }   // the elbow hangs; with the hand straight below there is no bow at all, so it never flips over
  const vec2 e = S + d * 0.46 + nrm * bow; auto q = resample({{S.x, S.y}, {lerp(S.x, e.x, 0.6) + nrm.x * 4, lerp(S.y, e.y, 0.6) + nrm.y * 4}, {e.x, e.y}, {lerp(e.x, to.x, 0.5), lerp(e.y, to.y, 0.5)}, {to.x, to.y}}, LIMB);
  for (int i = 0; i < LIMB; i++) { arm[i][0] = lerp(arm[i][0], q[i].x, k); arm[i][1] = lerp(arm[i][1], q[i].y, k); }
}
void carryShades(const Cast& w, Fig& f) {
  if (f.inHand <= 0) return; auto* arm = f.s.armR; const vec2 was{arm[LIMB - 1][0], arm[LIMB - 1][1]}; const HeadAt t = shadesAt(w, f); const vec2 q = shadesHinge(t.yaw, t.pitch, std::max(1.0, f.shades)); const double a = rad(t.rot);
  const vec2 grab = t.p + vec2{q.x * std::cos(a) - q.y * std::sin(a), q.x * std::sin(a) + q.y * std::cos(a)} + vec2{8, 6}; const bool leaving = f.shades > 0.5; const double k = leaving ? ease(clamp(f.inHand), "inOut") : ease(clamp(f.inHand / FETCH), "inOut");
  const vec2 low = neckOf(w, f.s) + vec2{150, 185}, straight = was + (grab - was) * k, round = was * ((1 - k) * (1 - k)) + low * (2 * k * (1 - k)) + grab * (k * k), to = leaving ? round : straight;   // on its way back the hand swings down beside the body, not across the chest
  reachArm(arm, to, 1, smoothstep(0, 0.35, k)); arm[LIMB - 1][0] = to.x; arm[LIMB - 1][1] = to.y;
  f.s.growR = lerp(f.s.growR, 1.55, smoothstep(0, 0.6, k)); f.fingerR = {}; f.nearR = true; f.farR = false;
}
}  // namespace rk::people
