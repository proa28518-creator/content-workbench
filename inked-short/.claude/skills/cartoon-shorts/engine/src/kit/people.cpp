// Acting over time, and the figure as a card in the 3D world.
#include "people_int.h"
#include "car.h"

namespace rk {
using namespace people;
namespace {
// ------------------------------------------------------------------ acting: keys -> one frame
/** Progress of a change, 0..1, then a small overshoot that dies out: nothing in this style stops dead. speed: eyes are quicker than the head, the head quicker than the arms. */
double reach(const Key& k, double t, double speed, double bounce) {
  double d = k.dur * speed, late = t - k.t - d; if (d <= 0) return t < k.t ? 0 : 1; if (late < 0) return ease(clamp((t - k.t) / d), k.ease); return late < 0.6 ? 1 + k.settle * bounce * std::exp(-8 * late) * std::sin(20 * late) : 1;
}
/** Value that stays with the pose until a key sets it. */
struct Hold { double v = 0, on = 0; void to(double target, double w) { v = on > 0 ? lerp(v, target, w) : target; on = on >= 1 ? 1 : lerp(on, 1, clamp(w)); } double over(double base) const { return lerp(base, v, on); } };
struct HandHold { vec2 v; double on = 0; };
constexpr double LEAD = 2 / 30.0;                             // pupils go first, the head follows two frames later
/** A head pop: up within two frames, half as far again over the top, settled a quarter of a second later. */
double popAt(double u) { return u <= 0 ? 0 : u < 0.067 ? ease(u / 0.067, "out") : 1 + 1.25 * std::exp(-11 * (u - 0.067)) * std::sin(18 * (u - 0.067)); }
/** Quick look: there within two frames, stays, comes back. */
double dartAt(double u) { return u <= 0 ? 0 : smoothstep(0, 0.05, u) * (1 - smoothstep(0.21, 0.28, u)); }
/** Lid of a placed blink: two frames shut, one half open. */
double blinkAt(double u) { return u < -1e-6 || u > 0.0999 ? 0 : u < 0.0666 ? 1 : 0.5; }

struct Acting {
  const Cast* who; std::vector<Key> keys; std::vector<double> blinks; vec3 home; std::optional<vec3> wheel[2]; double seed = 0; std::string rest = "stand";
  struct Grip { vec3 p; double on = 0; };
  /** Where he is on a walk: s metres of the way from a to b. k eases the swing in and out; open: he was already walking when the scene began. */
  struct Walk { bool on = false; vec3 a, b; double s = 0, k = 1; bool open = false; double strut = 0; Spine rest; };
  struct Frame { Fig f; vec3 at; Grip grip[2]; Walk walk; Grip press[2]; double push = 1, seat = 0, spin = 0, squash = 0; bool hang = false; };   // seat: 0 on his feet, 1 in the seat. spin: the whole figure turned on the paper, degrees, round his middle or (hang) round his hands. squash: flattened by a landing
  static vec2 handOf(const Spine& s, bool left) { auto* a = left ? s.armL : s.armR; return {a[LIMB - 1][0], a[LIMB - 1][1]}; }

