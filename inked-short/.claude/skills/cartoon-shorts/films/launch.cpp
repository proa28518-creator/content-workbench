// The launch: six separate shots, joined by launch_timing.txt. Every shot has its own clock, starting at 0.
//   getin   he struts to his steel wedge of a truck, the door opens by itself, he drops in, the light bar wakes up
//   smirk   very pleased with himself
//   shades  the sunglasses go on, the smirk turns mean
//   panel   two touch buttons, then LAUNCH, held until the ring is full
//   launch  slammed into the seat: the mean smirk becomes pure terror
//   blast   from across the street: the truck shoots through, the shockwave sweeps the pavement clean
#include "kit/air.h"
#include "kit/blast.h"
#include "kit/city.h"
#include "kit/fx.h"
#include "kit/people.h"
#include "kit/truck.h"
using namespace rk;

namespace {
constexpr double KERB_LANE = -4.3, FAST_LANE = 0.25;   // z of the parked truck; z of the lane it shoots along
using W = std::shared_ptr<World>;
using Stops = std::vector<std::pair<double, double>>;

/** Smooth value through (time, value) stops: monotone cubic, no overshoot. */
double track(const Stops& k, double t) {
  if (t <= k.front().first) return k.front().second;
  if (t >= k.back().first) return k.back().second;
  size_t i = 0; while (t > k[i + 1].first) i++;
  auto slope = [&](size_t j) { return (k[j + 1].second - k[j].second) / (k[j + 1].first - k[j].first); };
  auto tangent = [&](size_t j) { if (j == 0 || j + 1 == k.size()) return 0.; double a = slope(j - 1), b = slope(j); return a * b <= 0 ? 0. : 2 * a * b / (a + b); };
  double h = k[i + 1].first - k[i].first, u = (t - k[i].first) / h, u2 = u * u, u3 = u2 * u;
  return (2 * u3 - 3 * u2 + 1) * k[i].second + (u3 - 2 * u2 + u) * h * tangent(i) + (-2 * u3 + 3 * u2) * k[i + 1].second + (u3 - u2) * h * tangent(i + 1);
}

/** The same sunny street for every shot. Built once: all worlds share the houses. */
W street(bool closeUp = false) {
  static N set = cityStreet();
  auto w = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75});
  Look& L = w->look; L.sky = {"#5f7fce", "#86a0dd", "#c3d3ec"}; L.clouds = 0.42; L.bank.reset(); L.face.cast = "#dcd6ea";
  breathe(*w, {.place = "city"});
  if (closeUp) { L.hazeFrom = 0; L.hazeThin = 0; L.hazeLen = 38; }   // a veil of light behind the head: the face stays the clearest thing
  w->add(set); return w;
}
/** Cars at the far kerb. */
void farKerb(World& w, unsigned seed = 11) {
  std::vector<Parked> list; rng r(seed); const char* paint[] = {"#c9ccd6", "#1f4fa8", "#8a1a26", "#16202e", "#2c8a86", "#b49c00", "#d8d4cc"}; const char* kind[] = {"sedan", "estate", "van", "sedan"};
  for (double x = -46; x < 60; x += 6.4) if (r() < 0.62) list.push_back({x + r() * 0.5, 0, 4.35, 0, paint[(int)(r() * 7)], kind[(int)(r() * 4)]});
  w.add(parked(list));
}
void shadowRound(World& w, vec3 at, double size) { w.nearShadow.at = at; w.nearShadow.size = size; w.farShadow.at = {at.x, 0, 0}; }

std::shared_ptr<Truck> parkedTruck(World& w, double x = 0) { auto c = truck({}); c->put(x, 0, KERB_LANE, 0); w.add(c->node); w.keep(c); return c; }
std::shared_ptr<Actor> driver(World& w, Truck& c) { auto leo = w.keep(std::make_shared<Actor>("leo", ActorOpt{.at = c.hip, .seated = true, .armsFront = 0.12})); c.sprung->add(leo->node); return leo; }

