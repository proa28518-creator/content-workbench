// A flash, and everybody reacts
// A flash is one full frame and four that die away. It lights the star, a short lamp and a little of the whole picture. Pigeons take off, the face follows two frames later.
// `track` is a smooth value through (second, value) pairs: handy for anything that moves.
#include "kit.h"
using namespace rk;

namespace {
constexpr double FLASH = 0.8;
double flashAt(double t, double f) { static const double left[] = {1, 0.62, 0.34, 0.15, 0.05}; int n = (int)std::floor((t - f) * 30 + 1e-6); return t < f || n > 4 ? 0 : left[n]; }
double track(const std::vector<std::pair<double, double>>& k, double t) { if (t <= k.front().first) return k.front().second; for (size_t i = 1; i < k.size(); i++) if (t < k[i].first) return lerp(k[i - 1].second, k[i].second, smoothstep(k[i - 1].first, k[i].first, t)); return k.back().second; }
}  // namespace

RK_SCENE(flash) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"}); w->add(cityStreet());
  auto box = std::make_shared<SpeedCamera>(speedCamera(2.3, 0.35)); box->node->pos = {-1.5, WALK_Y, -7.0}; w->add(box->node);
  auto birds = pigeons({{0.4, WALK_Y, -7.3}, {-0.4, WALK_Y, -7.9}, {1.4, WALK_Y, -8.0}}); w->add(birds.node); auto star = std::make_shared<Star>(8, true); w->add(star->node);
  auto max = w->keep(std::make_shared<Actor>("max", ActorOpt{.at = {1.1, WALK_Y, -7.0}, .base = PI / 2 + 0.3})); w->add(max->node);
  max->key({.t = 0, .dur = 0, .face = "content", .pose = "pockets", .yaw = 0.2}).key({.t = FLASH + 0.07, .dur = 0.06, .face = "shock", .pop = 1}).key({.t = FLASH + 0.1, .dur = 0.14, .ease = "back", .pose = "armsUp", .lean = 6});
  max->key({.t = 1.7, .dur = 0.12, .face = "angry", .yaw = -0.5}).key({.t = 1.75, .dur = 0.16, .pose = "hipsHands", .lean = 0}); max->blink({0.4, 1.68}); max->live(*w);
  w->tick([=](double t, World& q) { double k = flashAt(t, FLASH); birds.put(t, FLASH); box->flash(k); q.flash = 0.3 * k; q.lamps.clear(); if (k > 0) q.lamps.push_back({box->node->pos + box->node->rot * (box->lens + vec3{0.8, 0, 0}), {0.9, 0.95, 1}, 7 * k, 8}); });
  w->lateTick([=](double t, World& q) { star->show(flashAt(t, FLASH), box->node->pos + box->node->rot * box->lens, 1.4, q, 0.12); });   // late = after the camera is placed
  w->nearShadow = {{0, 0.5, -7}, 12};
  w->camera = [](double t, Camera& c) { double k = track({{1.0, 0}, {1.7, 1}}, t); c.pos = mix(vec3{2.9, 1.5, -3.6}, vec3{2.35, 1.5, -4.9}, k); c.lookAt(mix(vec3{0.0, 1.5, -7}, vec3{0.95, 1.38, -7}, k)); c.fov = 70; };
  return f;
}