  Frame play(double t) const {
    Pose P = poseOf(rest); Fig f; f.s = spineOf(*who, P); f.face = faceOf("deadpan"); flags(f, P); f.time = t;
    Hold yaw, pitch, tilt, lean, sweat, shake, squeeze, wind, pop; vec2 dart; bool darting = false; Walk walk; HandHold hand[2]; Grip grip[2], press[2]; double push = 1, slam = 0, shades = 0, inHand = 0; std::string talk; double sweatFrom = -1; vec3 at = home; for (int i = 0; i < 2; i++) if (wheel[i]) grip[i] = {*wheel[i], P.seat ? 1.0 : 0.0};
    for (const Key& k : keys) {
      if (t < k.t) break; double body = reach(k, t, 1, 1), head = reach(k, t - (k.gaze && k.yaw && k.dur > 0 ? LEAD : 0), 0.85, 1), eyes = reach(k, t, 0.55, 0.3), look = reach(k, t, 0.5, 1.6), brow = reach(k, t, 0.75, 2.6), lips = reach(k, t, 0.6, 0.6);
      if (!k.pose.empty()) {
        P = poseOf(k.pose); f.s = mixNumbers(f.s, spineOf(*who, P), body); if (body > 0.5) flags(f, P);
        for (int i = 0; i < 2; i++) { if (!(i ? k.handR : k.handL)) hand[i].on = lerp(hand[i].on, 0, clamp(body)); if (!(i ? k.gripR : k.gripL) && !(wheel[i] && P.seat)) grip[i].on = lerp(grip[i].on, 0, clamp(body)); else if (wheel[i] && P.seat && !(i ? k.handR : k.handL)) { grip[i].p = *wheel[i]; grip[i].on = lerp(grip[i].on, 1, clamp(body)); } }        // a new pose lets go of an earlier hand target
      }
      if (!k.face.empty()) { const Face& a = faceOf(k.face); f.face.eyeL = mixEye(f.face.eyeL, a.eyeL, eyes); f.face.eyeR = mixEye(f.face.eyeR, a.eyeR, eyes); f.face.browL = mixNumbers(f.face.browL, a.browL, brow); f.face.browR = mixNumbers(f.face.browR, a.browR, brow); f.face.mouth = mixMouth(f.face.mouth, a.mouth, lips); if (a.sweat) { if (sweatFrom < 0) sweatFrom = k.t; } else if (sweat.on <= 0 || sweat.v < 0.05) sweatFrom = -1; f.face.sweat = a.sweat; f.face.skin = mixNumbers(f.face.skin, a.skin, lips); }
      for (auto* n : {&k.eyes, &k.eyeL}) if (!n->empty()) f.face.eyeL = mixEye(f.face.eyeL, eyeOf(*n), eyes);
      for (auto* n : {&k.eyes, &k.eyeR}) if (!n->empty()) f.face.eyeR = mixEye(f.face.eyeR, eyeOf(*n), eyes);
      if (!k.brows.empty()) { auto b = browsOf(k.brows); f.face.browL = mixNumbers(f.face.browL, b[0], brow); f.face.browR = mixNumbers(f.face.browR, b[1], brow); }
      if (!k.mouth.empty()) f.face.mouth = mixMouth(f.face.mouth, mouthOf(k.mouth), lips);
      if (k.gaze) f.gaze = f.gaze + (*k.gaze - f.gaze) * look;
      if (k.browL) f.browL = lerp(f.browL, *k.browL, brow); if (k.browR) f.browR = lerp(f.browR, *k.browR, brow); if (k.glasses) f.glasses = lerp(f.glasses, *k.glasses, body);
      auto set = [&](Hold& h, const std::optional<double>& v, double base, double w) { if (!v) return; if (h.on <= 0) h.v = base; h.on = 1; h.v = lerp(h.v, *v, w); };
      set(yaw, k.yaw, f.s.yaw, head); set(pitch, k.pitch, f.s.pitch, head); set(tilt, k.tilt, f.s.tilt, head); set(lean, k.lean, f.s.lean, body); set(sweat, k.sweat, 0, clamp(body)); if (k.sweat) { if (*k.sweat > 0 && sweatFrom < 0) sweatFrom = k.t; } set(shake, k.shake, 0, clamp(body));
      for (int i = 0; i < 2; i++) if (auto& h = i ? k.handR : k.handL) { vec2 from = hand[i].on > 0 ? hand[i].v : handOf(f.s, !i) - neckOf(*who, f.s); hand[i].v = from + (*h - from) * body; hand[i].on = 1; grip[i].on = lerp(grip[i].on, 0, clamp(body)); }
      for (int i = 0; i < 2; i++) if (auto& g = i ? k.gripR : k.gripL) { grip[i].p = grip[i].on > 0 ? mix(grip[i].p, *g, body) : *g; grip[i].on = lerp(grip[i].on, 1, clamp(body)); }
      set(squeeze, k.squeeze, 0, clamp(body)); set(wind, k.wind, 0, clamp(body)); if (k.pop) { if (pop.on <= 0) pop.v = 0; pop.on = 1; pop.v = lerp(pop.v, *k.pop, k.dur > 0 ? popAt(t - k.t) : 1); }
      if (k.dart) { double u = dartAt(t - k.t); dart = dart + (*k.dart - dart) * u; darting = darting || u > 0; } if (k.blink) f.blink = std::max(f.blink, blinkAt(t - k.t));
      if (k.shades) shades = lerp(shades, *k.shades, k.dur > 0 ? clamp(body, 0, 1.15) : 1); if (k.shadesInHand) inHand = k.dur > 0 ? lerp(inHand, *k.shadesInHand, clamp((t - k.t) / k.dur)) : *k.shadesInHand; if (k.glint > 0 && t < k.t + k.glint) f.glint = clamp((t - k.t) / k.glint, 0.001, 0.999); if (k.slam) slam = lerp(slam, *k.slam, body); if (k.push) push = lerp(push, *k.push, clamp(body));
      for (int i = 0; i < 2; i++) { const bool other = i ? (k.gripR || k.handR) : (k.gripL || k.handL); if (auto& g = i ? k.pressR : k.pressL) { press[i].p = press[i].on > 0.01 ? mix(press[i].p, *g, clamp(body, 0, 1.03)) : *g; press[i].on = lerp(press[i].on, 1, clamp(body)); } else if (other || !k.pose.empty()) press[i].on = lerp(press[i].on, 0, clamp(body)); }
      if (!k.talk.empty()) talk = k.talk == "off" ? "" : k.talk;
      if (k.at) {
        double u = k.dur > 0 ? (k.walk ? clamp((t - k.t) / k.dur) : clamp(body)) : 1; vec3 from = at; at = at + (*k.at - at) * u;
        if (k.walk && k.dur > 0) { double after = t - k.t - k.dur; walk = {after < 0.3, from, *k.at, length(*k.at - from) * u, 1 - smoothstep(0, 0.3, after), k.t < 0.05}; if (!walk.open) walk.k *= smoothstep(0, 0.25, t - k.t); }
      }
    }
    f.hairUp = 9 * smoothstep(26, 37, -std::min(f.face.browL.y - f.browL, f.face.browR.y - f.browR)) + 11 * smoothstep(37, 46, -std::min(f.face.browL.y - f.browL, f.face.browR.y - f.browR));
    f.squeeze = clamp(squeeze.v); f.wind = wind.v; finish(f, t, yaw, pitch, tilt, lean, shake, hand); f.s.hy -= pop.v * 6.2;                                 // 6.2 units = 3 % of a head
    f.gaze = f.gaze + (darting ? dart - f.gaze : vec2{}) * dartWeight(t) + restless(t);
    f.sweatSize = sweat.on > 0 ? sweat.v : 1; if (sweatFrom >= 0) { double a = std::fmod(t - sweatFrom, 3.2); f.sweat = 0.3 * clamp(a / 0.26) + std::max(0.0, a - 0.26) * 0.66; }   // the drop swells in a quarter of a second, then runs down from brow to cheek in about 0.7 s
    if (!talk.empty()) { double b = std::floor(t * 8.5) / 8.5; f.face.mouth = mixMouth(mouthOf(talkMouth(talk, b - 0.01)), mouthOf(talkMouth(talk, b + 0.01)), clamp((t - b) / 0.05)); }
    for (double b : blinks) f.blink = std::max(f.blink, blinkAt(t - b));
    double b = std::fmod(t + seed, 3.1); if (!placedBlinks() && talk.empty() && f.face.eyeL.b.ring < 2 && f.face.eyeR.b.ring < 2 && b < 0.134) f.blink = b < 0.034 ? 0.55 : b < 0.1 ? 1 : 0.5;                                                // eyes shut for two frames, half shut on either side
    f.shades = shades; f.inHand = clamp(inHand);
    if (const double fear = smoothstep(8, 16, f.face.skin.jaw); fear > 0) {                                                 // a scream is never a frozen picture: pupils dart, the jaw shakes, brows and eyes quiver
      auto jump = [&](double rate, double k) { double q = std::floor(t * rate); return std::sin(q * k + 1.7) * std::sin(q * 5.3 + k); }; f.gaze = f.gaze + vec2{0.42 * jump(11, 12.9), 0.30 * jump(11, 7.7)} * fear;
      const double open = 1 + fear * (0.055 * std::sin(t * 40) + 0.05 * std::sin(t * 13)), wide = 1 + fear * 0.045 * std::sin(t * 27 + 1); for (int i = 0; i < LIP; i++) { f.face.mouth.l.bot[i][1] *= open; f.face.mouth.l.top[i][0] *= wide; f.face.mouth.l.bot[i][0] *= wide; } f.face.skin.jaw *= 1 + 1.6 * (open - 1);
      for (int i = 0; i < 2; i++) { Eye& e = i ? f.face.eyeR : f.face.eyeL; e.b.ring *= 1 + fear * 0.035 * std::sin(t * 33 + i * 2); e.b.rx *= 1 + fear * 0.12 * std::sin(t * 46 + i); e.b.ry *= 1 + fear * 0.12 * std::sin(t * 46 + i); Brow& b = i ? f.face.browR : f.face.browL; b.y += fear * 1.8 * std::sin(t * 37 + i * 1.6); b.rot += fear * 3 * std::sin(t * 29 + i); }
    } f.slam = std::max(0.0, slam); f.strut = P.strut; walk.strut = P.strut;
    Frame r{f, at, {grip[0], grip[1]}, walk}; for (int i = 0; i < 2; i++) r.press[i] = press[i]; r.push = push; r.seat = seatedness(t); return r;
  }
  /** 1 in the seat, 0 on his feet, in between while he gets in. */
  double seatedness(double t) const { double q = poseOf(rest).seat; for (const Key& k : keys) if (!k.pose.empty() && t >= k.t) q = lerp(q, poseOf(k.pose).seat, k.dur > 0 ? clamp((t - k.t) / k.dur) : 1); return q; }
  bool placedBlinks() const { return !blinks.empty() || std::any_of(keys.begin(), keys.end(), [](const Key& k) { return k.blink; }); }
  double dartWeight(double t) const { double w = 0; for (const Key& k : keys) if (k.dart) w = std::max(w, dartAt(t - k.t)); return w; }
  /** Eyes at rest are never quite still: a tiny jump about every 0.8 s. */
  vec2 restless(double t) const { double q = (t + seed) / 0.8, n = std::floor(q), k = smoothstep(0, 0.06, q - n); auto spot = [&](double i) { return vec2{std::sin(i * 12.9 + seed) * 0.09, std::sin(i * 7.7 + 2) * 0.05}; }; return spot(n - 1) + (spot(n) - spot(n - 1)) * k; }
  static void flags(Fig& f, const Pose& p) {
    auto has = [](const std::string& s, char c) { return s.find(c) != std::string::npos; };
    f.nearL = has(p.near, 'L'); f.nearR = has(p.near, 'R'); f.farL = has(p.far, 'L'); f.farR = has(p.far, 'R'); f.farLegL = has(p.farLeg, 'L'); f.farLegR = has(p.farLeg, 'R'); f.belt = p.seat; f.beltDir = p.lean > 2 ? -1 : p.lean < -2 ? 1 : f.beltDir;   // an upright pose keeps the side the belt was on
  }
  /** Overrides on top of the pose. The shoulders follow the neck, hands keep their place (on the wheel, on the hip). */
  void finish(Fig& f, double t, const Hold& yaw, const Hold& pitch, const Hold& tilt, const Hold& lean, const Hold& shake, const HandHold hand[2]) const {
    vec2 n0 = neckOf(*who, f.s); double y = yaw.over(f.s.yaw); f.s.bodyYaw = clamp(f.s.bodyYaw + (y - f.s.yaw) * 0.55, -1.2, 1.2); f.s.yaw = y; f.s.pitch = pitch.over(f.s.pitch); f.s.tilt = tilt.over(f.s.tilt); f.s.lean = lean.over(f.s.lean);
    double p = seed; f.s.tilt += std::sin(t * 2.3 + p) * 1.1 + std::sin(t * 5.9 + p * 2) * 0.35; f.s.hy += std::sin(t * 3.4 + p) * 1.8; f.s.lean += std::sin(t * 1.7 + p) * 0.4;                                                        // breathing: never fully still
    if (shake.v > 0) { double s = shake.v; f.s.hx += std::sin(t * 57) * s; f.s.hy += std::sin(t * 71 + 1) * s * 0.6; f.s.tilt += std::sin(t * 63) * s * 0.4; }
    if (f.squeeze > 0) { f.s.hipY -= 7.2 * f.squeeze; f.s.hy += 5.5 * f.squeeze; }                                       // shoulders come up 2 cm, the chin sinks between them
    if (shake.v > 0) f.tremor = shake.v;
    vec2 d = neckOf(*who, f.s) - n0; for (auto* a : {f.s.armL, f.s.armR}) for (int i = 0; i < LIMB; i++) { double k = 1 - smoothstep(0, 1, i / double(LIMB - 1)); a[i][0] += d.x * k; a[i][1] += d.y * k; }
    if (!f.belt) { moveHand(f.s, true, {std::sin(t * 2.9 + p) * 2.4, std::sin(t * 2.9 + p) * 1.4}); moveHand(f.s, false, {std::sin(t * 2.6 + p + 1) * 2.4, std::sin(t * 2.6 + p + 1) * 1.4}); }
    for (int i = 0; i < 2; i++) if (hand[i].on > 0) moveHand(f.s, !i, (neckOf(*who, f.s) + hand[i].v - handOf(f.s, !i)) * hand[i].on);
  }
  /** The frame, with the hair trailing a little behind a turn of the head. */
  Frame at(double t) const { Frame now = play(t); if (who->hair.locks.empty()) return now; Spine s = play(t - 0.07).f.s; now.f.hairLag = clamp((s.yaw - now.f.s.yaw) * 70 + (s.tilt - now.f.s.tilt) * -1.4, -30, 30); return now; }
};
/** Small on screen, a face is drawn with a heavier pen. px: pixels a unit; a head 15 % of the frame wide has 0.76. */
double boldFor(double px) { return 1 + 0.26 * smoothstep(1.35, 0.6, px); }
/** How much of the fine drawing of the hair shows: nothing below 0.55 pixels a unit, all of it from 1 on. */
double closeFor(double px) { return smoothstep(0.55, 1.0, px); }
Light lightFrom(const FaceLight& F, double ang) { Light L; L.ang = ang; L.amt = F.amt; L.body = F.body; L.skin = Rgba(F.key); L.shade = Rgba(F.shade); L.bodyCol = Rgba(F.bodyCol); return L; }

/** The part of the drawing plane a figure needs, in units. */
struct Box { double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9; void add(double x, double y, double r) { x0 = std::min(x0, x - r); x1 = std::max(x1, x + r); y0 = std::min(y0, y - r); y1 = std::max(y1, y + r); } double w() const { return x1 - x0; } double h() const { return y1 - y0; } };
void cover(Box& b, const Cast& who, const Fig& f) {
  vec2 n = neckOf(who, f.s); b.add(n.x, n.y - 100, 134); b.add(n.x, n.y - 140, 118); b.add(n.x, n.y + who.body.h / 2, who.body.wb + 24); b.add(n.x * 0.4, n.y + who.body.h, 60);
  for (auto* l : {f.s.armL, f.s.armR, f.s.legL, f.s.legR}) for (int i = 0; i < LIMB; i++) b.add(l[i][0], l[i][1], 26);
}
Tex softBlob() {
  static Tex t = tex(64, 64, [](Canvas& c) { c.fillStyle("#fff"); c.fillRect(0, 0, 64, 64); auto g = c.createRadialGradient(32, 32, 2, 32, 32, 32); g.addColorStop(0, "rgba(30,22,20,.9)").addColorStop(0.55, "rgba(30,22,20,.6)").addColorStop(1, "rgba(30,22,20,0)"); c.fillStyle(Paint(g)); c.fillRect(0, 0, 64, 64); }); return t;
}
}  // namespace

// ------------------------------------------------------------------ the figure in the world
struct Actor::Impl {
  ActorOpt o; Acting act; double s, ceiling = -1e9, roof = 1e9; struct Lift { double x0, x1, k, whole = 0; }; std::vector<Lift> lifts; struct Ring { bool on = false; vec3 c; quat q; double r = 0; } ring; N wheelNode; double held[2] = {60, 135}; static constexpr int STRIPS = 18; Box box; double res = 0; long last = -1; Tex map, nearMap; N pivot, card, nearCard, shadow, blob; mat4 flat; std::vector<N> strips; Mat mat, nearMat; bool ready = false; struct { bool on = false; double stand, seat, t0, t1; } fit; Stunt stunt;   // fit: full height beside the car, the size of the seat inside it

