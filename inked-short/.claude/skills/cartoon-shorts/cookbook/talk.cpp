// Somebody tells us something
// `talk` moves the mouth, about eight shapes a second. Small head moves every half second keep the figure alive, the camera pushes in slowly and evenly (`creep`).
// The caption changes with the voice: one or two words, seconds of the film.
#include "kit.h"
using namespace rk;

RK_SCENE(talk) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("cityDay");
  w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"}); w->add(cityStreet());
  auto ivy = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {-1, WALK_Y, 7.4}, .base = PI})); w->add(ivy->node);   // base = PI: she faces the road, and us
  ivy->key({.t = 0, .dur = 0, .face = "talk", .pose = "relaxed", .talk = "calm"});
  ivy->key({.t = 0.4, .dur = 0.16, .yaw = 0.2, .tilt = 4}).key({.t = 0.9, .dur = 0.14, .pose = "point", .yaw = 0.35, .tilt = -2});
  ivy->key({.t = 1.6, .dur = 0.16, .pose = "handOnHip", .yaw = -0.1, .tilt = 3});
  ivy->key({.t = 2.2, .dur = 0.08, .face = "smug", .talk = "off"});                                 // done talking: a look that says it all
  ivy->blink({0.7, 2.18}); ivy->live(*w);
  w->nearShadow = {{-1, 0.5, 7}, 12};
  w->camera = cameraPath({{.t = 0, .p = {-0.35, 1.45, 4.6}, .look = vec3{-0.95, 1.3, 7.4}, .fov = 70, .creep = 0.2}});
  f.captions = {{"I", 0, 0.2}, {"found", 0.2, 0.45}, {"the best", 0.45, 0.9}, {"bakery", 0.9, 1.35}, {"in town.", 1.35, 2.2}};
  return f;
}
