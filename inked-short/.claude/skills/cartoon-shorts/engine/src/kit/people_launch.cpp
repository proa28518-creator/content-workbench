// The bigger beats of acting, each one call: sunglasses on, press a button, get into the car, an arm over the panel, blown away by a shockwave.
#include "car.h"
#include "people_int.h"

namespace rk {
using namespace people;
void setStunt(Actor& a, const Stunt& q, bool hat);   // people.cpp

// ------------------------------------------------------------------ in the car
Actor& Actor::putOnShades(double t, double dur) {
  const double up = dur * 0.56, on = dur - up;
  key({.t = t, .dur = up, .shadesInHand = 1.0});                                        // the hand goes down for them and comes up with them
  key({.t = t + up, .dur = on, .settle = 0, .shades = 1.0});                            // in one swing onto the nose
  key({.t = t + dur + 0.09, .dur = 0.38, .settle = 0, .shadesInHand = 0.0});             // two frames of holding still, then the hand lets go
  return key({.t = t + dur + 0.2, .dur = 0, .glint = 0.45});
}
/** Step in with one foot, head down and through the door, drop into the seat. */
Actor& Actor::sitDown(double t, vec3 seat, double dur) {
  const vec3 a = placeAt(t); auto way = [&](double k, double y) { vec3 p = mix(a, seat, k); p.y = y; return p; };
  key({.t = t, .dur = dur * 0.3, .settle = 0, .pose = "stepIn", .at = way(0.22, a.y)});
  key({.t = t + dur * 0.27, .dur = dur * 0.36, .settle = 0, .pose = "duck", .at = way(0.72, lerp(a.y, seat.y, 0.25))});
  return key({.t = t + dur * 0.6, .dur = dur * 0.4, .ease = "in", .settle = 0.05, .pose = "drive", .at = seat});
}
Actor& Actor::press(double t, vec3 point, double hold, double travel, bool left) {
  Key go{.t = t - travel, .dur = travel * 0.75, .settle = 0, .push = 0.0}; (left ? go.pressL : go.pressR) = point; key(go); key({.t = t - travel * 0.25, .dur = travel * 0.25, .ease = "in", .settle = 0, .push = 1.0}); return key({.t = t + hold, .dur = 0.1, .settle = 0, .push = 0.0});
}

// ------------------------------------------------------------------ an arm over the panel
namespace {
/** A point of the arm as the lens sees it. */
struct Dot { double x, y, r; };
struct PressArm {
  PressArmOpt o; std::vector<Press> list; N parent, card; Mat mat; Tex map; int w = 0, h = 0;
  static constexpr double BALL = 0.037, FINGER = 0.0135, ARM = 0.0165, REACH = 0.078;   // metres: the hand of a figure 1.75 m tall
  double down(size_t i, double t) const { const Press& p = list[i]; return smoothstep(p.t - 0.09, p.t, t) * (1 - smoothstep(p.t + p.hold, p.t + p.hold + 0.09, t)); }
  /** Where the fingertip is (in the space of the panel) and how hard it presses. */
  vec3 tipAt(double t, double& force) const {
    const vec3 n = normalize(o.normal); vec3 p = list[0].point + n * 0.20 + (o.elbow - list[0].point) * 0.55; force = 0; double from = o.enter;                     // comes in from the edge of the picture
    for (size_t i = 0; i < list.size(); i++) { const double to = list[i].t - 0.09, start = std::max(from, to - (i ? 0.26 : 0.42)), k = ease(clamp((t - start) / std::max(0.02, to - start)), "inOut"); const vec3 over = list[i].point + n * 0.034; p = mix(p, over, k) + n * (0.034 * std::sin(PI * k) * (i ? 1 : 0.4)); const double d = down(i, t); p = p - n * (0.034 * d); force = std::max(force, d); from = list[i].t + list[i].hold + 0.06; }
    return p;
  }
  void update(double t, World& W) {
    const mat4 M = parent ? parent->world : mat4{}; const Camera& cam = W.cam; double force; const vec3 tip0 = tipAt(t, force), n = normalize(M.dir(normalize(o.normal))), tip = M.point(tip0), elbow = M.point(o.elbow + (tip0 - list[0].point) * 0.3); const double size = o.size;
    const vec3 toElbow = elbow - tip, flat = normalize(toElbow - n * dot(toElbow, n)), back = normalize(n * 0.46 + flat), hand = tip + back * (REACH * size) + n * (0.004 * force);                                   // finger, then the ball of the hand, then the forearm. The hand lies low over the glass, so a lens that looks straight at the panel still sees the finger
    constexpr double Q = 1000;                                      // drawing units for a picture 1 wide at a distance of 1
    const vec3 F = cam.forward(), R = cam.rot * vec3{1, 0, 0}, U = cam.rot * vec3{0, 1, 0}; auto see = [&](vec3 p, double r) { vec3 v = p - cam.pos; double z = std::max(0.02, dot(v, F)) / Q; return Dot{dot(v, R) / z, -dot(v, U) / z, r * size / z}; }; auto depth = [&](vec3 p) { return dot(p - cam.pos, F); };
    const double tanV = Q * std::tan(rad(cam.fov) / 2), tanH = tanV * 9 / 16; if (depth(tip) < 0.05) { card->visible = false; return; } card->visible = true;
    // the forearm, a little bowed; what has come closer than 7 cm to the lens is left out
    std::vector<Dot> arm; const vec3 mid = mix(hand, elbow, 0.5) - n * (0.03 * size); for (int i = 0; i <= 24; i++) { double u = i / 24.0; vec3 p = mix(mix(hand, mid, u), mix(mid, elbow, u), u); if (depth(p) < 0.07) break; arm.push_back(see(p, lerp(ARM * 0.98, ARM * 1.12, u))); }
    const Dot ball = see(hand, BALL), end = see(tip + back * (FINGER * 0.3 * size), FINGER * (1 + 0.14 * force));
    // a card across the whole picture, well in front of everything, only as big as the arm
    const double edge = 0.05 * Q; double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9; auto add = [&](const Dot& d) { x0 = std::min(x0, d.x - d.r); x1 = std::max(x1, d.x + d.r); y0 = std::min(y0, d.y - d.r); y1 = std::max(y1, d.y + d.r); }; for (auto& d : arm) add(d); add({ball.x, ball.y, ball.r * 2}); add(end);
    x0 = std::max(x0 - edge, -tanH * 1.04); x1 = std::min(x1 + edge, tanH * 1.04); y0 = std::max(y0 - edge, -tanV * 1.04); y1 = std::min(y1 + edge, tanV * 1.04); if (x1 - x0 < 1 || y1 - y0 < 1) { card->visible = false; return; }
    const double px = 960 / tanV * 1.1; const int ww = (int)(tanH * 2.08 * px), hh = (int)(tanV * 2.08 * px); if (!map || ww != w || hh != h) { w = ww; h = hh; map = std::make_shared<Texture>(w, h); mat->s.map = map; }
    const double D = 0.05; const vec3 C = cam.pos + F * D; card->local = inverse(M) * mat4::compose(C, cam.rot, {tanH * 2.08 * D / Q, tanV * 2.08 * D / Q, 1});
    Canvas& c = map->c; c.setTransform(1, 0, 0, 1, 0, 0); c.clear(); c.save(); c.setTransform(px, 0, 0, px, w / 2.0, h / 2.0);
    const double sx = dot(W.sunDir, R), sy = -dot(W.sunDir, U), sl = std::max(0.3, std::hypot(sx, sy)); draw(c, arm, ball, end, {sx / sl, sy / sl}); c.restore(); map->dirty = true;
    mat->castCol = W.look.interior ? color{1, 1, 1} : mix(hex(W.look.face.cast), color{1, 1, 1}, 0.4);
  }
  /** Two balls and the skin between them. */
  static void capsule(Canvas& c, const Dot& a, const Dot& b, double grow, const Paint& col) {
    vec2 d{b.x - a.x, b.y - a.y}; const double l = std::max(1e-6, length(d)); const vec2 n{-d.y / l, d.x / l}; const double ra = a.r + grow, rb = b.r + grow;
    poly(c, {{a.x + n.x * ra, a.y + n.y * ra}, {b.x + n.x * rb, b.y + n.y * rb}, {b.x - n.x * rb, b.y - n.y * rb}, {a.x - n.x * ra, a.y - n.y * ra}}); paint(c, fillInk(col)); ell(c, a.x, a.y, ra, ra, 0, fillInk(col)); ell(c, b.x, b.y, rb, rb, 0, fillInk(col));
  }
  static void limb(Canvas& c, const std::vector<Dot>& p, double grow, double shiftX, double shiftY, double wide, const Paint& col) {
    if (p.size() < 2) return; Pts l, r; for (size_t i = 0; i < p.size(); i++) { const Dot &a = p[i ? i - 1 : 0], &b = p[std::min(i + 1, p.size() - 1)]; vec2 d{b.x - a.x, b.y - a.y}; const double m = std::max(1e-6, length(d)), q = p[i].r * wide + grow; const vec2 n{-d.y / m, d.x / m}; const double x = p[i].x + shiftX * p[i].r, y = p[i].y + shiftY * p[i].r; l.push_back({x + n.x * q, y + n.y * q}); r.push_back({x - n.x * q, y - n.y * q}); }
    std::reverse(r.begin(), r.end()); l.insert(l.end(), r.begin(), r.end()); poly(c, l); paint(c, fillInk(col));
  }
  /**
   * The back of a hand that points: palm, index finger with a joint and a nail, thumb held apart, three curled fingers whose knuckles stand out beyond the palm.
   * Everything counts from the middle of the palm in palm radii: a along the finger, b away from the thumb.
   */
  static void draw(Canvas& c, const std::vector<Dot>& arm, const Dot& palm, const Dot& end, vec2 sun) {
    const Rgba line("#1c1217"), dark("#2b1c24"), mid("#3e2a34"), lit("#5d4250"), glow("#d9bcc6"); const double r = palm.r, L = r * 0.075;                                    // so close the hand has light on it, like the one with the shotgun shells in the house style
    vec2 d{end.x - palm.x, end.y - palm.y}; const double l = std::max(1e-6, length(d)); d = d * (1 / l); const vec2 n{-d.y, d.x}; const double reach = l / r;
    auto P = [&](double a, double b, double k = 1) { return Dot{palm.x + (d.x * a + n.x * b) * r, palm.y + (d.y * a + n.y * b) * r, k * r}; }; auto inner = [&](Dot q, double k) { q.x += sun.x * q.r * 0.24; q.y += sun.y * q.r * 0.24; q.r *= k; return q; };
    const Dot root = P(0.42, -0.26, 0.37), joint = P(lerp(0.42, reach, 0.56), -0.27, 0.31), tip = Dot{end.x, end.y, std::max(end.r * 0.72, r * 0.23)};                       // bent a little at the joint, thinner toward the tip
    const Dot thumb[3] = {P(-0.18, -0.62, 0.40), P(0.30, -1.10, 0.31), P(0.72, -1.36, 0.24)}, curled[3] = {P(0.80, 0.24, 0.35), P(0.62, 0.66, 0.34), P(0.24, 0.94, 0.30)};
    auto shade = [&](const Dot& q, double k) { const double x = q.x + sun.x * q.r * 0.4, y = q.y + sun.y * q.r * 0.4; Gradient g = c.createRadialGradient(x, y, 0, x, y, q.r * 1.4); g.addColorStop(0, mixHex(mid, lit, k)).addColorStop(0.5, mid).addColorStop(0.95, dark).addColorStop(1, dark); return Paint(g); };
    // one ink line round all of it
    limb(c, arm, L, 0, 0, 1, Paint(line)); ell(c, palm.x, palm.y, r + L, r + L, 0, fillInk(line)); capsule(c, thumb[0], thumb[1], L, Paint(line)); capsule(c, thumb[1], thumb[2], L, Paint(line)); for (auto& k : curled) ell(c, k.x, k.y, k.r + L, k.r + L, 0, fillInk(line)); capsule(c, root, joint, L, Paint(line)); capsule(c, joint, tip, L, Paint(line));
    limb(c, arm, 0, 0, 0, 1, Paint(dark)); limb(c, arm, 0, sun.x * 0.16, sun.y * 0.16, 0.74, Paint(rgba(mid, 0.55))); limb(c, arm, 0, sun.x * 0.26, sun.y * 0.26, 0.46, Paint(rgba(mid, 0.7))); limb(c, arm, 0, sun.x * 0.4, sun.y * 0.4, 0.18, Paint(rgba(lit, 0.35)));
    // thumb, palm, then the three curled fingers one over the other
    for (int i = 0; i < 2; i++) capsule(c, thumb[i], thumb[i + 1], 0, Paint(dark)); for (int i = 0; i < 2; i++) capsule(c, inner(thumb[i], 0.66), inner(thumb[i + 1], 0.66), 0, Paint(mid));
    ell(c, palm.x, palm.y, r, r, 0, fillInk(shade(palm, 0.9)));
    for (int i = 2; i >= 0; i--) { const Dot& k = curled[i]; ell(c, k.x, k.y, k.r, k.r, 0, fillInk(shade(k, 1))); Pts in; const double a0 = std::atan2(-d.y * 0.75 - n.y * (0.3 + 0.35 * i), -d.x * 0.75 - n.x * (0.3 + 0.35 * i)); for (int j = 0; j <= 10; j++) { const double a = a0 + (j / 10.0 - 0.5) * 3.0; in.push_back({k.x + std::cos(a) * k.r, k.y + std::sin(a) * k.r}); } penStroke(c, in, line, r * 0.075, 0.15); }     // open toward the knuckle, closed toward the palm: rounded, clearly three
    { const double a = std::atan2(sun.y, sun.x); for (int i = 0; i < 3; i++) { Pts h; for (int j = 0; j <= 6; j++) { double q = a + (j / 6.0 - 0.5) * 1.1; h.push_back({curled[i].x + std::cos(q) * curled[i].r * 0.68, curled[i].y + std::sin(q) * curled[i].r * 0.68}); } penStroke(c, h, rgba(glow, 0.5), r * 0.04, 0.1); } }
    // the finger grows out of the hand: no line across its root
    { const Dot out = P(0.80, -0.27, 0.355), foot = P(0.36, -0.26, 0.36), f = P(0.50, -0.27); capsule(c, root, joint, 0, Paint(dark)); capsule(c, joint, tip, 0, Paint(dark)); capsule(c, inner(root, 0.72), inner(joint, 0.70), 0, Paint(mid)); capsule(c, inner(joint, 0.70), inner(tip, 0.66), 0, Paint(mid)); ell(c, foot.x, foot.y, foot.r, foot.r, 0, fillInk(rgba(mid, 0.9)));
      for (int s : {-1, 1}) { const vec2 e{n.x * out.r * s, n.y * out.r * s}; penStroke(c, {{f.x + e.x, f.y + e.y}, {out.x + e.x, out.y + e.y}, {joint.x + n.x * joint.r * s, joint.y + n.y * joint.r * s}}, line, r * 0.07, 0.1); } }
    auto nailOn = [&](const Dot& o, const Dot& from, double k, Rgba col) { vec2 g{o.x - from.x, o.y - from.y}; g = g * (1 / std::max(1e-6, length(g))); const vec2 h{-g.y, g.x}; auto Q = [&](double a, double b) { return P2{o.x + (g.x * a + h.x * b) * r * k, o.y + (g.y * a + h.y * b) * r * k}; }; curve(c, {Q(-0.12, -0.115), Q(0.05, -0.125), Q(0.15, 0), Q(0.05, 0.125), Q(-0.12, 0.115), Q(-0.17, 0)}); paint(c, bothInk(col, line, r * 0.04)); penStroke(c, {Q(-0.08, -0.05), Q(0.06, -0.05)}, rgba("#f0dce3", 0.8), r * 0.04, 0.2); };
    nailOn(tip, joint, 1, "#a5818f"); nailOn(thumb[2], thumb[1], 0.92, "#8f6d7b");
    { vec2 e{tip.x - joint.x, tip.y - joint.y}; e = e * (1 / std::max(1e-6, length(e))); const vec2 f{-e.y, e.x}; auto T = [&](double a, double b) { return P2{joint.x + (e.x * a + f.x * b) * r, joint.y + (e.y * a + f.y * b) * r}; }; for (double k : {-0.07, 0.07}) penStroke(c, {T(k, -0.17), T(k + 0.045, 0), T(k, 0.17)}, line, r * 0.05, 0.15); }           // the creases over the joint
    { const double a = std::atan2(sun.y, sun.x); Pts p; for (int i = 0; i <= 10; i++) { double q = a + (i / 10.0 - 0.5) * 0.8; p.push_back({palm.x + std::cos(q) * r * 0.84, palm.y + std::sin(q) * r * 0.84}); } penStroke(c, p, rgba(glow, 0.55), r * 0.05, 0.1); }
  }
};
}  // namespace
std::shared_ptr<void> pressArm(World& w, N parent, std::vector<Press> list, PressArmOpt o) {
  auto a = std::make_shared<PressArm>(); a->o = o; a->list = std::move(list); a->parent = parent; if (a->list.empty()) return a;
  a->mat = uniqueMat("#ffffff", {.pattern = Pat::None, .side = Side::Double, .blend = Blend::Card}); a->mat->special = 1; a->card = mesh(planeGeo(1, 1), a->mat); a->card->order = 6; a->card->cast = false; a->card->dynamic = true; parent->add(a->card);
  w.keep(a); w.lateTick([p = a.get()](double t, World& q) { p->update(t, q); }); return a;
}

// ------------------------------------------------------------------ blown away
namespace people {
vec2 middleOf(const Cast& w, const Spine& s) { vec2 n = neckOf(w, s); return {n.x * 0.75, lerp(s.hipY, n.y, 0.8)}; }
double lowest(const Cast& w, const Spine& s, double spin) {
  const vec2 C = middleOf(w, s); const double a = rad(spin), sn = std::sin(a), cs = std::cos(a); double low = -1e9; auto add = [&](vec2 p, double r) { p = p - C; low = std::max(low, C.y + p.x * sn + p.y * cs + r); };
  Fig f; f.s = s; add(headAt(w, f).p, 104); const vec2 n = neckOf(w, s), hip{0, s.hipY}; const vec2 up = (n - hip) * (1 / std::max(1.0, length(n - hip))), out{-up.y, up.x}; for (int e : {-1, 1}) { add(hip + out * (e * w.body.wb * 0.6), 12); add(hip + out * (e * w.body.wb * 0.95) + up * (w.body.wb * 0.3), 12); add(n + out * (e * w.body.wt), 12); } for (auto* l : {s.armL, s.armR, s.legL, s.legR}) for (int i = 4; i < LIMB; i++) add({l[i][0], l[i][1]}, 6);
  return low;
}
/** A pose with legs as long as this person's. */
static Spine poseFor(const Cast& w, const std::string& name) {
  const Pose& p = poseOf(name); Spine s = spineOf(w, p); if (p.floor || p.legL.path.empty()) return s; const double k = w.legs / 250; for (auto* l : {s.legL, s.legR}) for (int i = 0; i < LIMB; i++) l[i][1] = s.hipY + (l[i][1] - s.hipY) * k; return s;
}
/** Poses one after the other: at each time that pose is reached. */
static Spine through(const Cast& w, const std::vector<std::pair<double, const char*>>& k, double u) {
  Spine s = poseFor(w, k[0].second); for (size_t i = 1; i < k.size(); i++) if (u > k[i - 1].first) s = mixNumbers(s, poseFor(w, k[i].second), ease(clamp((u - k[i - 1].first) / (k[i].first - k[i - 1].first)), "inOut")); return s;
}
static double hop(double u, double a, double b, double h) { double x = (u - a) / (b - a); return x <= 0 || x >= 1 ? 0 : 4 * h * x * (1 - x); }
static double slow(double x, double p) { return 1 - std::pow(1 - clamp(x), p); }                                      // fast start, runs out
/** Smooth value through (time, value) stops. */
static double track(const std::vector<std::pair<double, double>>& k, double u) { if (u <= k.front().first) return k.front().second; for (size_t i = 1; i < k.size(); i++) if (u < k[i].first) return lerp(k[i - 1].second, k[i].second, smoothstep(0, 1, (u - k[i - 1].first) / (k[i].first - k[i - 1].first))); return k.back().second; }
/** Flat for two frames, back up a little too far, still. */
static double squashAt(double u, double t0, double k) { double v = u - t0; return v < 0 ? 0 : v < 0.067 ? k * smoothstep(-0.02, 0.033, v) : k * std::exp(-16 * (v - 0.067)) * std::cos(26 * (v - 0.067)); }
/** Height of the middle of the body on one throw (units): up quickly, over the top at `top`, down on the ground at `down`. */
static double arc(double u, double top, double down, double from, double high, double to) { return u < top ? high - (high - from) * std::pow(1 - clamp(u / top), 2) : high - (high - to) * std::pow(clamp((u - top) / (down - top)), 2); }
constexpr double TOP = 7 / 30.0, DOWN = 19 / 30.0;                                                                      // over the top 7 frames after the hit, on the ground after 19
/** When and how hard each stunt touches the ground: that is where the dust comes from. */
std::vector<vec2> contactsOf(const std::string& how) {
  if (how == "slide") return {{0.40, 1}, {0.52, 0.6}, {0.64, 0.5}, {0.78, 0.4}}; if (how == "cling") return {{0.60, 0.55}}; if (how == "hat") return {{0.10, 0.5}, {0.28, 0.5}, {0.48, 0.4}}; if (how == "cartwheel") return {{DOWN, 0.9}, {0.86, 0.4}}; return {{DOWN, 1}, {0.87, 0.5}};
}
Move stuntAt(const Stunt& q, const Cast& w, double u) {
  Move m; const double p = q.power, H = (0.38 + 0.42 * p) / UNIT, stand = -middleOf(w, poseFor(w, "relaxed")).y, sit = -middleOf(w, poseFor(w, "slideSit")).y; m.mix = smoothstep(-SEES, -SEES + 0.067, u);
  const double crouch = 0.07 * smoothstep(-0.10, -0.03, u) * (1 - smoothstep(0, 0.03, u)), fear = u < 0 ? std::sin(u * 95) * smoothstep(-SEES, -0.05, u) : 0;       // a small shrink before it hits, and he trembles
  auto flail = [&](double k, double size) { if (k <= 0) return; int n = 0; for (auto* l : {m.s.armL, m.s.armR, m.s.legL, m.s.legR}) { const double ph = n++ * 1.9; for (int i = 0; i < LIMB; i++) { double v = i / double(LIMB - 1); l[i][0] += k * v * size * std::sin(u * 29 + ph - v); l[i][1] += k * v * size * std::cos(u * 25 + ph * 1.3 - v); } } };
  if (q.how == "cartwheel") {                                                                                         // a star, once round, back on his feet
    m.s = through(w, {{-SEES, "relaxed"}, {-0.05, "seesIt"}, {0.0, "seesIt"}, {0.12, "star"}, {0.54, "star"}, {0.66, "wobbly"}, {1.5, "wobbly"}, {1.9, "relaxed"}}, u); m.air = u > 0 && u < DOWN; m.mid = arc(u, TOP, DOWN, stand, stand + H, stand); m.spin = u < DOWN ? 360 * slow((u - 0.02) / (DOWN - 0.02), 1.15) : 0;
    const double x = u / DOWN; m.along = 3.1 * p * (x < 0 ? 0 : x < 1 ? 0.86 * (1.12 * x - 0.12 * x * x) : 0.86 + 0.14 * slow((u - DOWN) / 0.45, 2)); flail(m.air, 12); m.high = hop(u, 0.72, 0.86, 0.06); m.squash = crouch + squashAt(u, DOWN, 0.16) + squashAt(u, 0.86, 0.06);
    const double v = std::max(0.0, u - DOWN - 0.05); m.s.lean += 17 * std::exp(-2.4 * v) * std::sin(12 * v); m.s.tilt -= 13 * std::exp(-2 * v) * std::sin(12 * v + 0.6);
  } else if (q.how == "slide") {                                                                                      // his feet are gone, he hits the ground sitting and slides
    const double d = 0.40; m.s = through(w, {{-SEES, "relaxed"}, {-0.05, "seesIt"}, {0.0, "seesIt"}, {0.08, "flyBack"}, {0.26, "slideSit"}, {0.95, "slideSit"}, {1.12, "sitFloor"}}, u); m.air = u > 0 && u < d; m.mid = arc(u, 0.15, d, stand, stand + H * 0.45, sit);
    m.along = 3.9 * p * (u < 0 ? 0 : u < d ? 0.45 * u / d : 0.45 + 0.55 * slow((u - d) / 0.75, 2.2)); m.high = hop(u, d + 0.08, d + 0.2, 0.06); m.squash = crouch + squashAt(u, d, 0.2) + squashAt(u, d + 0.2, 0.07); const double left = smoothstep(0, 0.1, u) * (1 - smoothstep(0.75, 1.1, u)); m.spin = left * (6 * std::sin(u * 17) - 6); flail(left, 20);
  } else if (q.how == "cling") {                                                                                      // whipped out like a flag, sags as the wind drops, feet down, stagger
    const double k = smoothstep(0, 0.12, u) * (1 - std::pow(clamp((u - 0.36) / 0.24), 2)), wind = smoothstep(0, 0.08, u) * (1 - smoothstep(0.34, 0.6, u)); m.grabs = true; m.hang = clamp(k * 1.15);
    m.s = through(w, {{-SEES, "relaxed"}, {-0.05, "seesIt"}, {0.0, "hug"}, {0.12, "cling"}, {0.42, "cling"}, {0.60, "hugLow"}, {0.68, "hugLow"}, {0.86, "hug"}}, u); m.reach = lerp(0.40, (w.body.h * 0.97 + 168) * UNIT, k); m.s.hx += 46 * k; m.s.tilt += 14 * k;      // the head comes up out of the line of the arms, clear of the post
    m.spin = -k * track({{0, -40}, {0.10, 4}, {0.17, 17}, {0.24, -3}, {0.31, 11}, {0.38, -4}, {0.46, 0}, {0.6, -46}}, u);                                          // minus: feet up
    for (auto* l : {m.s.legL, m.s.legR}) for (int i = 0; i < LIMB; i++) { double v = i / double(LIMB - 1); l[i][1] += k * wind * v * 40 * std::sin(u * 38 - v * 3.2 + (l == m.s.legL ? 0 : 0.8)); }
    m.flap = 15 * wind; m.squash = crouch + squashAt(u, 0.60, 0.13); const double v = std::max(0.0, u - 0.62); m.s.lean += 13 * std::exp(-3.4 * v) * std::sin(11 * v); m.s.hx += 8 * std::exp(-3 * v) * std::sin(11 * v + 0.7);
  } else if (q.how == "hat") {                                                                                        // leans into it and is pushed back on his heels
    m.s = through(w, {{-SEES, "relaxed"}, {-0.05, "seesIt"}, {0.0, "seesIt"}, {0.09, "brace"}, {0.62, "brace"}, {0.86, "wobbly"}, {1.3, "relaxed"}}, u); m.along = 1.5 * p * (u < 0 ? 0 : slow(u / 0.8, 2)); m.mix *= 1 - smoothstep(1.35, 1.6, u); const double k = smoothstep(0, 0.05, u) * (1 - smoothstep(0.5, 0.75, u)); m.s.lean += k * 4 * std::sin(u * 33) - 14 * hop(u, 0, 0.2, 0.25); m.s.hx += k * 2 * std::sin(u * 41); m.flap = 7 * k; m.squash = crouch;
  } else {                                                                                                            // off his feet, once head over heels, down on his bottom
    m.s = through(w, {{-SEES, "relaxed"}, {-0.05, "seesIt"}, {0.0, "seesIt"}, {0.07, "flyBack"}, {0.16, "flyBack"}, {0.34, "tuck"}, {0.42, "tuck"}, {0.58, "slideSit"}, {0.70, "slideSit"}, {0.95, "sitFloor"}}, u); m.air = u > 0 && u < DOWN; m.mid = arc(u, TOP, DOWN, stand, stand + H, sit);
    m.spin = u < DOWN ? 360 * track({{0, 0}, {0.06, 0.02}, {DOWN, 1}}, u) : 0; const double x = u / DOWN; m.along = 3.1 * p * (x < 0 ? 0 : x < 1 ? 0.82 * (1.12 * x - 0.12 * x * x) : 0.82 + 0.18 * slow((u - DOWN) / 0.34, 1.8)); flail(m.air * smoothstep(0, 0.06, u), 16);
    m.high = hop(u, DOWN + 0.07, 0.87, 0.12); m.squash = crouch + squashAt(u, DOWN, 0.24) + squashAt(u, 0.87, 0.10); if (u > 0.95) { const double v = u - 0.95; m.s.tilt += 11 * std::exp(-1.5 * v) * std::sin(8 * v); m.s.hx += 9 * std::exp(-1.5 * v) * std::sin(8 * v + 0.5); }                                        // his head goes round
  }
  m.s.hx += fear * 3; return m;
}
}  // namespace people

/** Cartoon dust: a few soft balls that jump out to both sides of a landing, swell and are gone within half a second. */
static void puffs(World& w, std::function<vec3(double)> where, double tHit, std::vector<vec2> contacts, double size) {
  static Tex ball = tex(128, 128, [](Canvas& c) { c.clear(); for (int pass = 0; pass < 2; pass++) for (auto [x, y, r] : {std::array<double, 3>{44, 74, 30}, {82, 78, 28}, {62, 52, 33}}) { const double d = pass ? 0 : 1; ell(c, x + d * 2, y + d * 5, r, r, 0, fillInk(Rgba(pass ? "#f6ecdc" : "#cdbba8"))); } });
  auto m = uniqueMat("#ffffff", {.pattern = Pat::None, .side = Side::Double, .map = ball, .blend = Blend::Card}); m->special = 1; std::vector<N> l; auto g = group(); g->dynamic = true; w.add(g); for (size_t i = 0; i < contacts.size() * 7; i++) { auto n = mesh(planeGeo(1, 1), m); n->order = 5; n->cast = false; l.push_back(n); g->add(n); }
  w.lateTick([=](double t, World& q) { m->castCol = mix(hex(q.look.face.cast), color{1, 1, 1}, 0.5); const vec3 r = q.cam.rot * vec3{1, 0, 0}, right = normalize({r.x, 0, r.z}), toLens{-right.z, 0, right.x};
    for (size_t c = 0; c < contacts.size(); c++) for (int i = 0; i < 7; i++) { N n = l[c * 7 + i]; const double u = (t - tHit - contacts[c].x) / (0.42 + 0.05 * (i % 3)), k = contacts[c].y * size; n->visible = u > 0 && u < 1; if (!n->visible) continue; const double s = i - 3, out = 1 - (1 - u) * (1 - u), big = 0.30 * k * (1 - 0.1 * std::fabs(s)) * smoothstep(0, 0.18, u) * std::sqrt(std::max(0.0, 1 - std::pow(u, 2.2)));
      n->pos = where(contacts[c].x) + right * (s * k * (0.07 + 0.15 * out)) + vec3{0, big * 0.36 + 0.12 * k * out * (1 + 0.5 * ((i * 5) % 3)), 0} + toLens * (i % 2 ? 0.34 : -0.3); n->rot = quat::axis({0, 1, 0}, std::atan2(toLens.x, toLens.z)) * quat::axis({0, 0, 1}, s * 0.7 + u * s * 0.3); n->scl = vec3{1, 1, 1} * std::max(0.001, big); } });
}
/** A hat on its own way: straight up, tumbling head over heels, down again, and there it lies, whole and the right way up. rest(right, side): where, given the picture's right and which way (+1, -1) he flew. */
static void flyingHat(World& w, vec3 head, std::function<vec3(vec3, double)> rest, vec3 dir, double tHit, double size) {
  constexpr double PAPER = 300, MIDDLE = 24; auto map = std::make_shared<Texture>(600, 600); auto m = uniqueMat("#ffffff", {.pattern = Pat::None, .side = Side::Double, .blend = Blend::Card}); m->special = 1; m->s.map = map;       // units; the brim is drawn 24 below the middle of the paper, so he turns round the middle of the hat
  auto n = mesh(planeGeo(PAPER * UNIT, PAPER * UNIT), m); n->order = 4; n->cast = false; n->dynamic = true; w.add(n);
  w.lateTick([=](double t, World& q) {
    const double T = 0.95, u = t - tHit - 0.045, k = clamp(u / T), late = std::max(0.0, u - T); n->visible = u >= 0; if (u < 0) return; const vec3 r = q.cam.rot * vec3{1, 0, 0}, right = normalize({r.x, 0, r.z}); const vec3 to = rest(right, dot(dir, right) < 0 ? -1 : 1);
    const double way = dot(to - head, right) < 0 ? -1 : 1, go = slow(k, 1.35), scale = size * lerp(1, 0.86, k), wobble = late > 0 ? std::exp(-7 * late) * std::sin(22 * late) : 0; vec3 p = mix(head, to, ease(k, "inOut")); p.y = lerp(head.y, to.y, k * k) + 1.25 * std::sin(PI * std::pow(k, 0.8)) + hop(u, T, T + 0.2, 0.07);
    const vec3 d = q.cam.pos - p; const double above = std::atan2(d.y, std::hypot(d.x, d.z)) * 180 / PI, tumble = lerp(12, 360 + clamp(above, 6, 40), go) + 10 * wobble, turn = way * 360 * go + 7 * wobble;                                    // lying there we see it from as high as the lens is
    Canvas& c = map->c; c.setTransform(1, 0, 0, 1, 0, 0); c.clear(); c.save(); c.translate(300, 300); c.scale(2, 2); c.rotate(rad(turn)); c.translate(0, 66 + MIDDLE); Light L; L.ang = 140 - turn; drawHat(c, 0, L, tumble); c.restore(); map->dirty = true;
    p.y += MIDDLE * UNIT * scale; const double low = p.y - (MIDDLE + 126 * std::fabs(std::sin(rad(tumble))) + 9) * UNIT * scale, over = q.cam.pos.y - to.y, near = low < to.y && k > 0.6 ? clamp(over / std::max(0.05, q.cam.pos.y - low), 0.5, 1.0) : 1;                       // close to the ground the paper comes a little toward the lens (same place in the picture), so the pavement cuts nothing off the brim
    n->pos = q.cam.pos + (p - q.cam.pos) * near; n->scl = vec3{1, 1, 1} * (scale * near); n->rot = quat::axis({0, 1, 0}, std::atan2(d.x, d.z)); m->castCol = mix(hex(q.look.face.cast), color{1, 1, 1}, 0.4); });
}
std::shared_ptr<Actor> blown(World& w, const std::string& person, vec3 at, double tHit, vec3 dir, double power, BlownOpt o) {
  const vec3 d = normalize({dir.x, 0, dir.z}); auto p = w.keep(std::make_shared<Actor>(person, ActorOpt{.at = o.walkFrom ? *o.walkFrom : at, .turn = 1, .h = o.h})); w.add(p->node); p->key({.t = -9, .dur = 0, .face = o.face, .pose = o.pose});
  if (o.walkFrom) { const double T = length(at - *o.walkFrom) / 1.2; p->key({.t = tHit - SEES - T, .dur = T, .at = at, .walk = 1}); }
  const bool hat = o.hat || o.how == "hat"; const Cast& who = castOf(person); const double look = o.lookTime > 0 ? o.lookTime : o.how == "hat" ? 0.9 : o.how == "cling" ? 1.25 : o.how == "slide" ? 1.35 : 1.3;
  const Stunt q{o.how, tHit, power, o.land, d, o.post, o.lookAfter, look, o.grip}; setStunt(*p, q, hat);
  if (hat) { const vec3 end = at + d * stuntAt(q, who, 2).along + vec3{0, o.land, 0}; flyingHat(w, at + vec3{0, (who.legs + who.body.h + 95 + 85) * UNIT * o.h, 0}, [=](vec3 right, double side) { return o.hatTo ? *o.hatTo : o.how == "hat" ? at + d * 4.2 + vec3{0, o.land, 0} : end - right * (side * 1.0) + vec3{-right.z, 0, right.x} * 0.15; }, d, tHit, o.h); }
  World* world = &w; puffs(w, [=, &who](double c) { if (o.how != "cling") return at + d * stuntAt(q, who, c).along + vec3{0, o.land, 0}; const vec3 r = world->cam.rot * vec3{1, 0, 0}, right = normalize({r.x, 0, r.z}); vec3 x = o.post + right * ((dot(d, r) < 0 ? -1 : 1) * 0.37); x.y = at.y; return x; }, tHit, contactsOf(o.how), o.h);
  p->key({.t = tHit - SEES, .dur = 0.05, .face = "notice", .gaze = vec2{0, 0}}).key({.t = tHit - 0.01, .dur = 0.05, .face = "terror"});
  const double land = o.how == "slide" ? 0.40 : o.how == "cling" ? 0.60 : o.how == "hat" ? 0.09 : DOWN; p->key({.t = tHit + land, .dur = 0.03, .face = "wince"});
  if (o.how == "hat") { p->key({.t = tHit + 0.72, .dur = 0.12, .face = "surprised"}); if (!o.lookAfter) p->key({.t = tHit + 1.6, .dur = 1.6, .at = at + d * 2.2, .walk = 1}); }
  else p->key({.t = tHit + land + 0.24, .dur = 0.1, .face = "dazed"}).key({.t = tHit + look, .dur = 0.1, .face = o.how == "cling" ? "nervous" : "surprised", .gaze = vec2{0.1, o.lookAfter ? 0 : -0.7}});     // eyes shut on impact, then nobody home, then: what was that?
  p->blink({tHit + look - 0.05, tHit + look + 0.75}); p->live(w); return p;
}
}  // namespace rk
