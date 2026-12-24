// A shockwave that everybody feels
// `Shockwave` races over the ground, `Debris` whirls away when the front gets there, `Kick` shoves the camera. `reaches(place)` tells when the front is at somebody: that is when the reaction starts.
// The same parts (and dust for wheels, streaks for a fast car) are in `kit/blast.h`.
#include "kit.h"
using namespace rk;

RK_SCENE(shockwave) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"}); w->add(cityStreet());
  const vec3 home{-1.0, WALK_Y, 7.6}, lens{-0.5, 1.45, 3.9};
  auto wave = w->keep(std::make_shared<Shockwave>(ShockOpt{.at = {9, 0, 1.0}, .start = 0.7})); w->add(wave->node);
  auto bits = w->keep(std::make_shared<Debris>(DebrisOpt{.at = {0, 0, 5}, .half = {8, 4}, .lens = lens}, *wave)); w->add(bits->node);
  const double hit = wave->reaches(home); const Kick kick{.at = wave->reaches(lens), .power = 0.1};
  auto gus = w->keep(std::make_shared<Actor>("gus", ActorOpt{.at = home, .base = PI})); w->add(gus->node);
  gus->key({.t = 0, .dur = 0, .face = "content", .pose = "pockets"}).key({.t = hit - 0.12, .dur = 0.08, .face = "spot", .gaze = vec2{-0.9, 0}});   // -0.9: +x is on the left here
  gus->key({.t = hit, .dur = 0.06, .face = "wince", .pop = 1}).key({.t = hit, .dur = 0.12, .ease = "back", .pose = "armsUp", .tilt = 9, .lean = 16, .wind = 1});
  gus->key({.t = hit + 0.8, .dur = 0.2, .pose = "slump", .tilt = 0, .lean = 0, .wind = 0}).key({.t = hit + 0.85, .dur = 0.08, .face = "notice"}); gus->live(*w);
  w->lateTick([=](double t, World& q) { wave->show(t, q); bits->show(t, q); }); w->nearShadow = {{-1, 0.5, 6.5}, 14};
  w->camera = [=](double t, Camera& c) { c.pos = lens + kick(t); c.lookAt({-0.95, 1.25, 7.6}, kick.roll(t)); c.fov = 70; };
  return f;
}
