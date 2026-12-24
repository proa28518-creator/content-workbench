// Camera moves
// The camera rests or creeps, then flies to the next framing in about a second. `t` is the moment it arrives, `move` how long it flies, `ease` "soft" starts and stops gently.
// `via` bends the way (round a person), `roll` leans a little, `creep` is metres a second toward the picture after the arrival (minus = away).
#include "kit.h"
using namespace rk;

RK_SCENE(camera_moves) {
  Film f; f.to = 5; auto w = f.world = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city", .time = "morning"}); w->add(cityStreet());
  auto ivy = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {-1, WALK_Y, 7.4}, .base = PI})); w->add(ivy->node);
  ivy->key({.t = 0, .dur = 0, .face = "content", .pose = "handOnHip"}).key({.t = 1.9, .dur = 0.08, .face = "spot"}).key({.t = 3.6, .dur = 0.1, .face = "laugh", .pose = "relaxed", .tilt = 5}); ivy->live(*w);
  w->add(parked({{-9, 0, 4.35, 0, "#1f4fa8", "sedan"}, {8, 0, 4.35, 0, "#8a1a26", "van"}})); w->nearShadow = {{-1, 0.5, 7}, 14};
  w->camera = cameraPath({
      {.t = 0, .p = {3.5, 4.6, -3.5}, .look = vec3{-1, 1.6, 8}, .fov = 72},                                                       // high and wide: where are we
      {.t = 1.4, .p = {-0.2, 1.45, 4.2}, .look = vec3{-1, 1.3, 7.4}, .fov = 70, .move = 1.2, .creep = 0.15, .ease = "soft"},          // down to her
      {.t = 3.0, .p = {-2.9, 1.5, 5.6}, .look = vec3{-1, 1.35, 7.4}, .roll = 0.02, .fov = 70, .move = 0.9, .creep = 0.05, .ease = "soft", .via = vec3{-1.9, 1.45, 4.6}},  // round her
      {.t = 4.2, .p = {-1.35, 1.5, 5.75}, .look = vec3{-1, 1.42, 7.4}, .fov = 68, .move = 0.8, .creep = 0.1, .ease = "soft"}});     // close
  return f;
}