  /** Upright slice of the unit card from u0 to u1, a hair wider than needed so neighbours close. */
  static Geo strip(double u0, double u1) { auto g = geometry(); u0 = std::max(0.0, u0 - 0.002); u1 = std::min(1.0, u1 + 0.002); for (int i = 0; i < 4; i++) { double u = i == 1 || i == 2 ? u1 : u0, v = i > 1; g->vert({u - 0.5, v - 0.5, 0}, {0, 0, 1}, {u, v}); } g->tri(0, 1, 2); g->tri(0, 2, 3); return g; }
  static Mat cardMat() { auto m = uniqueMat("#ffffff", {.pattern = Pat::None, .side = Side::Double, .blend = Blend::Card}); m->special = 1; return m; }
  Impl(const std::string& person, ActorOpt opt) : o(opt) {
    act.who = &castOf(person); act.home = o.at; act.seed = std::fmod(person.size() * 1.7 + std::fabs(o.at.x) * 3.1 + 1.2, 2.6); act.rest = o.seated ? "driveFront" : "stand"; s = UNIT * o.h * act.who->h;
    pivot = group(); mat = cardMat(); card = mesh(planeGeo(1, 1), mat); card->order = 4; card->cast = o.cast; card->dynamic = true; pivot->add(card);
    if (o.armsFront > 0) { nearMat = cardMat(); nearCard = group(); pivot->add(nearCard); for (int i = 0; i < STRIPS; i++) { auto n = mesh(strip(i / double(STRIPS), (i + 1) / double(STRIPS)), nearMat); n->order = 5; n->cast = false; strips.push_back(n); nearCard->add(n); } }
  }
  /** The pose he starts in, without sway: what the car is fitted to. */
  Fig neutral() const { Fig f; std::string name = act.rest; for (auto& k : act.keys) if (!k.pose.empty()) { name = k.pose; break; } if (fit.on) name = "drive"; f.s = spineOf(*act.who, poseOf(name)); return f; }
  double headOf(const Fig& f) const { return neckOf(*act.who, f.s).y + (-95 + f.s.hy) * std::cos(rad(f.s.lean * 0.6)); }
  /** Once, when all keys are known: a canvas just big enough for every pose this figure takes. */
  void prepare(Node& node) {
    ready = true; { Fig f = neutral(); ceiling = headOf(f) - 149; } cover(box, *act.who, act.play(-1e3).f); for (auto& k : act.keys) { for (double d : {0.0, k.dur, k.dur + 0.08}) cover(box, *act.who, act.play(k.t + d).f); if (k.gripL || k.gripR || act.wheel[0]) { box.add(-190, -160, 60); box.add(190, -160, 60); } }   // hands on a wheel can end up on either side; reachFor() makes more room if they need it
    if (std::any_of(act.keys.begin(), act.keys.end(), [](const Key& k) { return k.walk != 0; })) { box.add(-110, -20, 40); box.add(110, 10, 40); box.add(0, -act.who->legs - act.who->body.h - 190, 50); }
    if (stunt.tHit < 1e8) for (double u = -SEES; u < 1.6; u += 0.04) { Fig f; f.s = stuntAt(stunt, *act.who, u).s; for (int k = 0; k < 2; k++, f.s = mirrored(f.s)) { cover(box, *act.who, f); const vec2 h = headAt(*act.who, f).p; box.add(h.x, h.y, 150); } } if (stunt.tHit < 1e8) { box.x0 -= 24; box.x1 += 24; box.y0 -= 24; box.y1 += 24; }    // paper for every moment of the flight, head and hair included
    placeCard(); if (!o.seated && o.groundShadow) groundShadow(node);
  }
  void placeCard() { flat = mat4::translate({(box.x0 + box.x1) / 2 * s, -(box.y0 + box.y1) / 2 * s, 0}) * mat4::scale({box.w() * s, box.h() * s, 1}); card->local = flat; }
  /** A hand or foot that would stick out of the canvas gets more paper instead of being cut off. */
  void reachFor(vec2 p, double r) {
    p = {clamp(p.x, -520, 520), clamp(p.y, box.y0 - 300, box.y1 + 200)}; if (p.x - r >= box.x0 && p.x + r <= box.x1 && p.y - r >= box.y0 && p.y + r <= box.y1) return;
    box.add(p.x, p.y, r + 30); res = 0; placeCard(); if (shadow) shadowShape();
  }
  /** The shadow of a figure: a plain capsule along the sun, sharp at the feet and softer with distance, plus a dark smudge under the shoes. */
  void groundShadow(Node& node) {
    auto m = uniqueMat("#000000", {.pattern = Pat::None, .side = Side::Double, .opacity = 0.8, .blend = Blend::Multiply, .depthWrite = false, .offset = -2}); m->col = {0.03, 0.02, 0.018}; m->special = 2;
    auto g = planeGeo(1, 1); g->translate(0, 0.5, 0); shadow = mesh(g, m); shadowShape(); shadow->order = 2; shadow->cast = false; node.add(shadow);
    auto b = uniqueMat("#ffffff", {.pattern = Pat::None, .side = Side::Double, .map = softBlob(), .blend = Blend::Multiply, .depthWrite = false, .unlit = true, .fog = false, .offset = -3}); blob = mesh(planeGeo(0.42 * o.h, 0.17 * o.h), b); blob->order = 3; blob->cast = false; node.add(blob);
  }
  void shadowShape() { double top = act.who->legs + act.who->body.h + 200, k[4] = {-box.x0 / box.w(), box.w() / 360, (top + box.y1) / 360, box.y1 / (top + box.y1)}; std::copy(k, k + 4, shadow->mat->glowAt); }
  /** up: metres he is off the ground, spin: how he lies in the air. The shadow runs away along the sun and gets shorter when he is stretched out flat. */
  void layShadow(World& w, double heading, double parentYaw, double up = 0, double spin = 0) {
    vec3 sun = w.sunDir; double el = std::max(0.2, sun.y), len = clamp(std::hypot(sun.x, sun.z) / el, 0.5, 2.6), az = std::atan2(-sun.x, -sun.z), top = act.who->legs + act.who->body.h + 200, H = (top + box.y1) * s;
    quat back = quat::axis({0, 1, 0}, -parentYaw); vec3 X = back * vec3{std::cos(heading), 0, -std::sin(heading)} * (box.w() * s), Y = back * vec3{std::sin(az), 0, std::cos(az)} * (H * len), O = Y * (-box.y1 / (top + box.y1)) + vec3{0, 0.008 - up, 0}; if (up != 0 || spin != 0) { const double k = 0.5 + 0.5 * std::fabs(std::cos(rad(spin))); O = O + Y * (std::max(0.0, up) / H + (1 - k) * 0.15); Y = Y * k; }
    mat4 m; double v[16] = {X.x, X.y, X.z, 0, Y.x, Y.y, Y.z, 0, 0, 1, 0, 0, O.x, O.y, O.z, 1}; std::copy(v, v + 16, m.m); shadow->local = m; blob->pos = {0, 0.012 - up, 0}; blob->scl = vec3{1, 1, 1} * (up > 0.02 ? lerp(1.5, 0.7, clamp(up / 1.2)) : 1); blob->rot = quat::axis({0, 1, 0}, heading - parentYaw) * quat::axis({1, 0, 0}, -PI / 2); shadow->visible = w.look.sun.k > 0.4 && inSeat < 0.5; blob->visible = shadow->visible;
  }
  /**
   * Near arms: the same picture pulled toward the camera and shrunk to match, so on screen nothing moves but hands lie over a 3D steering wheel.
   * Holding something, the card is cut into upright strips: the hand comes forward to the thing it holds, the shoulder stays at the body, so the arm never pokes through the door.
   */
  void liftArms(const mat4& world, vec3 eye) {
    double base = clamp(1 - o.armsFront / std::max(0.05, length(world.position() - eye)), 0.1, 1), rest = lifts.empty() ? base : clamp(1 - (0.03 + pull) / std::max(0.05, length(world.position() - eye)), 0.1, 1);
    for (int i = 0; i < STRIPS; i++) {
      double x = lerp(box.x0, box.x1, (i + 0.5) / STRIPS), k = rest; for (auto& l : lifts) { double u = std::fabs(l.x1 - l.x0) < 1 ? 1 : (x - l.x0) / (l.x1 - l.x0); if (u > 0) k = std::min(k, lerp(rest, l.k, clamp(u / 0.55))); if (l.whole > 0 && std::fabs(x - l.x1) < l.whole + box.w() / STRIPS) k = std::min(k, l.k); }   // the outer half of the arm lies as far forward as the hand
      strips[i]->local = inverse(world) * mat4::translate(eye) * mat4::scale({k, k, k}) * mat4::translate(-eye) * world * flat;
    }
    nearCard->visible = card->visible;
  }
  void canvasFor(double pxPerUnit) {
    double want = clamp(pxPerUnit * 1.12, 0.25, o.density); if (res >= want * 0.93 && res <= want * 2.2) return; res = want * 1.06;
    auto fresh = [&] { return std::make_shared<Texture>((int)std::ceil(box.w() * res), (int)std::ceil(box.h() * res)); }; map = fresh(); mat->s.map = map; if (nearCard) { nearMap = fresh(); nearMat->s.map = nearMap; } last = -1;
  }
  void draw(Tex& t, const Fig& f, const Light& L, Layer layer) { Canvas& c = t->c; c.setTransform(1, 0, 0, 1, 0, 0); c.clear(); c.save(); c.setTransform(res, 0, 0, res, -box.x0 * res, -box.y0 * res); drawFigure(c, *act.who, f, L, layer, o.shoulders); c.restore(); t->dirty = true; }

