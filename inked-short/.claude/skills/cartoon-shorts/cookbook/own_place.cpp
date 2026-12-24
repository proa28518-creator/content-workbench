// A place of your own, outdoors
// Big ground, a path, a few trees, a fence that runs to the horizon and stones: enough for a landscape. Sizes are metres. `bake` joins everything that never moves.
// Close things carry the detail, far things stay simple. Something that repeats into the distance shows the depth.
#include "kit.h"
using namespace rk;

RK_SCENE(own_place) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("golden"); w->sun({0.7, 0.4, 0.5});
  breathe(*w, {.place = "field"});
  Mat grass = surf("#6f8a35", {.pattern = Pat::Grass}), earth = surf("#a9794a", {.pattern = Pat::Dirt}), wood = surf("#6b4d36", {.pattern = Pat::Planks}), rock = surf("#8b8f94", {.pattern = Pat::Rock});
  N set = group(); rng r(4);
  set->add(box({700, 0.4, 700}, {0, -0.2, 0}, grass)); set->add(box({2.4, 0.4, 300}, {-0.4, -0.185, -140}, earth));   // the path lies 1.5 cm higher
  for (int i = 0; i < 26; i++) { double z = 1 - i * 2.6; set->add(box({0.14, 1.15, 0.14}, {2.1, 0.57, z}, wood)); if (i) for (double y : {0.45, 0.9}) set->add(box({0.06, 0.12, 2.6}, {2.1, y, z + 1.3}, wood)); }
  for (int i = 0; i < 30; i++) { double s = 0.12 + 0.3 * r(); auto m = mesh(sphereGeo(1, 9, 6), rock, {(r() < 0.5 ? -1 : 1) * (2.6 + 9 * r()), s * 0.2, 1 - 40 * r()}); m->scl = {s * 1.4, s * 0.8, s}; m->rot = euler(0, r() * 6, 0); set->add(m); }
  w->add(bake(set));
  for (int i = 0; i < 9; i++) w->add(tree({(i % 2 ? 1 : -1) * (4.5 + 5 * r()), 0, -6.0 - 8 * i}, {.h = 5 + 2 * r(), .seed = i + 2., .detail = i < 2 ? 0.8 : 0.4}));
  auto gus = w->keep(std::make_shared<Actor>("gus", ActorOpt{.at = {-0.4, 0, -2.4}})); w->add(gus->node);
  gus->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed"}).key({.t = 0.001, .dur = 2, .ease = "linear", .at = vec3{-0.4, 0, -0.2}, .walk = 1});
  gus->key({.t = 2.05, .dur = 0.16, .face = "happy", .pose = "hipsHands", .pop = 0.5}); gus->live(*w);
  w->nearShadow = {{0, 0, -1}, 14}; w->farShadow = {{0, 0, -40}, 130, 420};
  w->camera = cameraPath({{.t = 0, .p = {0.5, 1.35, 3.6}, .look = vec3{-0.3, 1.45, -3}, .fov = 68, .creep = -0.1}});   // a slow pull keeps his feet and head in the picture
  return f;
}
