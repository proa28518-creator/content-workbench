// A room, and somebody at a table
// Four walls are not needed: build only what the camera sees. The look "roomNight" is blue, one warm lamp on the table makes the picture. Air "room" adds specks in the light.
// `gripR` pins a hand to a point in the room, here the mug.
#include "kit.h"
using namespace rk;

RK_SCENE(room) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("roomNight"); breathe(*w, {.place = "room"});
  Mat paint = surf("#7d8fb0"), floor = surf("#8a5a3c", {.pattern = Pat::Planks, .w = 1.8, .h = 0.16}), wood = surf("#9a6a42", {.pattern = Pat::Planks, .w = 1.6, .h = 0.2}), dark = surf("#3a2a28"), white = surf("#f2ead8"), red = surf("#d8432e");
  N set = group();
  set->add(box({9, 0.2, 9}, {0, -0.1, 0}, floor)); set->add(box({9, 0.14, 0.05}, {0, 0.07, -2.17}, white));                     // floor and skirting board
  set->add(wall(-4.5, 4.5, 0, 4.4, -2.2, {{0.75, 1.0, 2.1, 2.5}}, 0.2, paint));                                                  // back wall with a hole for the window
  for (double x : {0.75, 1.425, 2.1}) set->add(box({0.07, 1.57, 0.08}, {x, 1.75, -2.18}, white)); for (double y : {1.0, 1.75, 2.5}) set->add(box({1.42, 0.07, 0.08}, {1.425, y, -2.18}, white));
  Tex poster = tex(256, 360, [](Canvas& c) { c.fillStyle("#f0c33c"); c.fillRect(0, 0, 256, 360); c.fillStyle("#b8342f"); c.beginPath(); c.arc(128, 135, 78, 0, 2 * PI); c.fill(); c.font("Anton-Regular", 74); c.textAlign("center"); c.fillStyle("#23202c"); c.fillText("SOUP", 128, 310); });
  set->add(box({0.72, 1.0, 0.03}, {-1.35, 1.95, -2.18}, dark)); set->add(decal(poster, 0.64, 0.92, {-1.35, 1.95, -2.16}));
  set->add(box({1.9, 0.07, 0.85}, {0, 0.76, 0.35}, wood, {.r = 0.02})); for (double x : {-0.85, 0.85}) for (double z : {0.02, 0.68}) set->add(box({0.07, 0.74, 0.07}, {x, 0.37, z}, dark));
  set->add(mesh(cylinderGeo(0.055, 0.05, 0.12, 20), red, {0.27, 0.855, 0.42}));                                                  // the mug
  set->add(mesh(cylinderGeo(0.09, 0.10, 0.03, 20), dark, {-0.62, 0.81, 0.3})); set->add(bar({-0.62, 0.8, 0.3}, {-0.62, 1.12, 0.3}, 0.025, dark, true)); set->add(mesh(coneGeo(0.17, 0.2, 24, true), surf("#ffd68a", {.emit = 0.7, .side = Side::Double}), {-0.62, 1.2, 0.3}));
  w->add(bake(set)); w->lamps = {{{-0.6, 1.3, 0.55}, hex("#ffb45e"), 0.75, 5}};
  auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.at = {0, 0, -0.25}})); w->add(leo->node);                          // he stands behind the table
  leo->key({.t = 0, .dur = 0, .face = "tired", .pose = "relaxed", .gripR = vec3{0.27, 0.86, 0.45}});
  leo->key({.t = 1.0, .dur = 0.08, .face = "spot", .gaze = vec2{0.95, -0.3}}).key({.t = 1.08, .dur = 0.16, .ease = "back", .yaw = 0.6, .tilt = -4}).key({.t = 1.9, .dur = 0.1, .face = "nervous", .shake = 1});
  leo->blink({0.5, 0.97, 1.88}); leo->live(*w); w->nearShadow = {{0, 0.5, 0}, 10};
  w->camera = cameraPath({{.t = 0, .p = {0.25, 1.5, 2.75}, .look = vec3{0, 1.28, 0}, .fov = 64, .creep = 0.14}});
  return f;
}