  /** How far to pull a hand toward the lens (as a factor on its distance) so that its whole ball lies over the thing it holds: in front of its own spot, and of every bit of the wheel's rim that crosses it on screen. */
  double inFront(const mat4& parent, vec3 eye, vec3 p, vec3 X, vec3 Z, vec2 hand, double ball, double far, double len) const {
    double k = (1 - 0.06 / len) / far; if (!ring.on) return k; const double D = dot(p - eye, Z);
    for (int i = 0; i < 72; i++) { double a = i * PI / 36; vec3 g = parent.point(ring.c + ring.q * vec3{std::cos(a) * ring.r, std::sin(a) * ring.r, 0}), ray = g - eye; double f = D / dot(ray, Z); if (!(f > 0)) continue; vec3 h = eye + ray * f - p; vec2 q{dot(h, X) / s, -h.y / s};
      if (length(q - hand) < ball + 0.05 / s) k = std::min(k, (1 - 0.05 / length(ray)) / f); }                            // 5 cm: half a rim, its stitches and some air
    return k;
  }
  /** A circle on the lens, laid back onto the paper round a point of the drawing. Same area as an unstretched ball, so only the shape changes. */
  Round roundBall(const Camera& cam, vec3 p, vec3 X, vec2 at0, double on) const {
    const vec3 F = cam.forward(), R = cam.rot * vec3{1, 0, 0}, U = cam.rot * vec3{0, 1, 0}; auto seen = [&](vec2 q) { vec3 v = p + X * (q.x * s) - vec3{0, q.y * s, 0} - cam.pos; double z = dot(v, F); return vec2{dot(v, R) / z, -dot(v, U) / z}; };
    const vec2 o = seen(at0), x = seen(at0 + vec2{1, 0}) - o, y = seen(at0 + vec2{0, 1}) - o; const double det = x.x * y.y - y.x * x.y; if (det < 1e-9) return {}; const double k = std::sqrt(det) / det;
    return {lerp(1, y.y * k, on), lerp(0, -x.y * k, on), lerp(0, -y.x * k, on), lerp(1, x.x * k, on)};                      // the inverse of the stretch
  }
  /**
   * One frame of a walk. Every foot is planted on a fixed spot of the ground while the body moves over it, then swings to the next spot, so feet cannot slide.
   * The spots are 3D; the line from the lens through a spot tells where the foot goes on the drawing, whatever the direction of the walk. The card then moves up to the nearer foot.
   */
  void step(Acting::Frame& now, const mat4& parent, vec3 eye, vec3 p, vec3 X, vec3 Z) {
    const auto& q = now.walk; const double L = length(q.b - q.a); if (L < 0.05) return; const vec3 F = normalize(q.b - q.a), Fw = normalize(parent.dir(F)), side = normalize(cross(vec3{0, 1, 0}, F));
    const double leg = act.who->legs * s, reach = leg * 1.72, down = 0.56;                                                 // metres a full cycle (two steps), and the part of it a foot is on the ground
    Stride w; w.ahead = {dot(Fw, X), dot(Fw, Z)}; { double n = length(w.ahead); if (n > 1e-6) w.ahead = w.ahead * (1 / n); } w.phase = q.s / reach; w.power = q.k; w.strut = q.strut; const double apart = 0.045 + 0.035 * q.strut; double nearest = 1;
    for (int i = 0; i < 2; i++) {
      double u = w.phase + i * 0.5, n = std::floor(u), f = u - n; auto spot = [&](double m) { double d = (m - i * 0.5 + down / 2) * reach; return clamp(d, q.open ? -reach : 0.0, L); };
      double a = spot(n), b = spot(n + 1), fly = clamp((f - down) / (1 - down)), go = (b - a) / reach, d = lerp(a, b, ease(fly, "inOut")); Foot& o = w.foot[i];
      o.air = std::sin(PI * std::pow(fly, 0.85)) * clamp(go * 2); o.heel = 15 * smoothstep(down * 0.72, down, f) * (1 - smoothstep(0, 0.6, fly)) * clamp(go * 2); o.toe = o.heel / 15 * 0.9 - 0.8 * smoothstep(0.55, 1, fly) * clamp(go * 2);
      if (f < 0.08 && n > 0) o.toe -= 0.8 * (1 - f / 0.08);                                                                // lands on the heel
      vec3 g = parent.point(q.a + F * d + side * ((i ? 1 : -1) * apart * this->o.h) + vec3{0, o.air * 0.085 * leg / 0.63, 0}), ray = g - eye; double far = dot(p - eye, Z) / dot(ray, Z); vec3 h = eye + ray * far - p;
      o.at = {dot(h, X) / s, -h.y / s}; nearest = std::max(nearest, far); reachFor(o.at, 34);
    }
    Spine still = now.f.s; walkPose(*act.who, now.f.s, w); if (q.k < 1) now.f.s = mixNumbers(still, now.f.s, q.k);
    if (std::fabs(w.ahead.x) > 0.4 && q.k > 0.5) { (w.ahead.x > 0 ? now.f.farR : now.f.farL) = true; (w.ahead.x > 0 ? now.f.farLegR : now.f.farLegL) = true; }
    const mat4 world = mat4::compose(p, quat::axis({0, 1, 0}, std::atan2(Z.x, Z.z)), {1, 1, 1}); double k = 1 / nearest - 0.01 / std::max(0.5, length(p - eye));
    card->local = inverse(world) * mat4::translate(eye) * mat4::scale({k, k, k}) * mat4::translate(-eye) * world * flat;
  }
  /** A driver's legs lie on two upright planes along the car, over the seat and down to the pedals. Drawn once: they do not move. */
  double thighs = 0;                                                                                                       // metres they lie higher than in the coupe: a thick cushion must not swallow them
  void addLap(Node& node) {
    if (lap[0]) return; const double k = 1 / UNIT; const double h = thighs; const Pts side{{-0.02 * k, 0.03 * k}, {0.20 * k, (0.032 - h) * k}, {0.40 * k, (0.036 - h * 1.1) * k}, {0.52 * k, (0.085 - h) * k}, {0.62 * k, (0.19 - h * 0.5) * k}, {0.71 * k, 0.335 * k, 1}, {0.80 * k, 0.285 * k}};
    for (int i = 0; i < 2; i++) { const double x0 = -40, x1 = 320, y0 = -20 - std::ceil(thighs * 1.2 / UNIT), y1 = 150, d = 3; auto t = tex((int)((x1 - x0) * d), (int)((y1 - y0) * d), [&](Canvas& c) { c.scale(d, d); c.translate(-x0, -y0); drawLap(c, side, i == 0); }); Mat m = cardMat(); m->s.map = t;
      lap[i] = mesh(planeGeo((x1 - x0) * UNIT, (y1 - y0) * UNIT), m, {(x0 + x1) / 2 * UNIT, -(y0 + y1) / 2 * UNIT, i ? -0.10 : 0.09}); lap[i]->order = 3; lap[i]->cast = false; node.add(lap[i]); }
  }
  N lap[2]; bool hatOn = false; double pull = 0;                                                       // pull: metres the figure is brought toward the lens (its place in the picture stays)
  double inSeat = 0;
  /** Hit by a shockwave: his pose, his place and how he turns in the air come from the stunt, his face still from the keys. Returns the metres he is off the ground. */
  double blast(Acting::Frame& now, double t, vec3 right, double side) {
    const double u = t - stunt.tHit; if (stunt.how.empty() || u <= -SEES) return 0; Move m = stuntAt(stunt, *act.who, u); now.walk.on = now.walk.on && u > 1.2; const vec3 dir = normalize({stunt.dir.x, 0, stunt.dir.z}), home = now.at;
    if (m.mix > 0) { now.f.s = mixNumbers(now.f.s, side < 0 ? mirrored(m.s) : m.s, m.mix); now.spin = m.spin * side; now.squash = m.squash * m.mix; now.f.wind = std::max(now.f.wind, smoothstep(-0.02, 0.03, u) * (1 - smoothstep(0.5, 0.9, u))); now.f.flap = m.flap; }
    now.at = home + dir * m.along; double up = lerp(m.high + lowest(*act.who, now.f.s, m.hang > 0 ? 0 : now.spin) * s, (m.mid + middleOf(*act.who, now.f.s).y) * s, m.air) * m.mix;
    if (m.grabs) {                                                                                                        // beside the post as the picture shows it, so that hands, post and body are all clear
      vec3 q = stunt.post + right * (side * m.reach); q.y = home.y; now.at = mix(home, q, smoothstep(-0.05, 0.1, u)); now.hang = m.hang > 0; up = lerp(up, stunt.grip + 0.02 + neckOf(*act.who, now.f.s).y * s, m.hang);
      for (int i = 0; i < 2; i++) now.grip[i] = {stunt.post + vec3{0, stunt.grip + (i ? 0.055 : -0.055), 0}, smoothstep(-0.07, 0.03, u) * m.mix};
    }
    if (stunt.lookAfter) {                                                                                                // where did that go?
      const double k = ease(clamp((u - stunt.lookTime) / 0.13), "inOut"), v = u - stunt.lookTime - 0.13, over = v > 0 ? 0.12 * std::exp(-9 * v) * std::sin(18 * v) : 0; const vec3 d = *stunt.lookAfter - now.at; const double way = clamp(dot(normalize({d.x, 0, d.z}), right) * 1.3, -1, 1);
      now.f.gaze = now.f.gaze + (vec2{0.85 * way, -0.12} - now.f.gaze) * ease(clamp((u - stunt.lookTime + 0.067) / 0.09), "inOut"); now.f.s.yaw = lerp(now.f.s.yaw, 0.62 * way, k + over); now.f.s.tilt = lerp(now.f.s.tilt, 5 * way, k);      // eyes first, then the head
    }
    now.at.y += stunt.land * smoothstep(0.2, 0.6, u); now.walk.a = now.walk.a + (now.at - home); now.walk.b = now.walk.b + (now.at - home); return up;
  }
  /** Arms pulled straight between shoulder and hand. The head sinks between the shoulders, so the arm shows from a little lower. */
  static void stiffen(double a[LIMB][2], double k) { const double x0 = a[0][0] + (a[0][0] < a[LIMB - 1][0] ? 3 : -3), y0 = a[0][1] + 26, x1 = a[LIMB - 1][0], y1 = a[LIMB - 1][1]; for (int i = 0; i < LIMB; i++) { double u = i / double(LIMB - 1), bow = std::sin(PI * u) * 5; a[i][0] = lerp(a[i][0], lerp(x0, x1, u), k); a[i][1] = lerp(a[i][1], lerp(y0, y1, u) + bow, k); } }
  /** The index finger goes to a 3D point; the ball of the hand stays behind it, on the side of the shoulder. */
  void pressPoint(Acting::Frame& now, int i, const mat4& parent, vec3 eye, vec3 p, vec3 X, vec3 Z) {
    const auto& q = now.press[i]; if (q.on <= 0) return; auto* arm = i ? now.f.s.armR : now.f.s.armL; const vec3 g0 = parent.point(q.p), shoulder = p + X * (arm[0][0] * s) - vec3{0, arm[0][1] * s, 0}, back = normalize(shoulder - g0), g = g0 + back * (0.05 * (1 - now.push)), ray = g - eye; const double z = dot(ray, Z); if (std::fabs(z) < 1e-4) return; const double far = dot(p - eye, Z) / z; if (far <= 0) return;
    const vec3 h = eye + ray * far - p; const vec2 tip{dot(h, X) / s, -h.y / s}, S{arm[0][0], arm[0][1]}, d0 = S + vec2{0, 40} - tip, d = d0 * (1 / std::max(1.0, length(d0))); double& grow = i ? now.f.s.growR : now.f.s.growL; grow = lerp(grow, clamp(1.35 * far, 1.0, 2.6), q.on); const double ball = 12.4 * grow; const vec2 hand = tip + d * (ball * 1.95), was = Acting::handOf(now.f.s, !i), to = was + (hand - was) * q.on;
    reachArm(arm, to, i ? 1 : -1, q.on); (i ? now.f.fingerR : now.f.fingerL) = (tip - hand) * smoothstep(0.3, 0.8, q.on); (i ? now.f.holdR : now.f.holdL) = true; lifts.push_back({arm[0][0], tip.x, clamp((1 - 0.05 / std::max(0.2, length(ray))) / far, 0.2, 1.0)}); reachFor(to, ball + 8); reachFor(tip, 20);
  }

