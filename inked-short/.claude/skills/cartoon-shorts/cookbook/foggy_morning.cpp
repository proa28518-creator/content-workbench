// A whole little story in fog, four shots
// Ivy waits, hears steps, a dark shape comes out of the fog, she panics. It is only Gus, and he waves.
// The dark shape: heavier fog (`strength` 2.4), dark face colours for this shot, the sun behind him. Everybody who is not in a shot is parked 40 m away.
#include "kit.h"
using namespace rk;

namespace {
constexpr double Z = -7.4;   // the pavement by the square
struct Stage { std::shared_ptr<World> w; std::shared_ptr<Actor> ivy, gus; };

Stage stage(vec3 ivyAt, double ivyBase, vec3 gusAt, double fog = 1) {
  Stage s; s.w = std::make_shared<World>("dawn"); World& w = *s.w;
  w.sun({0.5, 0.35, -0.6}); breathe(w, {.place = "city", .time = "morning", .weather = "foggy", .strength = fog});
  w.add(cityStreet()); w.add(parked({{-9, 0, 4.35, 0, "#1f4fa8", "sedan"}, {-2, 0, 4.35, 0, "#8a1a26", "estate"}}));
  s.ivy = w.keep(std::make_shared<Actor>("ivy", ActorOpt{.at = ivyAt, .base = ivyBase})); w.add(s.ivy->node);
  s.gus = w.keep(std::make_shared<Actor>("gus", ActorOpt{.at = gusAt, .base = PI / 2})); w.add(s.gus->node);
  w.nearShadow = {{ivyAt.x, 0.5, Z}, 12}; return s;
}
void run(Stage& s, std::vector<Stop> cam) { s.ivy->live(*s.w); s.gus->live(*s.w); s.w->camera = cameraPath(std::move(cam)); }

std::shared_ptr<World> waitShot() {
  Stage s = stage({0, WALK_Y, Z}, PI / 2, {-40, WALK_Y, Z});
  s.ivy->key({.t = 0, .dur = 0, .face = "tired", .pose = "holdPhone", .gaze = vec2{0, 0.6}, .pitch = 0.3});
  s.ivy->key({.t = 1.2, .dur = 0.08, .face = "suspicious", .gaze = vec2{-0.9, 0}}).key({.t = 1.28, .dur = 0.18, .ease = "back", .yaw = -0.7, .pitch = 0, .tilt = -3});
  s.ivy->blink({0.5, 1.17}); run(s, {{.t = 0, .p = {2.6, 1.4, Z - 0.7}, .look = vec3{0, 1.25, Z}, .fov = 70, .creep = 0.12}}); return s.w;
}
std::shared_ptr<World> shapeShot() {
  Stage s = stage({40, WALK_Y, Z}, PI / 2, {-20, WALK_Y, Z}, 2.4); FaceLight& F = s.w->look.face; F.key = "#3a3a46"; F.shade = "#22222c"; F.body = 1; F.bodyCol = "#14141c"; F.cast = "#000000"; F.amt = 1; s.w->sun({-0.8, 0.5, 0.2});   // only a dark shape
  s.gus->key({.t = 0, .dur = 0, .face = "deadpan", .pose = "relaxed"}).key({.t = 0.001, .dur = 3, .ease = "linear", .at = vec3{-14.6, WALK_Y, Z}, .walk = 1});
  s.w->nearShadow = {{-15, 0.5, Z}, 14}; run(s, {{.t = 0, .p = {-10.6, 1.0, Z - 0.3}, .look = vec3{-15, 1.35, Z - 0.05}, .fov = 66, .creep = 0.1}}); return s.w;
}
std::shared_ptr<World> panicShot() {
  Stage s = stage({0, WALK_Y, Z}, PI / 2, {-40, WALK_Y, Z});
  s.ivy->key({.t = 0, .dur = 0, .face = "spot", .pose = "relaxed", .gaze = vec2{-0.7, 0}, .yaw = -0.5});
  s.ivy->key({.t = 0.45, .dur = 0.06, .face = "shock", .pop = 1}).key({.t = 0.5, .dur = 0.16, .ease = "back", .pose = "armsUp", .lean = 5}).key({.t = 1.1, .dur = 0.08, .face = "nervousPeak", .sweat = 1, .shake = 1.4});
  s.ivy->blink({0.42}); run(s, {{.t = 0, .p = {1.75, 1.45, Z - 0.7}, .look = vec3{0, 1.3, Z}, .fov = 70, .creep = 0.12}}); return s.w;
}
std::shared_ptr<World> reliefShot() {
  Stage s = stage({-1.0, WALK_Y, Z + 0.55}, 0.4, {-3.6, WALK_Y, Z - 0.35});
  s.gus->key({.t = 0, .dur = 0, .face = "happy", .pose = "relaxed"}).key({.t = 0.001, .dur = 0.9, .ease = "linear", .at = vec3{-2.4, WALK_Y, Z - 0.35}, .walk = 1}).key({.t = 0.95, .dur = 0.16, .pose = "wave", .talk = "happy", .pop = 0.4});
  s.ivy->key({.t = 0, .dur = 0, .face = "nervousPeak", .pose = "armsUp", .yaw = 0.3, .shake = 1}).key({.t = 1.35, .dur = 0.12, .face = "relieved", .sweat = 0, .shake = 0}).key({.t = 1.42, .dur = 0.25, .pose = "slump"});
  s.ivy->blink({1.32}); run(s, {{.t = 0, .p = {1.15, 1.4, Z - 0.75}, .look = vec3{-1.6, 1.2, Z + 0.12}, .fov = 70, .creep = 0.08}}); return s.w;
}
}  // namespace

RK_SCENE(foggy_morning) { return joinShots({{"wait", 2.0, waitShot}, {"shape", 2.2, shapeShot}, {"panic", 1.8, panicShot}, {"relief", 2.6, reliefShot}}); }