// ------------------------------------------------------------------ 1
W getin() {
  auto w = street(); farKerb(*w); auto c = parkedTruck(*w, -4.4);
  auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.armsFront = 0.12})); c->node->add(leo->node);
  constexpr double SIT = 1.2, IN = SIT + 0.6;
  getIn(*leo, *c, {.from = {-2.75, WALK_Y, -2.3}, .beside = {c->hip.x + 0.05, WALK_Y, -1.62}, .start = -0.35, .arrive = SIT - 0.08, .sit = SIT, .dur = 0.6});
  leo->key({.t = 0.2, .dur = 0.2, .gaze = vec2{0.5, 0}}).key({.t = IN + 0.32, .dur = 0.25, .gaze = vec2{0, 0}, .yaw = 0.25}); leo->live(*w);
  walker(*w, "ivy", {8, 0.15, 7.4}, {4, 0.15, 7.4}, 1.2); walker(*w, "gus", {-14, 0.15, 7.0}, {-9, 0.15, 7.0}, 1.2); walker(*w, "ivy", {-15, 0.15, -8.4}, {-19, 0.15, -8.4}, 1.1);
  auto glint = std::make_shared<Star>(4, false); w->add(glint->node);
  w->tick([=](double t, World&) {
    c->doorOpen(track({{0.3, 0}, {0.85, 1}, {IN - 0.1, 1}, {IN + 0.3, 0}}, t));
    c->lightbar(smoothstep(IN + 0.36, IN + 0.62, t));
    double u = t - SIT - 0.36, s = t - IN - 0.3;   // the springs take his weight; the door shuts with a small nudge
    c->pitch(0, (u > 0 ? -0.15 * std::exp(-7 * u) * std::sin(12 * u) : 0) + (s > 0 ? -0.03 * std::exp(-10 * s) * std::sin(26 * s) : 0));
  });
  w->lateTick([=](double t, World& q) { glint->show(smoothstep(0.05, 0.2, t) * (1 - smoothstep(0.5, 0.7, t)), c->node->matrix().point(c->sparkle), 0.5, q, 0.2 * t); });
  shadowRound(*w, {-4, 0.5, KERB_LANE - 1}, 13);
  w->camera = [](double t, Camera& cam) {   // creeps in on him, then slides round to the nose for the light bar
    double u = track({{-0.4, 0}, {1.7, 0.7}, {3.4, 1}}, t), k = track({{IN - 0.35, 0}, {IN + 0.4, 0.9}, {3.2, 1}}, t);
    cam.pos = mix(vec3{lerp(1.2, 0.5, u), lerp(0.66, 0.8, u), lerp(-6.95, -7.0, u)}, vec3{1.9, 0.9, -6.35}, k); cam.lookAt(mix(vec3{-4.0, lerp(0.95, 1.0, u), -5.05}, vec3{-3.4, 0.98, -4.55}, k), -0.02); cam.fov = 60;
  };
  return w;
}

