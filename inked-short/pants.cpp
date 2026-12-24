// "The Exploding Trousers" (1931) - 34 shots, 60.56 s, vertical 1080x1920.
// Each shot builds its own world and clock; see pants_timing.txt for lengths.
#include "pants_props.hpp"
#include <cmath>

namespace {
using namespace rk;
using namespace pants;

// ---------------------------------------------------------------- helpers
double track(double t, const std::vector<std::pair<double, double>>& k) {
  if (t <= k.front().first) return k.front().second;
  for (size_t i = 1; i < k.size(); i++)
    if (t < k[i].first) return lerp(k[i - 1].second, k[i].second, smoothstep(k[i - 1].first, k[i].first, t));
  return k.back().second;
}
double flashAt(double t, double f) {
  static const double left[] = {1, 0.62, 0.34, 0.15, 0.05};
  int n = (int)std::floor((t - f) * 30 + 1e-6);
  return t < f || n > 4 ? 0 : left[n];
}
double kickAt(double t, double at, double rate = 5.2) { return t < at ? 0.0 : std::exp(-(t - at) * rate); }

/** A clump of little emissive flame blobs: pure function of (t, level). */
struct Flames {
  std::vector<N> f; std::vector<double> ph, hr, hh; std::vector<vec3> off; vec3 at{};
  void init(World& w, vec3 at_, int n = 9, double scale = 1.0) {
    at = at_;
    Mat core = surf("#fff09a", {.rough = 1.0, .emit = 3.8});
    Mat mid = surf("#ffab24", {.rough = 1.0, .emit = 3.3});
    Mat outer = surf("#f26a14", {.rough = 1.0, .emit = 3.0});
    Geo g = sphereGeo(1.0, 10, 7);
    for (int i = 0; i < n; i++) {
      Mat m = i < 2 ? core : (i < 6 ? mid : outer);
      auto node = mesh(g, m); w.add(node); f.push_back(node);
      double a = i * 2.399 + 0.4, rr = (i < 2 ? 0.03 : (i < 6 ? 0.085 : 0.125)) * scale;
      off.push_back({std::cos(a) * rr, 0, std::sin(a) * rr * 0.8});
      hh.push_back((i < 2 ? 0.070 : (i < 6 ? 0.115 : 0.165)) * scale);
      hr.push_back((i < 2 ? 0.038 : (i < 6 ? 0.062 : 0.088)) * scale);
      ph.push_back(i * 1.37);
    }
  }
  void show(double t, double k) const {
    for (size_t i = 0; i < f.size(); i++) {
      bool on = k > 0.02; f[i]->visible = on;
      if (!on) { f[i]->scl = {0.001, 0.001, 0.001}; continue; }
      double w = 0.78 + 0.22 * std::sin(t * (11.0 + i * 1.3) + ph[i]);
      double s = clamp(k, 0.0, 2.2) * w;
      f[i]->scl = {hr[i] * s, hh[i] * s, hr[i] * s};
      f[i]->pos = at + off[i] * (0.8 + 0.25 * std::sin(t * 5.0 + ph[i])) + vec3{0, hh[i] * s * 0.85 + 0.025 * std::sin(t * 9.0 + ph[i] * 2.0), 0};
    }
  }
};

// ================================================================ 1 houseBoom (1.85)
std::shared_ptr<World> houseBoom() {
  auto w = parlour();
  auto gus = addActor(*w, "gus", {0.05, 0, 0.05}, PI + 0.2, 0.5);
  auto tr = trousersNode(0.66, 0.96, false, false, 0.0);
  tr->pos = {0.72, 1.03, -0.47}; tr->rot = euler(-0.08, -0.15, 0.06); w->add(tr);
  const double hit = 0.52;
  gus->key({.t = 0, .dur = 0, .face = "happy", .pose = "relaxed", .yaw = 0.45})
     .key({.t = hit, .dur = 0.05, .face = "shock", .pop = 1.0})
     .key({.t = hit + 0.05, .dur = 0.14, .ease = "back", .pose = "armsUp", .yaw = 0.2, .lean = -6, .talk = "shout"})
     .key({.t = hit + 0.85, .dur = 0.2, .face = "panic", .yaw = 0.35, .tilt = 4, .talk = "off"});
  gus->blink({0.22, 1.45}); gus->live(*w);
  Fireball fb; fb.init(*w, {0.72, 1.05, -0.45}, 3);
  Flames fl; fl.init(*w, {0.72, 0.82, -0.45}, 9, 1.25);
  Droplets plume; plume.init(*w, 16, {0.60, 0.94, -0.58}, {0.84, 1.16, -0.32}, 0.9, 0.10, "#6a625c", 0.5, true, 31, true);
  w->tick([=](double t, World& q) {
    tr->visible = t < hit;
    fb.show(t, hit);
    fl.show(t, t < hit ? 0.0 : 1.0 - 0.45 * clamp((t - hit) / 1.3));
    plume.show(t);
    for (auto& n : plume.nodes) n->visible = t > hit;
    double f = flashAt(t, hit);
    q.flash = 0.8 * f;
    q.lamps.clear();
    q.lamps.push_back({{0.72, 1.15, -0.4}, hex("#ffb050"), 2.0 + 6.0 * f, 9});
    q.lamps.push_back({{-0.3, 2.2, 0.5}, hex("#ffc47a"), 1.4, 8});
  });
  w->camera = [=](double t, Camera& c) {
    double k = kickAt(t, hit, 5.5);
    c.pos = vec3{0.15, 1.42, 3.25} + vec3(std::sin(t * 61) * 0.075 * k, std::sin(t * 83 + 0.6) * 0.06 * k, 0.04 * k * std::sin(t * 47));
    c.lookAt(vec3{0.15, 1.32, -0.6} + vec3(std::sin(t * 53) * 0.05 * k, std::sin(t * 47 + 1.0) * 0.04 * k, 0), 0.035 * k * std::sin(t * 44));
    c.fov = 60 - 2.0 * smoothstep(0, 1.8, t);
  };
  return w;
}

// ================================================================ 2 windowToss (2.10)
std::shared_ptr<World> windowToss() {
  auto w = parlour();
  auto max = addActor(*w, "max", {0.25, 0, -1.15}, PI - 0.65, 0.5);
  auto tr = trousersNode(0.62, 0.90, false, false, 0.0); w->add(tr);
  max->key({.t = 0, .dur = 0, .face = "deadpan", .pose = "relaxed", .yaw = 0.35})
     .key({.t = 0.12, .dur = 0.18, .pose = "wave", .yaw = 0.45})
     .key({.t = 0.55, .dur = 0.12, .face = "deadpan", .pose = "shrug", .yaw = 0.05, .tilt = 4})
     .key({.t = 0.95, .dur = 0.18, .pose = "relaxed", .yaw = 0.25, .tilt = -3})
     .key({.t = 1.5, .dur = 0.2, .face = "smug", .yaw = 0.1});
  max->blink({0.4, 1.1}); max->live(*w);
  vec3 a{0.62, 1.38, -1.45}, b{1.66, 1.78, -2.78};
  w->lateTick([=](double t, World& q) {
    (void)q;
    double u = clamp((t - 0.55) / 0.62);
    tr->visible = t > 0.05 && u < 1.0;
    tr->pos = mix(a, b, u) + vec3(0.18 * std::sin(PI * u), 0.26 * std::sin(PI * u), 0);
    tr->rot = euler(0.25 + 1.6 * u, 0.35 + 0.9 * u, 0.2 + 1.2 * u);
  });
  w->tick([=](double t, World& q) {
    (void)t;
    q.lamps.clear();
    q.lamps.push_back({{-0.4, 2.2, 0.6}, hex("#ffc47a"), 1.4, 8});
    q.lamps.push_back({{1.65, 1.75, -1.9}, hex("#dce8ff"), 1.2, 6});
  });
  w->camera = cameraPath({
    {.t = 0, .p = {0.05, 1.50, 3.20}, .look = vec3{0.45, 1.45, -1.0}, .fov = 58, .creep = 0.22},
    {.t = 1.0, .p = {0.5, 1.6, 2.6}, .look = vec3{1.2, 1.7, -2.3}, .fov = 52, .move = 1.0, .ease = "soft"}
  });
  return w;
}

// ================================================================ 3 secondPair (1.50)
std::shared_ptr<World> secondPair() {
  auto w = parlour();
  auto gus = addActor(*w, "gus", {-0.40, 0, -0.55}, PI + 0.15, 0.55);
  auto max = addActor(*w, "max", {0.30, 0, -0.85}, PI - 0.15, 0.45);
  w->add(box({0.06, 0.06, 0.12}, {-1.45, 1.98, -2.43}, surf("#5c3f28")));
  auto tr = trousersNode(0.60, 0.90, false, false, 0.0); tr->pos = {-1.45, 1.50, -2.39}; tr->rot = euler(0, 0.06, -0.03); w->add(tr);
  const double hit = 0.95;
  gus->key({.t = 0, .dur = 0, .face = "suspicious", .pose = "pockets", .yaw = -0.55, .tilt = 3})
     .key({.t = 0.45, .dur = 0.16, .face = "suspicious", .pose = "relaxed", .yaw = -0.65})
     .key({.t = hit, .dur = 0.05, .face = "shock", .pop = 0.8})
     .key({.t = hit + 0.06, .dur = 0.14, .ease = "back", .face = "surprised", .pose = "relaxed", .yaw = -0.7, .lean = -5, .handL = vec2{-112, -8}});
  gus->blink({0.3, 1.25}); gus->live(*w);
  max->key({.t = 0, .dur = 0, .face = "deadpan", .pose = "hipsHands", .yaw = -0.4})
     .key({.t = hit + 0.05, .dur = 0.08, .face = "shock", .pop = 0.7})
     .key({.t = hit + 0.14, .dur = 0.16, .face = "surprised", .pose = "point", .yaw = -0.4});
  max->blink({0.5, 1.3}); max->live(*w);
  Fireball fb; fb.init(*w, {-1.45, 1.40, -2.35}, 5);
  Flames fl; fl.init(*w, {-1.45, 1.02, -2.38}, 9, 1.1);
  Droplets smoke; smoke.init(*w, 14, {-1.60, 1.35, -2.47}, {-1.30, 1.75, -2.30}, 0.7, 0.085, "#5c5652", 0.45, true, 37, true);
  w->tick([=](double t, World& q) {
    fb.show(t, hit);
    fl.show(t, t < hit ? 0.0 : 1.0 - 0.35 * clamp((t - hit) / 1.0));
    smoke.show(t); for (auto& n : smoke.nodes) n->visible = t > 0.12;
    double f = flashAt(t, hit);
    q.flash = 0.45 * f;
    q.lamps.clear();
    q.lamps.push_back({{-0.5, 2.2, 0.5}, hex("#ffc47a"), 1.4, 8});
    q.lamps.push_back({{-1.45, 1.55, -2.1}, hex("#ffb050"), 1.5 + 4.0 * f, 6});
  });
  w->camera = cameraPath({{.t = 0, .p = {-0.05, 1.48, 3.05}, .look = vec3{-0.05, 1.45, -1.1}, .fov = 55, .creep = 0.16}});
  return w;
}

// ================================================================ 4 fieldIgnite (2.80)
std::shared_ptr<World> fieldIgnite() {
  auto w = field("golden", 1.0);
  auto gus = addActor(*w, "gus", {-0.88, 0, 0.22}, PI + 0.12, 0.45);
  auto max = addActor(*w, "max", {0.85, 0, 0.12}, PI - 0.1, 0.45);
  const double hMax = 1.15, hGus = 1.75;
  max->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed", .yaw = -0.3})
     .key({.t = 0.75, .dur = 0.16, .face = "suspicious", .yaw = 0.2, .tilt = 4})
     .key({.t = hMax, .dur = 0.05, .face = "shock", .pop = 1.0})
     .key({.t = hMax + 0.05, .dur = 0.13, .ease = "back", .face = "panic", .pose = "armsUp", .lean = -7, .talk = "shout"})
     .key({.t = 2.2, .dur = 0.18, .face = "terror", .yaw = 0.25, .tilt = -6});
  max->blink({0.4, 1.9}); max->live(*w);
  gus->key({.t = 0, .dur = 0, .face = "happy", .pose = "relaxed", .yaw = 0.3})
     .key({.t = 0.5, .dur = 0.16, .face = "content", .yaw = -0.35})
     .key({.t = hMax + 0.1, .dur = 0.1, .face = "surprised", .pop = 0.6})
     .key({.t = hGus, .dur = 0.05, .face = "shock", .pop = 1.0})
     .key({.t = hGus + 0.05, .dur = 0.13, .ease = "back", .face = "panic", .pose = "armsUp", .lean = 6, .talk = "shout"});
  gus->blink({0.6, 2.0}); gus->live(*w);
  Fireball fbM, fbG; fbM.init(*w, {0.85, 0.62, 0.18}, 11); fbG.init(*w, {-0.88, 0.62, 0.28}, 13);
  Flames flM, flG; flM.init(*w, {0.85, 0.28, 0.18}, 9, 1.15); flG.init(*w, {-0.88, 0.28, 0.28}, 9, 1.15);
  w->tick([=](double t, World& q) {
    fbM.show(t, hMax); fbG.show(t, hGus);
    flM.show(t, t < hMax ? 0 : 1.0 - 0.3 * clamp((t - hMax) / 1.6));
    flG.show(t, t < hGus ? 0 : 1.0 - 0.3 * clamp((t - hGus) / 1.0));
    q.flash = std::max(flashAt(t, hMax), flashAt(t, hGus)) * 0.5;
  });
  w->camera = [=](double t, Camera& c) {
    double u = smoothstep(0.0, 2.8, t);
    vec3 p = mix(vec3{0.25, 1.42, 4.9}, vec3{0.10, 1.28, 3.55}, u);
    vec3 lk = mix(vec3{0.0, 1.15, 0.15}, vec3{0.0, 1.02, 0.15}, u);
    double k = std::max(flashAt(t, hMax), flashAt(t, hGus)) + 0.6 * (kickAt(t, hMax) + kickAt(t, hGus));
    c.pos = p + vec3(std::sin(t * 67) * 0.05 * k, std::sin(t * 81) * 0.04 * k, 0);
    c.lookAt(lk, 0.02 * k * std::sin(t * 49)); c.fov = 52 - 3 * u;
  };
  return w;
}

// ================================================================ 5 pattingFire (2.10)
std::shared_ptr<World> pattingFire() {
  auto w = field("day", 0.85);
  auto gus = addActor(*w, "gus", {0.05, 0, 0.25}, PI + 0.08, 0.5);
  gus->key({.t = 0, .dur = 0, .face = "panic", .pose = "relaxed", .yaw = 0.25, .shake = 2.2, .talk = "shout"})
     .key({.t = 0.18, .dur = 0.08, .lean = -5, .handL = vec2{-40, 70}, .handR = vec2{20, 112}, .pop = 0.7})
     .key({.t = 0.36, .dur = 0.08, .tilt = 4, .lean = 5, .handL = vec2{-22, 116}, .handR = vec2{42, 70}})
     .key({.t = 0.54, .dur = 0.08, .yaw = -0.25, .lean = -6, .handL = vec2{-44, 74}, .handR = vec2{18, 118}, .pop = 0.7})
     .key({.t = 0.74, .dur = 0.08, .tilt = -5, .lean = 5, .handL = vec2{-20, 120}, .handR = vec2{46, 76}})
     .key({.t = 0.94, .dur = 0.08, .yaw = 0.3, .lean = -6, .handL = vec2{-38, 64}, .handR = vec2{16, 114}, .pop = 0.8})
     .key({.t = 1.16, .dur = 0.08, .tilt = 5, .lean = 6, .handL = vec2{-24, 118}, .handR = vec2{40, 68}})
     .key({.t = 1.36, .dur = 0.1, .yaw = -0.3, .lean = -5, .handL = vec2{-44, 70}, .handR = vec2{12, 116}, .pop = 0.7})
     .key({.t = 1.60, .dur = 0.12, .face = "terror", .pose = "armsUp", .tilt = 3, .lean = 0})
     .key({.t = 1.86, .dur = 0.16, .yaw = 0.2, .pop = 0.8});
  gus->blink({0.8, 1.48}); gus->live(*w);
  Flames f1, f2; f1.init(*w, {0.05, 0.16, 0.52}, 9, 0.95); f2.init(*w, {0.05, 0.16, -0.02}, 9, 1.1);
  Droplets smoke; smoke.init(*w, 16, {-0.22, 0.55, 0.05}, {0.32, 1.25, 0.55}, 0.5, 0.085, "#5c5854", 0.45, true, 43, true);
  w->tick([=](double t, World& q) {
    (void)q;
    double k = 0.9 + 0.2 * std::sin(t * 17.0) + 0.1 * std::sin(t * 29.0);
    f1.show(t, k); f2.show(t, k);
    smoke.show(t);
  });
  w->camera = [=](double t, Camera& c) {
    c.pos = vec3{0.45, 1.18 + 0.02 * std::sin(t * 9), 3.05} + vec3(std::sin(t * 61) * 0.02, std::sin(t * 73) * 0.015, 0);
    c.lookAt(vec3{0.05, 0.92, 0.25}, 0.012 * std::sin(t * 41));
    c.fov = 52 - 2.0 * smoothstep(0, 2.1, t);
  };
  return w;
}

// ================================================================ 6 lineSmoke (2.90)
std::shared_ptr<World> lineSmoke() {
  auto w = yard();
  auto ivy = addActor(*w, "ivy", {0.55, 0, -0.2}, PI + 0.35, 0.5);
  auto tr = trousersNode(0.68, 1.00, false, false, 0.0); tr->pos = {-0.25, 1.62, -0.82}; w->add(tr);
  // clothespins holding the trousers on the line
  for (double dx : {-0.26, 0.26}) w->add(box({0.025, 0.09, 0.035}, {-0.25 + dx, 2.10, -0.82}, surf("#8a6844")));
  ivy->key({.t = 0, .dur = 0, .face = "content", .pose = "handOnHip", .yaw = -0.4})
     .key({.t = 1.15, .dur = 0.2, .face = "suspicious", .pose = "handOnHip", .yaw = -0.5, .tilt = 4})
     .key({.t = 1.75, .dur = 0.14, .face = "surprised", .pop = 0.5})
     .key({.t = 2.12, .dur = 0.05, .face = "shock", .pop = 0.8})
     .key({.t = 2.17, .dur = 0.16, .ease = "back", .face = "panic", .yaw = -0.6, .lean = -4, .handL = vec2{-116, -10}, .talk = "worried"});
  ivy->blink({0.5, 1.55}); ivy->live(*w);
  Droplets smoke; smoke.init(*w, 18, {-0.42, 1.05, -0.94}, {-0.06, 1.55, -0.72}, 0.55, 0.075, "#57524e", 0.5, true, 41, true);
  Flames fl; fl.init(*w, {-0.10, 1.12, -0.76}, 9, 0.85);
  w->lateTick([=](double t, World& q) {
    (void)q;
    tr->rot = euler(0.04 * std::sin(1.4 * t + 0.5), 0.03 * std::sin(0.9 * t), 0.045 * std::sin(1.6 * t + 0.3));
    smoke.show(t); for (size_t i = 0; i < smoke.nodes.size(); i++) smoke.nodes[i]->visible = t > 0.35 + 0.035 * i;
    fl.show(t, t < 2.08 ? 0.0 : clamp((t - 2.08) / 0.35) * 0.95);
  });
  w->camera = cameraPath({
    {.t = 0, .p = {0.45, 1.48, 3.15}, .look = vec3{0.15, 1.45, -0.1}, .fov = 54},
    {.t = 2.35, .p = {-0.08, 1.42, 2.05}, .look = vec3{-0.22, 1.55, -0.82}, .fov = 46, .move = 2.35, .ease = "soft"}
  });
  return w;
}

// ================================================================ 7 houseWhy (1.45)
std::shared_ptr<World> houseWhy() {
  auto w = yard();
  auto ivy = addActor(*w, "ivy", {-0.45, 0, 0.35}, PI - 0.35, 0.45);
  auto gus = addActor(*w, "gus", {0.62, 0, 0.25}, PI + 0.35, 0.45);
  auto tr = trousersNode(0.62, 0.92, false, true, 0.0); tr->pos = {0.10, 1.58, -0.86}; tr->rot = euler(0, 0.08, 0.05); w->add(tr);
  ivy->key({.t = 0, .dur = 0, .face = "suspicious", .pose = "handOnHip", .yaw = 0.3, .tilt = 3})
     .key({.t = 0.5, .dur = 0.16, .face = "suspicious", .pose = "think", .yaw = 0.35, .tilt = 6})
     .key({.t = 1.0, .dur = 0.16, .face = "stern", .pose = "handOnHip", .yaw = 0.25, .tilt = -4});
  ivy->blink({0.32, 1.2}); ivy->live(*w);
  gus->key({.t = 0, .dur = 0, .face = "deadpan", .pose = "pockets", .yaw = -0.35})
     .key({.t = 0.42, .dur = 0.16, .face = "suspicious", .pose = "shrug", .yaw = -0.3, .tilt = 5})
     .key({.t = 0.92, .dur = 0.16, .face = "suspicious", .pose = "relaxed", .yaw = -0.4, .tilt = -4});
  gus->blink({0.6, 1.25}); gus->live(*w);
  w->camera = cameraPath({{.t = 0, .p = {0.08, 1.46, 3.55}, .look = vec3{0.05, 1.32, 0.2}, .fov = 56, .creep = 0.14}});
  return w;
}

// ================================================================ 8 sunCurse (2.60)
std::shared_ptr<World> sunCurse() {
  auto w = field("golden", 0.9);
  auto gus = addActor(*w, "gus", {-0.62, 0, 0.18}, PI + 0.15, 0.4);
  auto max = addActor(*w, "max", {0.55, 0, 0.10}, PI - 0.15, 0.4);
  gus->key({.t = 0, .dur = 0, .face = "suspicious", .pose = "relaxed", .gaze = vec2{0.1, -0.8}, .yaw = 0.2, .tilt = 4, .handL = vec2{-46, -58}})
     .key({.t = 1.15, .dur = 0.2, .face = "nervous", .pose = "hipsHands", .gaze = vec2{0.2, -0.3}, .yaw = 0.3, .tilt = -3})
     .key({.t = 1.9, .dur = 0.18, .face = "nervous", .pose = "pockets", .gaze = vec2{0, -0.5}, .yaw = -0.1});
  gus->blink({0.6, 1.85}); gus->live(*w);
  max->key({.t = 0, .dur = 0, .face = "deadpan", .pose = "relaxed", .gaze = vec2{-0.1, -0.8}, .yaw = -0.2, .tilt = -4, .handR = vec2{48, -56}})
     .key({.t = 1.05, .dur = 0.2, .face = "suspicious", .pose = "hipsHands", .gaze = vec2{-0.2, -0.4}, .yaw = -0.3, .tilt = 3})
     .key({.t = 1.85, .dur = 0.18, .face = "nervous", .pose = "shrug", .gaze = vec2{0, -0.4}, .yaw = 0.1});
  max->blink({0.45, 1.7}); max->live(*w);
  w->camera = [=](double t, Camera& c) {
    double u = smoothstep(0.9, 2.5, t);
    c.pos = mix(vec3{0.0, 1.32, 4.4}, vec3{0.05, 1.15, 4.7}, u);
    c.lookAt(mix(vec3{0.0, 1.18, 0.2}, vec3{1.15, 3.0, -7.5}, u), 0.015 * u);
    c.fov = 54 - 6 * u;
  };
  return w;
}

// ================================================================ 9 innocentFlower (2.25)
std::shared_ptr<World> innocentFlower() {
  auto w = field("golden", 0.9);
  auto hero = flowerNode({0.02, 0, 1.18}, 1.5); w->add(hero);
  auto f2 = flowerNode({-0.42, 0, 1.32}, 0.95); w->add(f2);
  auto f3 = flowerNode({0.46, 0, 1.46}, 1.05); w->add(f3);
  Droplets motes; motes.init(*w, 16, {-1.4, 0.7, 0.70}, {1.4, 1.8, 2.0}, 0.16, 0.018, "#fff0b0", 0.7, true, 51);
  w->lateTick([=](double t, World& q) {
    (void)q;
    hero->rot = euler(0.05 * std::sin(1.2 * t + 0.3), 0, 0.06 * std::sin(1.5 * t));
    f2->rot = euler(0.04 * std::sin(1.1 * t + 1.0), 0, 0.05 * std::sin(1.3 * t + 0.4));
    f3->rot = euler(0.04 * std::sin(1.3 * t + 2.0), 0, 0.05 * std::sin(1.2 * t + 1.1));
    motes.show(t);
  });
  w->camera = cameraPath({{.t = 0, .p = {0.38, 0.52, 2.42}, .look = vec3{0.02, 0.72, 1.18}, .fov = 40, .creep = 0.16}});
  return w;
}

// ================================================================ 10 cowSick (2.65)
std::shared_ptr<World> cowSick() {
  auto w = dairy();
  vec3 hc{-1.42, 1.32, -1.42};
  Mat sw = surf("#ffe37a", {.rough = 0.9, .emit = 0.6});
  std::vector<N> stars;
  for (int i = 0; i < 3; i++) { auto s = mesh(sphereGeo(0.02, 6, 4), sw, hc); w->add(s); stars.push_back(s); }
  w->lateTick([=](double t, World& q) {
    (void)q;
    for (int i = 0; i < 3; i++) {
      double a = t * 3.2 + i * 2.094, k = 0.8 + 0.35 * std::sin(a * 2.0);
      stars[i]->pos = hc + vec3(std::cos(a) * 0.22, 0.04 * std::sin(a * 2.0), std::sin(a) * 0.12);
      stars[i]->scl = {k, k, 0.8};
    }
  });
  w->camera = cameraPath({{.t = 0, .p = {-0.35, 1.08, 1.35}, .look = vec3{-1.15, 0.92, -1.55}, .fov = 46, .creep = 0.2}});
  return w;
}

// ================================================================ 11 fieldFull (1.30)
std::shared_ptr<World> fieldFull() {
  auto w = field("golden", 1.7);
  w->camera = [](double t, Camera& c) {
    double u = t / 1.3;
    c.pos = {lerp(-1.3, 1.2, u), 0.86 + 0.025 * std::sin(t * 5), lerp(3.5, 3.9, u)};
    c.lookAt({lerp(0.3, -0.5, u), 0.78, -3.0});
    c.fov = 55;
  };
  return w;
}

// ================================================================ 12 farmersCrazy (1.45)
std::shared_ptr<World> farmersCrazy() {
  auto w = field("golden", 1.25);
  auto gus = addActor(*w, "gus", {-0.78, 0, 0.20}, PI + 0.2, 0.45);
  auto max = addActor(*w, "max", {0.78, 0, 0.15}, PI - 0.2, 0.45);
  gus->key({.t = 0, .dur = 0, .face = "panic", .pose = "armsUp", .yaw = 0.2, .shake = 3.0, .talk = "shout"})
     .key({.t = 0.30, .dur = 0.1, .ease = "back", .pose = "wave", .yaw = -0.3, .tilt = 5, .pop = 0.9})
     .key({.t = 0.60, .dur = 0.1, .ease = "back", .pose = "armsUp", .yaw = 0.3, .tilt = -5, .pop = 0.9})
     .key({.t = 0.88, .dur = 0.1, .ease = "back", .pose = "hipsHands", .yaw = -0.2, .tilt = 4, .pop = 0.6})
     .key({.t = 1.12, .dur = 0.1, .ease = "back", .pose = "armsUp", .yaw = 0.25, .pop = 0.9});
  gus->blink({0.45, 1.0}); gus->live(*w);
  max->key({.t = 0, .dur = 0, .face = "panic", .pose = "wave", .yaw = -0.2, .shake = 3.0, .talk = "shout"})
     .key({.t = 0.24, .dur = 0.1, .ease = "back", .pose = "armsUp", .yaw = 0.3, .tilt = 5, .pop = 0.9})
     .key({.t = 0.52, .dur = 0.1, .ease = "back", .pose = "hipsHands", .yaw = -0.3, .tilt = -5, .pop = 0.6})
     .key({.t = 0.80, .dur = 0.1, .ease = "back", .pose = "armsUp", .yaw = 0.2, .tilt = 4, .pop = 0.9})
     .key({.t = 1.08, .dur = 0.1, .ease = "back", .pose = "shrug", .yaw = -0.25, .tilt = -4, .pop = 0.7});
  max->blink({0.5, 1.05}); max->live(*w);
  w->camera = [](double t, Camera& c) {
    c.pos = {0.05 + 0.04 * std::sin(t * 53), 1.38 + 0.03 * std::sin(t * 71), 4.0};
    c.lookAt({0.03 * std::sin(t * 47), 1.18, 0.2}, 0.025 * std::sin(t * 39));
    c.fov = 55 - 2.0 * smoothstep(0, 1.45, t);
  };
  return w;
}

// ================================================================ 13 milkChurns (1.65)
std::shared_ptr<World> milkChurns() {
  auto w = dairy();
  auto ivy = addActor(*w, "ivy", {0.62, 0, -0.95}, PI + 0.22, 0.4);
  ivy->key({.t = 0, .dur = 0, .face = "sad", .pose = "relaxed", .yaw = 0.35, .tilt = 4})
     .key({.t = 0.7, .dur = 0.18, .face = "nervous", .pose = "slump", .yaw = 0.42, .tilt = -4})
     .key({.t = 1.2, .dur = 0.16, .face = "sad", .pose = "relaxed", .yaw = 0.3, .tilt = 2});
  ivy->blink({0.4, 1.15}); ivy->live(*w);
  w->camera = cameraPath({{.t = 0, .p = {0.98, 1.04, 1.65}, .look = vec3{1.02, 0.82, -2.0}, .fov = 52, .creep = 0.16}});
  return w;
}

// ================================================================ 14 govOffice (2.05)
std::shared_ptr<World> govOffice() {
  auto w = office(false);
  auto leo = addActor(*w, "leo", {0.05, 0, -2.15}, PI, 0.3);
  auto gus = addActor(*w, "gus", {-1.05, 0, -0.45}, PI - 0.55, 0.35);
  auto max = addActor(*w, "max", {1.00, 0, -0.30}, PI + 0.55, 0.35);
  leo->key({.t = 0, .dur = 0, .face = "smug", .pose = "relaxed", .yaw = -0.1, .tilt = 4, .talk = "calm"})
     .key({.t = 0.32, .dur = 0.16, .face = "grin", .pose = "shrug", .yaw = 0.08, .tilt = 0})
     .key({.t = 0.95, .dur = 0.18, .face = "happy", .pose = "relaxed", .yaw = -0.1, .tilt = -4})
     .key({.t = 1.6, .dur = 0.2, .face = "smug", .pose = "shrug", .yaw = 0.12, .tilt = 3, .talk = "off"});
  leo->blink({0.55, 1.45}); leo->live(*w);
  gus->key({.t = 0, .dur = 0, .face = "suspicious", .pose = "relaxed", .yaw = 0.25, .tilt = 4})
     .key({.t = 0.8, .dur = 0.2, .face = "suspicious", .yaw = 0.35})
     .key({.t = 1.5, .dur = 0.2, .face = "suspicious", .pose = "think", .tilt = -3});
  gus->blink({0.5, 1.3}); gus->live(*w);
  max->key({.t = 0, .dur = 0, .face = "suspicious", .pose = "hipsHands", .yaw = -0.2, .tilt = 3})
     .key({.t = 1.05, .dur = 0.2, .face = "deadpan", .pose = "pockets", .yaw = -0.3})
     .key({.t = 1.65, .dur = 0.18, .face = "suspicious", .tilt = -4});
  max->blink({0.65, 1.4}); max->live(*w);
  w->camera = cameraPath({
    {.t = 0, .p = {-0.05, 1.60, 3.70}, .look = vec3{-0.2, 1.95, -1.6}, .fov = 56},
    {.t = 2.05, .p = {-0.03, 1.55, 3.20}, .look = vec3{-0.2, 2.0, -1.8}, .fov = 53, .move = 2.05, .ease = "soft"}
  });
  return w;
}

// ================================================================ 15 solutionBottle (0.95)
std::shared_ptr<World> solutionBottle() {
  auto w = office(false);
  auto leo = addActor(*w, "leo", {-0.18, 0, -2.0}, PI + 0.2, 0.35);
  auto b = bottleNode(0.44); b->pos = {0.50, 1.115, -1.12}; b->rot = euler(0, -0.25, 0); w->add(b);
  leo->key({.t = 0, .dur = 0, .face = "smug", .pose = "relaxed", .yaw = 0.35})
     .key({.t = 0.16, .dur = 0.14, .ease = "back", .face = "grin", .pose = "point", .yaw = 0.45, .tilt = 3, .talk = "calm"})
     .key({.t = 0.62, .dur = 0.16, .face = "smug", .yaw = 0.38, .talk = "off"});
  leo->blink({0.5}); leo->live(*w);
  w->camera = cameraPath({{.t = 0, .p = {0.34, 1.36, 0.45}, .look = vec3{0.26, 1.26, -1.3}, .fov = 42, .creep = 0.2}});
  return w;
}

// ================================================================ 16 sprayerField (1.05)
std::shared_ptr<World> sprayerField() {
  auto w = field("day", 0.8);
  auto tank = sprayerTankNode(); tank->pos = {-0.05, 0, 0.38}; w->add(tank);
  auto leo = addActor(*w, "leo", {-0.60, 0, 0.30}, PI - 0.45, 0.35);
  leo->key({.t = 0, .dur = 0, .face = "smug", .pose = "relaxed", .yaw = 0.35, .lean = 4, .handL = vec2{-30, 68}, .handR = vec2{150, 160}})
     .key({.t = 0.5, .dur = 0.16, .face = "grin", .yaw = 0.45, .lean = 7})
     .key({.t = 0.82, .dur = 0.16, .face = "happy", .yaw = 0.3, .lean = 3});
  leo->blink({0.3, 0.8}); leo->live(*w);
  Droplets mist; mist.init(*w, 70, {0.42, 0.16, 0.15}, {1.72, 1.12, 0.85}, 1.6, 0.030, "#d8ecff", 0.72, false, 61);
  w->lateTick([=](double t, World& q) { (void)q; mist.show(t); });
  w->camera = cameraPath({{.t = 0, .p = {0.15, 1.18, 3.55}, .look = vec3{0.22, 0.95, 0.2}, .fov = 52, .creep = 0.16}});
  return w;
}

// ================================================================ 17 flowerVanish (1.15)
std::shared_ptr<World> flowerVanish() {
  auto w = field("day", 0.85);
  auto hero = flowerNode({0.02, 0, 1.18}, 1.5); w->add(hero);
  Droplets motes; motes.init(*w, 12, {-1.2, 0.7, 0.6}, {1.2, 1.7, 1.6}, 0.14, 0.016, "#fff0b0", 0.6, true, 52);
  Droplets mist; mist.init(*w, 46, {-0.52, 0.12, 0.72}, {0.58, 1.46, 1.64}, 1.5, 0.024, "#cfe6ff", 0.8, false, 63);
  Geo pg = sphereGeo(0.032, 8, 6);
  Mat pm = surf("#f6c21c", {.rough = 0.7, .emit = 0.3});
  std::vector<N> pet; std::vector<vec3> p0;
  for (int i = 0; i < 10; i++) {
    auto n = mesh(pg, pm); w->add(n); pet.push_back(n);
    double a = i * 2.4;
    p0.push_back({0.02 + std::cos(a) * (0.05 + 0.03 * (i % 3)), 0.62 + 0.12 * (i % 4) * 0.3, 1.18 + std::sin(a) * 0.05});
  }
  w->lateTick([=](double t, World& q) {
    (void)q;
    double k = clamp((t - 0.42) / 0.55), dt = t - 0.42;
    double s = 1.5 * (1.0 - k);
    hero->scl = {s, s, s};
    hero->rot = euler(0.05 * std::sin(1.2 * t), 0.2 * k, 0.25 * k);
    motes.show(t); mist.show(t);
    for (size_t i = 0; i < pet.size(); i++) {
      double u = clamp(dt / 0.65 - 0.02 * i);
      pet[i]->visible = t > 0.42 && u < 1.0;
      pet[i]->pos = p0[i] + vec3(0.10 * std::sin(i + dt * 3.0), -0.42 * u * (0.8 + 0.2 * (i % 3)) + 0.10 * u, 0);
      pet[i]->rot = euler(dt * 3.0 + i, dt * 2.0 + i * 0.7, dt * 2.5);
      double ps = 1.0 - 0.5 * u; pet[i]->scl = {ps, ps * 0.5, ps};
    }
  });
  w->camera = cameraPath({{.t = 0, .p = {0.32, 0.54, 2.30}, .look = vec3{0.0, 0.70, 1.18}, .fov = 42, .creep = 0.15}});
  return w;
}

// ================================================================ 18/19 spraying, morning to night
std::shared_ptr<World> sprayShot(const std::string& mode, double dur) {
  auto w = field(mode, 1.0);
  auto tank = sprayerTankNode(); tank->pos = {0.55, 0, 0.30}; w->add(tank);
  auto leo = addActor(*w, "leo", {0.02, 0, 0.25}, PI - 0.5, 0.35);
  bool day = mode == "day";
  leo->key({.t = 0, .dur = 0, .face = day ? "smug" : "tired", .pose = "relaxed", .yaw = 0.4, .lean = 5, .sweat = day ? 0.0 : 0.6, .handL = vec2{-30, 68}, .handR = vec2{150, 160}})
     .key({.t = dur * 0.45, .dur = 0.18, .face = day ? "grin" : "tired", .yaw = 0.55, .lean = 8})
     .key({.t = dur * 0.8, .dur = 0.18, .face = day ? "happy" : "tired", .yaw = 0.35, .lean = 4});
  leo->blink({dur * 0.3, dur * 0.75}); leo->live(*w);
  Droplets mist; mist.init(*w, 60, {0.98, 0.16, 0.05}, {2.40, 1.12, 0.80}, 1.4, 0.018, day ? "#cfdff0" : "#f0d9b0", 0.45, false, day ? 71 : 73);
  w->lateTick([=](double t, World& q) { (void)q; mist.show(t); });
  w->camera = [=](double t, Camera& c) {
    double u = t / dur;
    c.pos = {lerp(0.15, 0.50, u), 1.22, lerp(3.7, 3.5, u)};
    c.lookAt({lerp(0.25, 0.55, u), 0.95, 0.25}, 0);
    c.fov = 53;
  };
  return w;
}
std::shared_ptr<World> sprayDay() { return sprayShot("day", 1.25); }
std::shared_ptr<World> sprayDusk() { return sprayShot("dusk", 1.30); }

// ================================================================ 20 mistCrops (2.05)
std::shared_ptr<World> mistCrops() {
  auto w = field("day", 1.45);
  auto tank = sprayerTankNode(); tank->pos = {2.05, 0, -1.25}; w->add(tank);
  auto leo = addActor(*w, "leo", {1.62, 0, -1.30}, PI - 0.55, 0.35);
  leo->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed", .yaw = 0.4, .lean = 5, .handL = vec2{-30, 68}, .handR = vec2{150, 160}});
  leo->live(*w);
  Droplets mist; mist.init(*w, 90, {-2.2, 0.14, -1.4}, {2.2, 2.0, 1.9}, 1.5, 0.030, "#d6eaff", 0.62, false, 81);
  w->lateTick([=](double t, World& q) { (void)q; mist.show(t); });
  w->camera = cameraPath({
    {.t = 0, .p = {1.35, 0.72, 3.35}, .look = vec3{-0.15, 0.62, 0.0}, .fov = 50},
    {.t = 2.05, .p = {0.45, 1.02, 2.55}, .look = vec3{-0.2, 0.62, -0.5}, .fov = 52, .move = 2.05, .ease = "soft"}
  });
  return w;
}

// ================================================================ 21 mistTrousers (1.20)
std::shared_ptr<World> mistTrousers() {
  auto w = yard();
  auto tr = trousersNode(0.70, 1.04, false, false, 0.0); tr->pos = {-0.10, 1.62, -0.82}; w->add(tr);
  for (double dx : {-0.27, 0.27}) w->add(box({0.035, 0.12, 0.045}, {-0.10 + dx, 2.14, -0.82}, surf("#8a6844")));
  Droplets mist; mist.init(*w, 56, {-0.62, 0.55, -1.05}, {0.42, 2.32, -0.55}, 1.3, 0.028, "#d8ecff", 0.72, false, 91);
  w->lateTick([=](double t, World& q) {
    (void)q;
    tr->rot = euler(0.02 * std::sin(1.5 * t), 0.0, 0.035 * std::sin(1.7 * t + 0.3));
    mist.show(t);
  });
  w->camera = cameraPath({{.t = 0, .p = {0.52, 1.55, 1.95}, .look = vec3{-0.05, 1.56, -0.82}, .fov = 46, .creep = 0.16}});
  return w;
}

// ================================================================ 22 evaporate (1.80)
std::shared_ptr<World> evaporate() {
  auto w = yard();
  auto tr = trousersNode(0.72, 1.08, false, false, 0.0); tr->pos = {-0.10, 1.62, -0.84}; w->add(tr);
  Droplets steam; steam.init(*w, 24, {-0.46, 1.25, -0.95}, {0.26, 1.95, -0.75}, 0.45, 0.045, "#d9e2ec", 0.28, true, 93, true);
  Droplets glint; glint.init(*w, 26, {-0.42, 1.22, -0.92}, {0.22, 1.95, -0.80}, 1.1, 0.016, "#ffffff", 0.9, false, 95);
  w->lateTick([=](double t, World& q) {
    (void)q;
    tr->rot = euler(0.012 * std::sin(1.3 * t), 0, 0.02 * std::sin(1.5 * t + 0.3));
    steam.show(t); glint.show(t);
  });
  w->tick([=](double t, World& q) { (void)t; q.lamps.clear(); q.lamps.push_back({{0.4, 2.6, 1.2}, hex("#fff2d8"), 1.8, 6}); });
  w->camera = cameraPath({{.t = 0, .p = {0.26, 1.58, 0.55}, .look = vec3{-0.09, 1.62, -0.84}, .fov = 36, .creep = 0.2}});
  return w;
}

// ================================================================ 23 clothMacro (2.85)
std::shared_ptr<World> clothMacro() {
  auto w = std::make_shared<World>("golden");
  w->sun({0.45, 0.6, 0.35});
  breathe(*w, {.place = "room"});
  Look& L = w->look; L.expo = 1.04; L.bloom = 0.45; L.vig = 0.14;
  Tex weave = tex(512, 512, [](Canvas& c) {
    c.fillStyle("#66778e"); c.fillRect(0, 0, 512, 512);
    c.lineWidth(5); c.lineCap("butt");
    for (int i = -512; i < 1024; i += 16) {
      c.strokeStyle(i % 32 == 0 ? "#8496ac" : "#7a8ca4"); c.beginPath(); c.moveTo(i, 0); c.lineTo(i - 512, 512); c.stroke();
      c.strokeStyle(i % 32 == 0 ? "#586981" : "#596a82"); c.beginPath(); c.moveTo(i, 0); c.lineTo(i + 512, 512); c.stroke();
    }
    for (int y = 0; y < 512; y += 64) { c.strokeStyle("#3d4c62"); c.lineWidth(9); c.beginPath(); c.moveTo(0, y); c.lineTo(512, y + 6); c.stroke(); }
    for (int x = 0; x < 512; x += 128) { c.strokeStyle("#42526a"); c.lineWidth(7); c.beginPath(); c.moveTo(x, 0); c.lineTo(x + 4, 512); c.stroke(); }
    for (int i = 0; i < 5; i++) {
      auto g = c.createLinearGradient(i * 104, 0, i * 104 + 78, 512);
      g.addColorStop(0, "rgba(10,16,28,0)"); g.addColorStop(0.5, "rgba(10,16,28,0.28)"); g.addColorStop(1, "rgba(10,16,28,0)");
      c.fillStyle(Paint(g)); c.fillRect(i * 104, 0, 80, 512);
    }
  });
  Mat cloth = surf("#ffffff", {.rough = 1.0, .map = weave});
  auto clothNode = plane(4.2, 2.8, cloth, {0.0, 1.6, -0.3});
  clothNode->rot = euler(0, 0, -0.12);
  w->add(clothNode);
  Mat sparkM = surf("#fff2a0", {.rough = 0.5, .emit = 4.0, .emitCol = "#ffe27a"});
  Geo sg = sphereGeo(0.012, 6, 4);
  std::vector<N> sp; std::vector<double> sph;
  rng r(77);
  for (int i = 0; i < 46; i++) {
    double x = -0.50 + 1.00 * r(), y = 1.14 + 0.92 * r(), ph = r();
    auto s = mesh(sg, sparkM, {x, y, -0.24}); w->add(s);
    sp.push_back(s); sph.push_back(ph);
  }
  Droplets motes; motes.init(*w, 14, {-1.0, 0.9, 0.0}, {1.0, 2.2, 0.8}, 0.16, 0.014, "#fff0c0", 0.6, true, 97);
  w->lateTick([=](double t, World& q) {
    (void)q;
    for (size_t i = 0; i < sp.size(); i++) {
      double born = sph[i] * 1.9;
      double tw = 0.5 + 0.5 * std::sin(t * (5.0 + (int)(sph[i] * 7)) + sph[i] * 30.0);
      double k = clamp((t - born) / 0.25) * (0.45 + 0.75 * tw);
      sp[i]->visible = t > born && k > 0.05;
      sp[i]->scl = {k, k, k};
    }
    motes.show(t);
  });
  w->camera = cameraPath({
    {.t = 0, .p = {-0.72, 1.50, 1.05}, .look = vec3{-0.20, 1.58, -0.28}, .fov = 39},
    {.t = 2.85, .p = {0.68, 1.60, 1.00}, .look = vec3{0.22, 1.60, -0.28}, .fov = 42, .move = 2.85, .ease = "soft"}
  });
  return w;
}

// ================================================================ 24 oxygenStove (1.75)
std::shared_ptr<World> oxygenStove() {
  auto w = parlour();
  Flames fl; fl.init(*w, {-2.45, 0.30, -1.12}, 9, 0.9);
  Tex o2 = tex(128, 64, [](Canvas& c) {
    c.clear();
    c.fillStyle("#dff2ff"); c.beginPath(); c.arc(32, 32, 26, 0, 2 * PI); c.fill();
    c.strokeStyle("#2c78c8"); c.lineWidth(5); c.stroke();
    c.fillStyle("#123d74"); c.textAlign("center"); c.textBaseline("middle"); c.font("Anton-Regular", 44); c.fillText("O2", 32, 34);
  });
  std::vector<N> bub;
  for (int i = 0; i < 6; i++) {
    auto g = group();
    g->add(mesh(sphereGeo(0.075, 12, 8), surf("#cfe8ff", {.rough = 0.2, .env = 0.2, .opacity = 0.34, .blend = Blend::Alpha, .depthWrite = false, .unlit = true})));
    g->add(decal(o2, 0.13, 0.065, {0, 0, 0.076}));
    w->add(g); bub.push_back(g);
  }
  w->tick([=](double t, World& q) {
    fl.show(t, clamp(0.5 + t * 0.55, 0, 1.5));
    q.lamps.clear();
    q.lamps.push_back({{-2.45, 0.55, -1.0}, hex("#ff9a3a"), 5.0 + t * 2.6 + 1.8 * std::sin(t * 17.0), 7.5});
    q.lamps.push_back({{-1.4, 2.1, 0.6}, hex("#ffc47a"), 1.0, 7});
    q.flash = 0.05 + 0.04 * std::max(0.0, std::sin(t * 19.0));
  });
  w->lateTick([=](double t, World& q) {
    (void)q;
    for (int i = 0; i < 6; i++) {
      double u = std::fmod(t * 0.55 + i * 0.17, 1.0);
      bub[i]->pos = {-2.42 + 0.10 * i + 0.10 * std::sin(t * 3.0 + i * 1.7) + 0.35 * u, 0.48 + 1.15 * u, -1.08 + 0.06 * std::sin(t * 2.4 + i)};
      double s = clamp(u / 0.12) * (1.0 - clamp((u - 0.82) / 0.18));
      bub[i]->scl = {s, s, s};
      bub[i]->visible = s > 0.03;
    }
  });
  w->camera = cameraPath({{.t = 0, .p = {-1.42, 0.98, 1.15}, .look = vec3{-2.42, 0.57, -1.58}, .fov = 46, .creep = 0.16}});
  return w;
}

// ================================================================ 25 sulphurTrousers (2.80)
std::shared_ptr<World> sulphurTrousers() {
  auto w = yard();
  auto tr = trousersNode(0.74, 1.10, false, false, 0.12, true); tr->pos = {-0.10, 1.62, -0.82}; w->add(tr);
  for (double dx : {-0.28, 0.28}) w->add(box({0.035, 0.12, 0.045}, {-0.10 + dx, 2.14, -0.82}, surf("#8a6844")));
  Mat emberM = surf("#ffd24a", {.rough = 0.5, .emit = 4.0});
  std::vector<N> trail;
  for (int i = 0; i < 8; i++) { auto n = mesh(sphereGeo(0.022, 8, 6), emberM, {0, 0, 0}); w->add(n); trail.push_back(n); }
  Droplets sparks; sparks.init(*w, 14, {-0.42, 1.0, -0.94}, {-0.02, 1.5, -0.74}, 0.45, 0.020, "#ffcf4a", 0.95, true, 99);
  w->lateTick([=](double t, World& q) {
    (void)q;
    tr->rot = euler(0.03 * std::sin(1.3 * t + 0.2), 0, 0.05 * std::sin(1.5 * t));
    double u = clamp((t - 0.25) / 2.1);
    vec3 a{0.95, 0.42, 0.25}, b{-0.34, 1.18, -0.74};
    for (int i = 0; i < 8; i++) {
      double ui = clamp(u - i * 0.014);
      vec3 p = mix(a, b, ui) + vec3(0.07 * std::sin(ui * 17.0 + i * 0.9), 0.10 * std::sin(ui * 12.0 + i * 0.6), 0.02 * std::cos(ui * 13.0 + i));
      trail[i]->pos = p;
      double s = (ui <= 0.0 || ui >= 0.985) ? 0.0 : (1.0 - 0.09 * i) * std::sin(PI * ui) * 1.1;
      trail[i]->visible = s > 0.05; trail[i]->scl = {s, s, s};
    }
    sparks.show(t);
    for (size_t i = 0; i < sparks.nodes.size(); i++) sparks.nodes[i]->visible = t > 2.05 + 0.03 * i;
  });
  w->camera = cameraPath({{.t = 0, .p = {0.36, 1.52, 2.15}, .look = vec3{-0.08, 1.55, -0.82}, .fov = 44, .creep = 0.18}});
  return w;
}

// ================================================================ 26 heatKnock (2.20)
std::shared_ptr<World> heatKnock() {
  auto w = parlour();
  // trousers hanging on a chair in front of the stove (not a framed picture)
  auto tr = trousersNode(0.62, 0.94, false, false, 0.0); tr->pos = {-1.05, 1.40, -1.95}; tr->rot = euler(0, 0.08, 0.05); w->add(tr);
  auto gus = walker(*w, "gus", {0.55, 0, -1.10}, {-2.15, 0, -1.05}, 1.8, WalkOpt{.start = 0.05, .face = "tired", .pose = "relaxed"});
  gus->blink({0.4, 1.7});
  const double bump = 1.08;
  gus->key({.t = bump, .dur = 0.1, .face = "surprised", .pop = 0.5});
  Flames fl; fl.init(*w, {-2.45, 0.30, -1.12}, 9, 0.8);
  Droplets heat; heat.init(*w, 10, {-2.62, 0.85, -1.55}, {-2.28, 1.15, -1.35}, 0.5, 0.07, "#ffcf9a", 0.35, true, 101, true);
  Droplets embers; embers.init(*w, 14, {-1.20, 1.05, -2.0}, {-0.95, 1.45, -1.95}, 0.55, 0.018, "#ffd24a", 0.95, true, 103);
  w->lateTick([=](double t, World& q) {
    (void)q;
    fl.show(t, 0.8 + 0.15 * std::sin(t * 15.0));
    heat.show(t);
    embers.show(t); for (auto& n : embers.nodes) n->visible = t > bump;
    double dt = t - bump;
    double sw = dt > 0 ? -0.28 * std::sin(dt * 11.0) * std::exp(-dt * 2.0) : 0.0;
    tr->rot = euler(0, 0.05, 0.04 * std::sin(t * 2.0) + sw);
  });
  w->tick([=](double t, World& q) {
    q.lamps.clear();
    q.lamps.push_back({{-2.3, 0.7, -1.1}, hex("#ff9a3a"), 3.2 + 0.7 * std::sin(t * 15.0), 7});
    q.lamps.push_back({{-1.4, 2.1, 0.8}, hex("#ffc47a"), 1.2, 8});
  });
  w->camera = [=](double t, Camera& c) {
    double k = t > bump ? std::exp(-(t - bump) * 7.0) : 0.0;
    c.pos = vec3{0.35, 1.36, 2.95} + vec3(std::sin(t * 61) * 0.025 * k, std::sin(t * 73) * 0.03 * k, 0);
    c.lookAt(vec3{-1.02, 1.28, -1.45}, 0.02 * k * std::sin(t * 43));
    c.fov = 51 - 2 * smoothstep(0, 2.2, t);
  };
  return w;
}

// ================================================================ 27 boom (0.90)
std::shared_ptr<World> boom() {
  auto w = parlour();
  auto tr = trousersNode(0.62, 0.94, false, false, 0.0); tr->pos = {-1.05, 1.40, -1.95}; w->add(tr);
  blown(*w, "gus", {-0.62, 0, -1.05}, 0.16, {0.95, 0, -0.3}, 1.25, BlownOpt{.how = "cartwheel", .face = "content", .pose = "relaxed"});
  Fireball fb; fb.init(*w, {-1.05, 1.40, -1.9}, 21);
  Fireball fb2; fb2.init(*w, {-1.02, 1.0, -1.9}, 23);
  const double hit = 0.16;
  w->tick([=](double t, World& q) {
    tr->visible = t < hit;
    fb.show(t, hit); fb2.show(t, hit + 0.02);
    double f = flashAt(t, hit);
    q.flash = std::min(1.0, 1.25 * f);
    q.lamps.clear();
    q.lamps.push_back({{-1.0, 1.3, -1.8}, hex("#ffd9a0"), 9.0 * f + 1.5, 14});
  });
  w->camera = [=](double t, Camera& c) {
    double k = kickAt(t, hit, 4.0);
    // follow gus as he is blown to the right
    double gx = lerp(-0.62, 0.6, clamp(t / 0.9, 0.0, 1.0));
    c.pos = vec3{gx + 0.3, 1.42, 3.35} + vec3(std::sin(t * 67) * 0.11 * k, std::sin(t * 89 + 0.4) * 0.09 * k, 0.05 * k * std::sin(t * 51));
    c.lookAt(vec3{gx, 1.0, -1.5} + vec3(std::sin(t * 59) * 0.07 * k, std::sin(t * 47 + 1) * 0.06 * k, 0), 0.055 * k * std::sin(t * 41));
    c.fov = 53 + 5 * k;
  };
  return w;
}

// ================================================================ 28 runNoPants (1.55)
std::shared_ptr<World> runNoPants() {
  auto w = yard();
  auto gusW = walker(*w, "gus", {-2.75, 0, 0.95}, {2.65, 0, 0.95}, 4.2, WalkOpt{.start = 0.02, .face = "panic", .pose = "armsUp"});
  gusW->key({.t = 0, .dur = 0, .shake = 3.0, .talk = "shout"})
       .key({.t = 0.8, .dur = 0.2, .shake = 0, .talk = "off"});
  // his exploded trousers, flat on the ground and still smoking
  auto old = trousersNode(0.62, 0.92, true, true, 0.0); old->pos = {-2.05, 0.05, 1.35}; old->rot = euler(-PI / 2 + 0.06, 0.35, 0); w->add(old);
  Flames fl; fl.init(*w, {-2.05, 0.05, 1.35}, 9, 0.75);
  Droplets smoke; smoke.init(*w, 12, {-2.25, 0.04, 1.18}, {-1.85, 0.08, 1.52}, 0.7, 0.08, "#5c5854", 0.42, true, 109, true);
  Mat dustM = surf("#d6c49a", {.rough = 1.0, .opacity = 0.38, .blend = Blend::Alpha, .depthWrite = false, .unlit = true});
  Mat puffM = surf("#efe2c4", {.rough = 1.0, .opacity = 0.86, .blend = Blend::Alpha, .depthWrite = false, .unlit = true});
  Geo sph = sphereGeo(1.0, 12, 8);
  std::vector<N> dust, puff;
  for (int i = 0; i < 9; i++) { auto n = mesh(sph, dustM); w->add(n); dust.push_back(n); }
  for (int i = 0; i < 4; i++) { auto n = mesh(sph, puffM); w->add(n); puff.push_back(n); }
  w->lateTick([=](double t, World& q) {
    (void)q;
    double u = clamp((t - 0.02) / 1.5), gx = lerp(-2.75, 2.65, u);
    fl.show(t, 0.9 + 0.2 * std::sin(t * 19));
    smoke.show(t);
    for (int i = 0; i < 9; i++) {
      double px = -2.45 + i * 0.62, dx = gx - px;
      bool on = dx > 0 && dx < 1.7; dust[i]->visible = on;
      if (on) { double s = 0.20 + 0.34 * dx; dust[i]->pos = {px + dx * 0.18, 0.26 + 0.18 * dx, 0.88 + 0.20 * dx}; dust[i]->scl = {s * 1.15, s * 0.85, s * 0.8}; }
    }
    for (int i = 0; i < 4; i++) {
      double ph = t * 23.0 + i * 1.6;
      puff[i]->visible = true;
      puff[i]->pos = {gx + 0.15 * std::cos(ph + i * 2.1), 0.74 + 0.07 * std::sin(ph * 0.7 + i), 1.06 + 0.02 * i};
      double s = 0.34 + 0.035 * std::sin(ph + i);
      puff[i]->scl = {s * 1.08, s * 0.90, s * 0.55};
    }
  });
  w->camera = [=](double t, Camera& c) {
    double u = clamp((t - 0.02) / 1.5), gx = lerp(-2.75, 2.65, u);
    c.pos = {gx * 0.85 + 0.15, 1.05 + 0.04 * std::sin(t * 26), 3.95};
    c.lookAt({gx, 0.85, 0.95}, 0.015 * std::sin(t * 31));
    c.fov = 56 - 3 * u;
  };
  w->camera(0, w->cam);   // make the first frame's camera known to the puffs if asked early
  return w;
}

// ================================================================ 29 timePasses (0.95)
std::shared_ptr<World> timePasses() {
  auto w = field("day", 1.45);
  Tex cloud = tex(256, 256, [](Canvas& c) {
    c.clear();
    auto g = c.createRadialGradient(128, 128, 20, 128, 128, 126);
    g.addColorStop(0, "rgba(20,28,40,0.55)"); g.addColorStop(0.55, "rgba(20,28,40,0.32)"); g.addColorStop(1, "rgba(20,28,40,0)");
    c.fillStyle(Paint(g)); c.fillRect(0, 0, 256, 256);
  });
  Mat sh = surf("#ffffff", {.rough = 1.0, .map = cloud, .opacity = 0.8, .blend = Blend::Alpha, .depthWrite = false, .unlit = true, .fog = false, .offset = -2});
  std::vector<N> shs;
  for (int i = 0; i < 3; i++) { auto p = plane(13.0, 9.0, sh); p->rot = euler(-PI / 2, 0.25 * i, 0.3 * i); w->add(p); shs.push_back(p); }
  w->tick([=](double t, World& q) {
    double u = clamp((t - 0.04) / 0.86);
    q.sunDir = normalize(vec3{lerp(-0.9, 0.9, u), 0.35 + 0.45 * std::sin(PI * u), -0.55});
  });
  w->lateTick([=](double t, World& q) {
    (void)q;
    for (int i = 0; i < 3; i++) {
      double u = std::fmod(t * 1.15 + i * 0.37, 1.0);
      shs[i]->pos = {lerp(-9.0, 9.0, u), 0.065, 0.5 - i * 3.4};
    }
  });
  w->camera = cameraPath({{.t = 0, .p = {0.0, 2.0, 5.4}, .look = vec3{0.0, 0.9, -3.5}, .fov = 52, .creep = 0.2}});
  return w;
}

// ================================================================ 30 farmersUnderstand (1.10)
std::shared_ptr<World> farmersUnderstand() {
  auto w = field("day", 0.9);
  auto gus = addActor(*w, "gus", {-0.55, 0, 0.25}, PI - 0.22, 0.42);
  auto max = addActor(*w, "max", {0.58, 0, 0.15}, PI + 0.22, 0.42);
  gus->key({.t = 0, .dur = 0, .face = "suspicious", .pose = "pockets", .yaw = 0.3, .tilt = 4})
     .key({.t = 0.32, .dur = 0.16, .ease = "back", .face = "relieved", .pose = "relaxed", .yaw = 0.25, .tilt = -3})
     .key({.t = 0.72, .dur = 0.14, .face = "happy", .pose = "shrug", .yaw = 0.35});
  gus->blink({0.2, 0.75}); gus->live(*w);
  max->key({.t = 0, .dur = 0, .face = "suspicious", .pose = "hipsHands", .yaw = -0.3, .tilt = 4})
     .key({.t = 0.28, .dur = 0.16, .ease = "back", .face = "relieved", .pose = "think", .yaw = -0.2, .tilt = -3})
     .key({.t = 0.66, .dur = 0.14, .face = "smug", .pose = "relaxed", .yaw = -0.32, .tilt = 3});
  max->blink({0.22, 0.8}); max->live(*w);
  w->camera = cameraPath({{.t = 0, .p = {0.02, 1.34, 3.3}, .look = vec3{0.0, 1.24, 0.2}, .fov = 54, .creep = 0.16}});
  return w;
}

// ================================================================ 31 shelfEmpty (1.40)
std::shared_ptr<World> shelfEmpty() {
  auto w = office(true);
  Mat webM = surf("#ece8dc", {.rough = 1.0});
  w->add(bar({-3.22, 2.82, -2.72}, {-2.10, 2.82, -2.70}, 0.004, webM, true));
  w->add(bar({-3.22, 2.82, -2.72}, {-3.22, 1.75, -2.66}, 0.004, webM, true));
  w->add(bar({-3.22, 2.82, -2.72}, {-2.55, 2.10, -2.60}, 0.004, webM, true));
  w->add(bar({-1.63, 2.82, -2.72}, {-2.42, 2.82, -2.70}, 0.004, webM, true));
  w->add(bar({-1.63, 2.82, -2.72}, {-2.30, 2.25, -2.60}, 0.004, webM, true));
  // big red X over empty shelf to show pesticide is gone
  Tex xMark = tex(256, 256, [](Canvas& c) {
    c.clear();
    c.strokeStyle("#b63a2e"); c.lineWidth(14);
    c.beginPath(); c.moveTo(40, 40); c.lineTo(216, 216); c.stroke();
    c.beginPath(); c.moveTo(216, 40); c.lineTo(40, 216); c.stroke();
  });
  w->add(decal(xMark, 0.5, 0.5, {-2.35, 1.65, -2.72}));
  Droplets dust; dust.init(*w, 26, {-3.1, 0.95, -2.85}, {-1.6, 2.75, -2.35}, 0.16, 0.014, "#fff0c8", 0.65, true, 107);
  w->lateTick([=](double t, World& q) { (void)q; dust.show(t); });
  w->camera = cameraPath({
    {.t = 0, .p = {-0.72, 1.60, 1.35}, .look = vec3{-2.30, 1.55, -2.7}, .fov = 46},
    {.t = 1.40, .p = {-1.30, 1.58, 0.85}, .look = vec3{-2.50, 1.55, -2.7}, .fov = 44, .move = 1.40, .ease = "soft"}
  });
  return w;
}

// ================================================================ 32 flowerQuestion (1.60)
std::shared_ptr<World> flowerQuestion() {
  auto w = field("day", 1.05);
  auto hero = flowerNode({-0.42, 0, 1.15}, 1.12); w->add(hero);
  auto ivy = addActor(*w, "ivy", {0.38, 0, 0.28}, PI + 0.12, 0.45);
  ivy->key({.t = 0, .dur = 0, .face = "deadpan", .pose = "hipsHands", .yaw = -0.38, .tilt = 5})
     .key({.t = 0.48, .dur = 0.18, .face = "suspicious", .pose = "handOnHip", .yaw = -0.45, .tilt = -4})
     .key({.t = 0.92, .dur = 0.16, .ease = "back", .face = "deadpan", .pose = "shrug", .yaw = -0.3, .tilt = 2})
     .key({.t = 1.28, .dur = 0.16, .face = "content", .pose = "relaxed", .yaw = -0.25, .tilt = -2});
  ivy->blink({0.35, 1.1}); ivy->live(*w);
  w->lateTick([=](double t, World& q) {
    (void)q;
    hero->rot = euler(0.04 * std::sin(1.2 * t), 0.0, 0.05 * std::sin(1.5 * t));
  });
  w->camera = cameraPath({{.t = 0, .p = {0.02, 0.96, 3.05}, .look = vec3{-0.12, 0.92, 0.35}, .fov = 48, .creep = 0.14}});
  return w;
}

// ================================================================ 33 fieldToday (1.95)
std::shared_ptr<World> fieldToday() {
  auto w = field("day", 1.7);
  w->camera = cameraPath({
    {.t = 0, .p = {0.0, 0.95, 4.3}, .look = vec3{0.0, 0.95, -4.0}, .fov = 55},
    {.t = 1.95, .p = {0.0, 2.45, 5.7}, .look = vec3{0.0, 0.95, -6.5}, .fov = 50, .move = 1.95, .ease = "soft"}
  });
  return w;
}

// ================================================================ 34 flowerFinale (2.11)
std::shared_ptr<World> flowerFinale() {
  auto w = field("golden", 1.0);
  auto hero = flowerNode({0.06, 0, 1.32}, 1.45); w->add(hero);
  auto f2 = flowerNode({-0.48, 0, 1.55}, 0.95); w->add(f2);
  auto f3 = flowerNode({0.55, 0, 1.62}, 1.0); w->add(f3);
  Droplets motes; motes.init(*w, 18, {-1.4, 0.6, 0.7}, {1.4, 1.8, 2.0}, 0.16, 0.018, "#ffe9a0", 0.75, true, 113);
  Mat emberM = surf("#ffd24a", {.rough = 0.5, .emit = 4.5, .emitCol = "#ffb030"});
  auto ember = mesh(sphereGeo(0.022, 8, 6), emberM, {0.06, 0.80, 1.30}); w->add(ember);
  w->lateTick([=](double t, World& q) {
    (void)q;
    hero->rot = euler(0.05 * std::sin(1.2 * t + 0.3), 0, 0.065 * std::sin(1.45 * t));
    f2->rot = euler(0.04 * std::sin(1.1 * t + 1.0), 0, 0.05 * std::sin(1.3 * t + 0.4));
    f3->rot = euler(0.04 * std::sin(1.3 * t + 2.0), 0, 0.05 * std::sin(1.2 * t + 1.1));
    motes.show(t);
    double k = clamp((t - 1.25) / 0.5) * (0.75 + 0.25 * std::sin(t * 19.0));
    ember->visible = k > 0.03; ember->scl = {k, k, k};
    ember->pos = {0.06, 0.74 + 0.012 * std::sin(t * 15.0), 1.29};
  });
  w->camera = [=](double t, Camera& c) {
    double u = smoothstep(0.0, 2.11, t);
    c.pos = mix(vec3{0.46, 0.52, 2.60}, vec3{0.30, 0.70, 2.02}, u);
    c.lookAt(mix(vec3{0.04, 0.72, 1.32}, vec3{0.02, 0.96, 1.32}, u), 0);
    c.fov = 42 - 3 * u;
  };
  return w;
}

}  // namespace

