// Somebody walks along a street, stops, looks up at something and reacts. Two shots.
// Seconds inside every shot start at 0. Lengths and speeds: walker_timing.txt
#include "kit.h"
using namespace rk;

namespace {
const char* const WHO = "max";                      // max, ivy, gus, leo
constexpr double X = 2, Z = -6.6;                   // where the reaction happens, on the pavement next to the square

/** The street both shots share. */
std::shared_ptr<World> street() {
  auto w = std::make_shared<World>("cityDay");
  w->sun({0.45, 0.85, -0.75});
  Look& L = w->look; L.sky = {"#5f7fce", "#86a0dd", "#c3d3ec"}; L.clouds = 0.42;
  breathe(*w, {.place = "city", .time = "morning"});
  w->add(cityStreet());
  w->add(parked({{-16, 0, 4.35, 0, "#1f4fa8", "sedan"}, {-9, 0, 4.35, 0, "#d8d4cc", "van"}, {4, 0, 4.35, 0, "#8a1a26", "estate"}, {11, 0, 4.35, 0, "#2c8a86", "sedan"}}));
  walker(*w, "gus", {-12, WALK_Y, 7.2}, {-2, WALK_Y, 7.2}, 1.0); walker(*w, "leo", {-14, WALK_Y, -7.6}, {-4, WALK_Y, -7.6}, 1.1);
  w->nearShadow = {{X, 0.5, Z}, 14}; w->farShadow.at = {X - 8, 0, 0};
  return w;
}
std::shared_ptr<Actor> person(World& w, vec3 at) { auto a = w.keep(std::make_shared<Actor>(WHO, ActorOpt{.at = at, .base = PI / 2})); w.add(a->node); return a; }

// ------------------------------------------------------------------ shot 1: walking, then a stop
std::shared_ptr<World> walkShot() {
  auto w = street(); auto a = person(*w, {X - 2.6, WALK_Y, Z});
  a->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed"});
  a->key({.t = 0.001, .dur = 1.9, .ease = "linear", .at = vec3{X, WALK_Y, Z}, .walk = 1});            // 2.6 m in 1.9 s
  a->key({.t = 1.95, .dur = 0.08, .face = "spot", .gaze = vec2{0.2, -0.95}});                         // something is up there
  a->key({.t = 2.05, .dur = 0.18, .ease = "back", .pitch = -0.35, .tilt = -3});
  a->live(*w);
  w->camera = cameraPath({{.t = 0, .p = {X + 2.9, 1.4, Z - 1.3}, .look = vec3{X - 2.2, 1.25, Z}, .fov = 68},
                          {.t = 2.0, .p = {X + 2.5, 1.4, Z - 1.5}, .look = vec3{X - 0.2, 1.3, Z}, .fov = 68, .move = 1.9, .creep = 0.15, .ease = "soft"}});
  return w;
}

// ------------------------------------------------------------------ shot 2: close, the reaction
std::shared_ptr<World> reactShot() {
  auto w = street(); auto a = person(*w, {X, WALK_Y, Z});
  a->key({.t = 0, .dur = 0, .face = "spot", .pose = "relaxed", .gaze = vec2{0.2, -0.95}, .pitch = -0.35, .tilt = -3});
  a->key({.t = 0.55, .dur = 0.06, .face = "shock", .pop = 1});
  a->key({.t = 0.6, .dur = 0.16, .ease = "back", .pose = "armsUp", .lean = -5});                      // hands follow two frames later
  a->key({.t = 1.6, .dur = 0.2, .face = "nervous", .pose = "slump", .gaze = vec2{0.7, 0}, .pitch = 0, .lean = 0, .sweat = 1, .shake = 1});
  a->blink({0.52, 1.58});
  a->live(*w);
  w->camera = cameraPath({{.t = 0, .p = {X + 1.75, 1.5, Z - 0.85}, .look = vec3{X, 1.42, Z}, .fov = 68, .creep = 0.09}});   // a slow push while he reacts
  return w;
}
}  // namespace

RK_SCENE(walker) {
  Film f = joinShots({{"walk", 2.5, walkShot}, {"react", 2.5, reactShot}});
  return f;
}