// ------------------------------------------------------------------ 2 and 3: at the open window
/** The lens stands outside the driver's window; close = 0 .. 1 closer. */
constexpr double SHADES_ROUND = -0.6;
void windowCamera(World& w, const Truck& c, std::function<double(double)> close, double round = 0) {   // round: radians further to the back (-) or to the front (+) of the window
  vec3 head = c.node->matrix().point(c.driverHead);
  w.camera = [=](double t, Camera& cam) { double k = close(t); cam.pos = head + vec3{lerp(0.60, 0.42, k), lerp(0.13, 0.08, k), lerp(-0.98, -0.78, k)}; cam.pos = head + quat::axis({0, 1, 0}, -round) * (cam.pos - head); cam.lookAt(head + vec3{lerp(0.0, -0.05, k), lerp(-0.14, -0.13, k), 0.05}, 0.02); cam.fov = 68; };
  shadowRound(w, {head.x, 0.8, KERB_LANE}, 7);
}
W smirk() {
  auto w = street(true); farKerb(*w); auto c = parkedTruck(*w); auto leo = driver(*w, *c); c->lightbar(1);
  leo->key({.t = 0, .dur = 0, .face = "smug", .pose = "drive", .gaze = vec2{0.4, 0.1}, .yaw = 0.15, .tilt = 1});
  leo->key({.t = 0.12, .dur = 0.14, .ease = "back", .gaze = vec2{-0.35, 0}, .yaw = -0.3, .tilt = 5, .pop = 0.6});       // a look at himself in the mirror
  leo->key({.t = 0.5, .dur = 0.13, .pitch = 0.32}).key({.t = 0.66, .dur = 0.18, .ease = "back", .pitch = -0.1});           // "yes. that's me."
  leo->key({.t = 0.94, .dur = 0.16, .gaze = vec2{0.3, 0.05}, .yaw = 0.05, .pitch = 0, .tilt = -2}); leo->blink({0.08, 0.6});
  seatDriver(*leo, *c); leo->live(*w);
  windowCamera(*w, *c, [](double t) { return track({{-0.2, -0.35}, {1.9, 0}}, t); });
  return w;
}
W shades() {
  auto w = street(true); farKerb(*w); auto c = parkedTruck(*w); auto leo = driver(*w, *c); c->lightbar(1);
  leo->key({.t = 0, .dur = 0, .face = "smug", .pose = "drive", .gaze = vec2{0.3, 0.9}, .yaw = 0.05, .pitch = 0.12, .tilt = -2});
  leo->putOnShades(0.0, 0.76);
  leo->key({.t = 0.5, .dur = 0.12, .gaze = vec2{0.1, 0}, .pitch = 0}).key({.t = 0.78, .dur = 0.12, .ease = "back", .tilt = 3, .pop = 0.7}); leo->blink({0.5});
  leo->key({.t = 1.5, .dur = 0.2, .face = "mean"}).key({.t = 1.5, .dur = 0.6, .yaw = -0.1, .pitch = 0.2, .tilt = -5});     // the chin goes down: now it gets nasty
  seatDriver(*leo, *c); leo->live(*w);
  windowCamera(*w, *c, [](double t) { return track({{0, 0.2}, {1.4, 0.3}, {1.95, 0.85}, {3, 0.95}}, t); }, SHADES_ROUND);
  return w;
}

// ------------------------------------------------------------------ 4
W panel() {
  auto w = street(true); farKerb(*w); auto c = parkedTruck(*w); c->lightbar(1);
  constexpr double A = 0.5, B = 0.92, GO = 1.36, FULL = 0.68, SOON = 0.07;
  vec3 out = c->panelRot * vec3{0, 0, 1}, up = c->panelRot * vec3{0, 1, 0};
  pressArm(*w, c->sprung, {{A, c->button[0] - up * 0.008}, {B, c->button[1] - up * 0.008}, {GO, c->button[2] - up * 0.021, 9}}, {.elbow = c->panelAt + out * 0.5 - up * 0.34 + vec3{0, 0, -0.16}, .normal = out});
  w->tick([=](double t, World&) {
    t += SOON;   // the glass answers as the fingertip lands
    int now = t >= GO ? 2 : t >= B && t < B + 0.14 ? 1 : t >= A && t < A + 0.14 ? 0 : -1;
    c->panel(t, now, clamp((t - GO - 0.04) / FULL), (t >= A) + 2 * (t >= B));
  });
  mat4 m = c->node->matrix(); vec3 p = m.point(c->panelAt), o = m.dir(out), u = m.dir(up);
  w->camera = [=](double t, Camera& cam) { double k = track({{0, 0}, {GO, 0.25}, {GO + FULL, 1}}, t); cam.pos = p + o * lerp(0.47, 0.37, k) + u * 0.05 + vec3{0, 0, -0.05} + rumble(t, 0.05 * smoothstep(GO, GO + FULL, t)) * 0.3; cam.lookAt(p - u * lerp(0.035, 0.05, k), -0.03); cam.fov = 60; cam.near = 0.03; };
  shadowRound(*w, p, 5); return w;
}