  void update(Node& node, double t, World& w) {
    if (wheelNode) for (int i = 0; i < 2; i++) act.wheel[i] = ring.c + wheelNode->rot * vec3{std::cos(rad(held[i])) * ring.r, std::sin(rad(held[i])) * ring.r, 0};   // the hands go round with the wheel
    if (!ready) prepare(node); if (fit.on) { s = lerp(fit.stand, fit.seat, smoothstep(fit.t0, fit.t1, t)); placeCard(); }
    auto now = act.at(t); inSeat = o.seated ? 1 : now.seat; if (o.seated || inSeat > 0.6) now.f.ceiling = std::max(ceiling, -roof / s); const bool lapOn = lap[0] && (o.seated || inSeat > 0.985); now.f.lap = lapOn; if (!o.seated && lap[0]) { lap[0]->visible = lap[1]->visible = lapOn; now.f.belt = false; } if (o.seated && now.f.slam > 0) now.at.x -= 0.05 * now.f.slam;   // the seat gives way
    double air = 0; if (stunt.tHit < 1e8) { if (stunt.how == "hat" || hatOn) now.f.hat = t < stunt.tHit + 0.045; const vec3 r = w.cam.rot * vec3{1, 0, 0}; air = blast(now, t, normalize({r.x, 0, r.z}), dot(stunt.dir, r) < 0 ? -1 : 1); now.at.y += air; }
    card->local = flat; vec3 was = node.pos; node.pos = now.at;
    const Camera& cam = w.cam; mat4 world = node.world; vec3 shift = world.dir(now.at - was); { vec3 p = world.position() + shift; world.m[12] = p.x; world.m[13] = p.y; world.m[14] = p.z; }
    // turn toward the camera, not all the way: a slight angle keeps the cut-out solid
    vec3 p = world.position(), to = cam.pos - p, ax = world.dir({1, 0, 0}); double parentYaw = std::atan2(-ax.z, ax.x), rest = o.base + parentYaw, d = std::remainder(std::atan2(to.x, to.z) - rest, 2 * PI), off = clamp(d * (1 - o.turn), -0.2, 0.2), heading = rest + d - off; pivot->rot = quat::axis({0, 1, 0}, heading - parentYaw);
    double midY = o.seated ? -box.y0 * s * 0.6 : lerp(1.35 * o.h, 0.45, inSeat), up = std::atan2(cam.pos.y - (p.y + midY), std::hypot(to.x, to.z)); now.f.wall = {clamp(std::tan(off) * 30, -9, 9), clamp(std::tan(up) * 14, -8, 8)};
    double dist = dot(p + vec3{0, midY, 0} - cam.pos, cam.forward()); card->visible = dist > 0.15; if (nearCard) nearCard->visible = card->visible; if (!card->visible) return;
    // hands on 3D things: where the line from the lens to the thing crosses the drawing plane
    mat4 parent = world * inverse(node.matrix()); vec3 X{std::cos(heading), 0, -std::sin(heading)}, Z{std::sin(heading), 0, std::cos(heading)};
    if (now.walk.on) step(now, parent, cam.pos, p, X, Z);
    if (ring.on && (now.f.shades > 0 || now.f.slam > 0) && std::fabs(dot(normalize(cam.pos - p), normalize(parent.dir(ring.q * vec3{1, 0, 0})))) < 0.45) { now.f.nearL = now.f.nearR = true; now.f.farL = now.f.farR = false; now.f.buckleBack = true; }   // from the front both arms are equal, whatever the pose says
    lifts.clear(); for (int i = 0; i < 2; i++) if (now.grip[i].on > 0) { vec3 g = parent.point(now.grip[i].p), ray = g - cam.pos; double q = dot(ray, Z); if (std::fabs(q) < 1e-4) continue; double far = dot(p - cam.pos, Z) / q; vec3 h = cam.pos + ray * far - p;
      const bool isFar = i ? now.f.farR : now.f.farL; (i ? now.f.holdR : now.f.holdL) = true; const auto* arm = i ? now.f.s.armR : now.f.s.armL;
      const double across = ring.on ? 1 - smoothstep(0.35, 0.65, std::fabs(dot(normalize(ray), normalize(parent.dir(ring.q * vec3{0, 0, 1}))))) : 0;   // 1: a steering wheel seen from the side, one hand near and one far. 0: seen from the front, two equal hands
      if (far > 0) (i ? now.f.s.growR : now.f.s.growL) = clamp(lerp(i ? now.f.s.growR : now.f.s.growL, lerp(1.5, isFar ? 1.62 : 2.65, across) * far, now.grip[i].on), 1.0, 3.35);     // the near hand is a big ball, a quarter of the head wide, the far one half of that: this difference is the depth of the shot. 3.35: never more than a quarter of the head
      const double ball = 13 * (i ? now.f.s.growR : now.f.s.growL); vec2 want{dot(h, X) / s, -h.y / s}; { vec2 in = vec2{arm[0][0], arm[0][1]} - want; want = want + in * (across * ball / std::max(1.0, length(in))); }   // the ball lies against the rim from the driver's side, it is not skewered by it
      if (far > 0) lifts.push_back({arm[isFar ? LIMB * 6 / 10 : 0][0], want.x, clamp(inFront(parent, cam.pos, p, X, Z, want, ball, far, length(ray)), 0.2, 1.0), now.f.shades > 0 || now.f.slam > 0 || now.f.inHand > 0 ? ball : 0});   // whole: seen from the front the arm is short, then the ball would be cut in two by the step from one strip to the next
      (i ? now.f.ballR : now.f.ballL) = roundBall(cam, p, X, want, now.grip[i].on);
      if (now.f.tremor > 0) want = want + vec2{std::sin(t * 61 + i * 2), std::sin(t * 77 + i)} * (now.f.tremor * 2.1);                                            // nerves show in the hands first
      want.y += now.f.squeeze * 1.5; reachFor(want, 1.25 * ball + 4); moveHand(now.f.s, !i, (want - Acting::handOf(now.f.s, !i)) * now.grip[i].on); }
    for (int i = 0; i < 2; i++) { pressPoint(now, i, parent, cam.pos, p, X, Z); if (now.f.slam > 0 && now.press[i].on < 0.5) stiffen(i ? now.f.s.armR : now.f.s.armL, 0.85 * clamp(now.f.slam)); }
    pull = o.seated && !now.f.buckleBack ? std::max(thighs > 0 ? 0.15 : 0.0, 0.24 * clamp(now.f.slam)) : 0; if (pull > 0) { const mat4 at0 = world * pivot->matrix(); const double k = clamp(1 - pull / std::max(0.6, length(p - cam.pos)), 0.5, 1.0); card->local = inverse(at0) * mat4::translate(cam.pos) * mat4::scale({k, k, k}) * mat4::translate(-cam.pos) * at0 * flat; }   // seen from the side he sits in front of the cheeks of a deep seat and its headrest, not half inside them
    { double px = s * 960 / std::tan(rad(cam.fov) / 2) / std::max(0.3, dist); now.f.bold = boldFor(px); now.f.close = closeFor(px); }
    carryShades(*act.who, now.f); if (now.f.inHand > 0) { reachFor(shadesAt(*act.who, now.f).p, 150); reachFor(Acting::handOf(now.f.s, false), 40); lifts.push_back({now.f.s.armR[0][0], Acting::handOf(now.f.s, false).x, lerp(1, clamp(1 - 0.42 / std::max(0.6, dist), 0.3, 1.0), smoothstep(0, 0.12, now.f.inHand)), 60.0}); }     // in front of the bolster of the seat
    if (now.spin != 0) { const vec2 m = now.hang ? (Acting::handOf(now.f.s, true) + Acting::handOf(now.f.s, false)) * 0.5 : middleOf(*act.who, now.f.s); const vec3 C{m.x * s, -m.y * s, 0}; card->local = mat4::translate(C) * mat4::rotate(quat::axis({0, 0, 1}, -rad(now.spin))) * mat4::translate(-C) * card->local.value(); }
    if (now.squash != 0) { const vec3 C{0, -air, 0}; card->local = mat4::translate(C) * mat4::scale({1 + now.squash * 0.7, 1 - now.squash, 1}) * mat4::translate(-C) * card->local.value(); }     // flattened against the pavement
    canvasFor(s * 960 / std::tan(rad(cam.fov) / 2) / std::max(0.3, dist));
    long step = (long)std::floor(t * o.fps + 1e-6); if (o.fps >= 30 || now.walk.on || step != last) {
      last = step; double ang = std::atan2(w.sunDir.y * 0.8, -(w.sunDir.x * std::cos(heading) - w.sunDir.z * std::sin(heading))) * 180 / PI; Light L = lightFrom(w.look.face, ang - now.spin);
      draw(map, now.f, L, nearCard ? Layer::Body : Layer::All); if (nearCard) draw(nearMap, now.f, L, Layer::Near);
    }
    color cast = w.look.interior || !o.receive ? color{1, 1, 1} : mix(hex(w.look.face.cast), color{1, 1, 1}, 0.4);   // figures stay near-white in every light
    mat->castCol = cast; for (auto& l : lap) if (l) l->mat->castCol = cast; if (nearCard) { nearMat->castCol = cast; liftArms(world * pivot->matrix(), cam.pos); } if (shadow) layShadow(w, heading, parentYaw, air, now.spin);
  }
};

Actor::Actor(const std::string& person, ActorOpt o) : node(group()), impl(std::make_unique<Impl>(person, o)) { node->name = person; node->dynamic = true; node->pos = o.at; node->add(impl->pivot); }
Actor::~Actor() = default;
Actor& Actor::blink(std::vector<double> at) { auto& b = impl->act.blinks; b.insert(b.end(), at.begin(), at.end()); return *this; }
Actor& Actor::key(Key k) { auto& l = impl->act.keys; l.insert(std::upper_bound(l.begin(), l.end(), k, [](const Key& a, const Key& b) { return a.t < b.t; }), std::move(k)); return *this; }
void Actor::live(World& w) { w.lateTick([this](double t, World& q) { update(t, q); }); }
void Actor::update(double t, World& w) { impl->update(*node, t, w); }

vec3 Actor::placeAt(double t) const { return impl->act.play(t).at; }
double Actor::headAbove() const { return -impl->headOf(impl->neutral()) * impl->s; }
void seatDriver(Actor& a, const Car& c) {
  auto& I = *a.impl; double k = (c.driverHead.y - c.hip.y) / a.headAbove(); if (k > 0.3 && k < 3) { I.s *= k; I.o.h *= k; } I.act.home = a.node->pos = c.hip; I.roof = c.height - 0.085 - c.hip.y;   // 8.5 cm: roof skin, lining and some air
  auto rim = [&](double deg) { return c.steeringAt + c.steeringRest * vec3{std::cos(rad(deg)) * c.steeringR, std::sin(rad(deg)) * c.steeringR, 0}; };
  I.ring = {true, c.steeringAt, c.steeringRest, c.steeringR}; I.thighs = c.height > 1.6 ? 0.075 : 0; I.addLap(*a.node);
  I.act.wheel[0] = rim(I.held[0]); I.act.wheel[1] = rim(I.held[1]); I.wheelNode = c.steering;   // hands at two and ten o'clock: high enough to show above the window sill. They go round with the wheel
}
void getIn(Actor& a, const Car& c, GetIn o) {
  auto& I = *a.impl; const double tall = 1.75 / (I.act.who->legs + I.act.who->body.h + 200); I.fit = {true, tall, 1, o.sit + o.dur * 0.18, o.sit + o.dur * 0.8}; I.act.rest = "stand"; I.s = UNIT; I.o.h = 1;
  seatDriver(a, c); I.fit.seat = I.s; I.s = tall; I.o.h = tall / UNIT; I.act.home = o.from;
  a.key({.t = std::min(0.0, o.start) - 1, .dur = 0, .face = o.face, .pose = "strut", .at = o.from}).key({.t = o.start, .dur = o.arrive - o.start, .at = o.beside, .walk = 1}); a.sitDown(o.sit, c.hip, o.dur);
}
/** Used by blown(): what happens to him from the blast on. */
void setStunt(Actor& a, const Stunt& q, bool hat) { a.impl->stunt = q; a.impl->hatOn = hat; }
std::shared_ptr<Actor> walker(World& w, const std::string& person, vec3 a, vec3 b, double speed, WalkOpt o) {
  auto p = w.keep(std::make_shared<Actor>(person, ActorOpt{.at = a, .turn = 1, .h = o.h})); w.add(p->node); const double T = length(b - a) / std::max(0.05, speed);
  p->key({.t = -1, .dur = 0, .face = o.face, .pose = o.pose}).key({.t = o.start > 0 || !o.underway ? std::max(o.start, 0.06) : o.start, .dur = T, .at = b, .walk = 1}).live(w); return p;
}
/** Middle of the head as drawPerson() draws it, counted from its origin, in figure units. For laying a figure over a picture. */
vec2 headPlace(const std::string& person, const Key& state, bool seated) {
  Acting a; a.who = &castOf(person); a.rest = seated ? "driveFront" : "stand"; Key k = state; k.t = 0; k.dur = 0; a.keys = {k}; const Spine s = a.play(2.05).f.s; const vec2 n = neckOf(*a.who, s), o = seated ? n : vec2{};
  const double r = rad(s.lean * 0.6), hx = s.hx, hy = -95 + s.hy; return {n.x + hx * std::cos(r) - hy * std::sin(r) + s.yaw * 6 - o.x, n.y + hx * std::sin(r) + hy * std::cos(r) - o.y};
}
void drawPerson(Canvas& c, const std::string& person, const Key& state, double x, double y, double scale, bool seated, const FaceLight& light, double lightAngle) {
  Acting a; a.who = &castOf(person); a.rest = seated ? "driveFront" : "stand"; Key k = state; k.t = 0; k.dur = 0; a.keys = {k}; Fig f = a.play(2.05).f; f.blink = 0; f.bold = boldFor(scale); f.close = closeFor(scale); carryShades(*a.who, f); if (f.face.sweat && !state.sweat) f.sweat = 0.42;
  vec2 o = seated ? neckOf(*a.who, f.s) : vec2{}; c.save(); c.translate(x, y); c.scale(scale, scale); c.translate(-o.x, -o.y); drawFigure(c, *a.who, f, lightFrom(light, lightAngle), Layer::All); c.restore();
}
std::vector<std::string> peopleNames() { return castNames(); }
std::vector<std::string> faceNames() { return faceList(); }
std::vector<std::string> poseNames() { return poseList(); }
}  // namespace rk