RK_SCENE(pants) {
  return joinShots({
    {"houseBoom", 1.85, houseBoom}, {"windowToss", 2.10, windowToss}, {"secondPair", 1.50, secondPair},
    {"fieldIgnite", 2.80, fieldIgnite}, {"pattingFire", 2.10, pattingFire}, {"lineSmoke", 2.90, lineSmoke},
    {"houseWhy", 1.45, houseWhy}, {"sunCurse", 2.60, sunCurse}, {"innocentFlower", 2.25, innocentFlower},
    {"cowSick", 2.65, cowSick},
    {"fieldFull", 1.30, fieldFull}, {"farmersCrazy", 1.45, farmersCrazy}, {"milkChurns", 1.65, milkChurns},
    {"govOffice", 2.05, govOffice}, {"solutionBottle", 0.95, solutionBottle}, {"sprayerField", 1.05, sprayerField},
    {"flowerVanish", 1.15, flowerVanish}, {"sprayDay", 1.25, sprayDay}, {"sprayDusk", 1.30, sprayDusk},
    {"mistCrops", 2.05, mistCrops}, {"mistTrousers", 1.20, mistTrousers}, {"evaporate", 1.80, evaporate},
    {"clothMacro", 2.85, clothMacro}, {"oxygenStove", 1.75, oxygenStove}, {"sulphurTrousers", 2.80, sulphurTrousers},
    {"heatKnock", 2.20, heatKnock}, {"boom", 0.90, boom}, {"runNoPants", 1.55, runNoPants},
    {"timePasses", 0.95, timePasses}, {"farmersUnderstand", 1.10, farmersUnderstand}, {"shelfEmpty", 1.40, shelfEmpty},
    {"flowerQuestion", 1.60, flowerQuestion}, {"fieldToday", 1.95, fieldToday}, {"flowerFinale", 2.11, flowerFinale},
  });
}