// ------------------------------------------------------------------ 5
/** Metres driven t seconds after the launch: about 60 m/s after half a second. */
double driven(double t) { t = std::max(0., t); return 62 * (t - 0.32 * (1 - std::exp(-t / 0.32))); }
W launch() {
  auto w = street(true); farKerb(*w); auto c = truck({}); w->add(c->node); w->keep(c); auto leo = driver(*w, *c); c->showWindscreen(false); c->lightbar(1);
  constexpr double GO = 0.14, TERROR = 0.62;
  leo->key({.t = 0, .dur = 0, .face = "mean", .pose = "drive", .yaw = 0, .pitch = 0.08, .tilt = -3, .shades = 1});
  leo->key({.t = GO, .dur = 0.09, .pose = "slammed", .pitch = -0.1, .tilt = 0, .squeeze = 1, .wind = 1, .slam = 1});                             // the seat hits him
  leo->key({.t = GO + 0.24, .dur = 0.2, .shades = 1.25});                                                                    // the shades lose their grip...
  leo->key({.t = TERROR, .dur = 0.12, .ease = "back", .face = "terror", .shake = 2.2, .pop = 1}); leo->blink({1.35});              // ...and there is nobody cool behind them
  leo->key({.t = 0.95, .dur = 0.1, .gaze = vec2{-0.7, 0.5}, .yaw = -0.18, .tilt = -5}).key({.t = 1.16, .dur = 0.1, .gaze = vec2{0.6, -0.1}, .yaw = 0.2, .tilt = 5});   // the speedometer. the road.
  leo->key({.t = 1.38, .dur = 0.12, .ease = "back", .gaze = vec2{0, 0}, .yaw = 0, .tilt = 0, .shake = 3.4, .pop = 1.4});                                          // straight at us
  seatDriver(*leo, *c); leo->live(*w);
  auto lines = w->keep(std::make_shared<SpeedLines>()); c->node->add(lines->node);
  w->tick([=](double t, World& q) {
    double x = -30 + driven(t - GO); c->put(x, 0, FAST_LANE, 0); c->roll(x); c->spinBlur(smoothstep(GO, GO + 0.2, t));
    c->pitch(0.05 * smoothstep(GO, GO + 0.16, t)); lines->show(smoothstep(GO + 0.05, GO + 0.4, t), x); c->steer(0.02 * std::sin(41 * t) * smoothstep(GO, GO + 0.2, t));
    shadowRound(q, {x, 0.8, FAST_LANE}, 7);
  });
  w->camera = [=](double t, Camera& cam) {
    double k = smoothstep(GO, GO + 0.14, t), in = track({{TERROR - 0.05, 0}, {TERROR + 0.25, 0.45}, {1.3, 0.55}, {1.52, 1}, {2.6, 1.12}}, t); vec3 head = c->driverHead;
    vec3 p = head + vec3{lerp(lerp(0.95, 1.12, k), 0.74, in), lerp(0.06, 0.02, in), lerp(0.24, 0.16, in)} + rumble(t, k) * 0.6, l = head + vec3{0, lerp(-0.1, -0.12, in), -0.03} + rumble(t + 5, k) * 0.35;
    mat4 m = c->sprung->local ? c->node->matrix() * *c->sprung->local : c->node->matrix() * c->sprung->matrix();
    cam.pos = m.point(p); cam.lookAt(m.point(l), 0.03 * std::sin(23 * t) * k); cam.fov = lerp(66, 78, k);
  };
  return w;
}

// ------------------------------------------------------------------ 6
W blast() {
  auto w = street(); farKerb(*w, 5); auto c = truck({}); w->add(c->node); w->keep(c); auto leo = driver(*w, *c); c->lightbar(1);
  constexpr double PASS = 0.62, BOOM = PASS + 0.13, V = 19, X0 = 12.5, LANE = -2.1;                         // the moment it is right in front of the lens; metres a second
  auto x = [=](double t) { return X0 + V * (t - PASS); };
  leo->key({.t = 0, .dur = 0, .face = "terror", .pose = "drive", .wind = 1, .shades = 1.25, .slam = 1}); seatDriver(*leo, *c); leo->live(*w);
  auto wave = w->keep(std::make_shared<Shockwave>(ShockOpt{.at = {X0 + 0.6, 0.02, LANE}, .start = BOOM})); w->add(wave->node);
  vec3 lens{X0 + 0.1, 0.95, -10.7};   // the gap between the lawns: nothing in front of the lens
  struct Bystander { const char* who; const char* how; vec3 at, from; double power; bool hat; vec3 post, dir; };   // dir: which way he flies; left out = straight away from the blast
  const Bystander crowd[] = {
      {"gus", "roll", {X0 - 0.66, WALK_Y, -6.3}, {X0 - 1.95, WALK_Y, -6.3}, 0.24, true, {}, {-0.3, 0, -0.9}},
      {"ivy", "cling", {X0 + 0.98, WALK_Y, -6.3}, {X0 + 2.12, WALK_Y, -6.3}, 1.0, false, {X0 + 0.5, WALK_Y, -6.05}},
      {"max", "cartwheel", {X0 + 2.9, 0, 2.55}, {X0 + 1.8, 0, 2.55}, 1.0, false, {}, {1, 0, 0.05}}};
  std::vector<std::shared_ptr<Actor>> hit; for (auto& p : crowd) hit.push_back(blown(*w, p.who, p.at, wave->reaches(p.at), length(p.dir) > 0 ? normalize(p.dir) : wave->away(p.at), p.power, {.how = p.how, .walkFrom = p.from, .post = p.post, .hat = p.hat, .lookAfter = vec3{X0 + 30, 1, LANE}}));
  auto birds = pigeons({{X0 + 0.3, WALK_Y, -8.2}, {X0 - 0.2, WALK_Y, -8.5}, {X0 + 0.1, WALK_Y, -8.9}}); w->add(birds.node);
  auto stuff = w->keep(std::make_shared<Debris>(DebrisOpt{.at = {X0, 0, -4}, .half = {8, 7}, .fall = 2.1, .lens = lens - vec3{0, 0.75, 0}, .close = 2, .keepOff = [](double, double z) { return z < -8.6; }}, *wave)); w->add(stuff->node);
  auto dust = w->keep(std::make_shared<DustTrail>(DustOpt{.path = [=](double t) { return vec3{x(t) - 1.8, 0, LANE}; }, .from = 0, .to = PASS + 0.36, .blown = BOOM + 0.05})); w->add(dust->node);
  Kick kick{.at = wave->reaches(lens) - 0.03, .power = 0.16, .push = {0, 0.4, -1}}; double scare = PASS - 0.52;   // the pigeons hear it coming
  w->tick([=](double t, World&) { double d = x(t); c->put(d, 0, LANE, 0); c->roll(d); c->spinBlur(1); c->pitch(0.045, 0.02); birds.put(t, scare); });
  w->lateTick([=](double t, World& q) { wave->show(t, q); stuff->show(t, q); dust->show(t, q); });
  shadowRound(*w, {X0, 0.5, -3.5}, 18);
  w->camera = [=](double t, Camera& cam) { cam.pos = lens + kick(t); cam.lookAt(vec3{X0 + 0.1, 0.95, 0} + kick(t) * 0.4, kick.roll(t)); cam.fov = 76; };
  return w;
}
}  // namespace

RK_SCENE(launch) { return joinShots({{"getin", 3.0, getin}, {"smirk", 1.2, smirk}, {"shades", 2.3, shades}, {"panel", 2.2, panel}, {"launch", 1.9, launch}, {"blast", 2.9, blast}}); }
