// A driver in a sunny city: his car passes, then we sit at his open window while something ahead surprises him. Two shots.
// Seconds inside every shot start at 0. Lengths and speeds: driver_timing.txt
#include "kit.h"
using namespace rk;

namespace {
constexpr double LANE = -3.35, SPEED = 9;           // the lane nearest to the square; metres a second
const char* const WHO = "leo";                      // max, ivy, gus, leo
const char* const PAINT = "#d9482f";                // colour of the car

/** The street, the light and the traffic both shots share. */
std::shared_ptr<World> street() {
  auto w = std::make_shared<World>("cityDay");
  w->sun({0.45, 0.85, -0.75});                      // the sun stands behind the camera, on the driver's side
  Look& L = w->look; L.sky = {"#5f7fce", "#86a0dd", "#c3d3ec"}; L.clouds = 0.42; L.face.cast = "#dcd6ea";
  breathe(*w, {.place = "city"});
  w->add(cityStreet());
  w->add(parked({{-24, 0, 4.35, 0, "#1f4fa8", "sedan"}, {-10.5, 0, 4.35, 0, "#c9ccd6", "estate"}, {-4, 0, 4.35, 0, "#8a1a26", "sedan"}, {21, 0, 4.35, 0, "#2c8a86", "van"}, {28, 0, 4.35, 0, "#16202e", "sedan"}}));
  walker(*w, "ivy", {-6, WALK_Y, 7.4}, {4, WALK_Y, 7.4}); walker(*w, "gus", {16, WALK_Y, 7.0}, {8, WALK_Y, 7.0}, 1.0);
  return w;
}
/** His car with him in it, rolling along the lane. x0 = where it is at second 0. */
std::shared_ptr<Actor> driver(World& w, double x0, std::shared_ptr<Car> c) {
  w.add(c->node);
  auto a = w.keep(std::make_shared<Actor>(WHO, ActorOpt{.at = c->hip, .seated = true, .armsFront = 0.12}));
  c->node->add(a->node);
  w.tick([=](double t, World& q) {
    double x = x0 + SPEED * t, bump = 0.004 * std::sin(x * 2.1) + 0.002 * std::sin(x * 5.3 + 1);
    c->put(x, 0, LANE, 0); c->node->pos.y = std::max(0., bump + 0.003); c->roll(x); c->spinBlur(Car::spinAt(SPEED)); c->steer(0.03 * std::sin(t * 2.6));
    q.nearShadow = {{x, 0.5, LANE}, 14}; q.farShadow.at = {x + 6, 0, 0};
  });
  return a;
}

// ------------------------------------------------------------------ shot 1: the car comes past
std::shared_ptr<World> passShot() {
  auto w = street(); auto c = car({.col = PAINT});
  auto a = driver(*w, -13, c);
  a->key({.t = 0, .dur = 0, .face = "cheerful", .pose = "drive", .yaw = -0.3, .wind = 1});
  a->key({.t = 0.9, .dur = 0.16, .yaw = 0.3});                                                       // a glance to our side
  seatDriver(*a, *c); a->live(*w);
  w->camera = [](double t, Camera& cam) {                                                             // stands at the kerb and turns with the car
    double x = -13 + SPEED * t, k = smoothstep(0.7, 2.0, t);
    cam.pos = {5.3 + 0.2 * t, 1.35, -5.9}; cam.lookAt({lerp(x + 2.0, std::min(x, 4.6), k), 1.25, LANE}); cam.fov = 70;
  };
  return w;
}

// ------------------------------------------------------------------ shot 2: at his window
std::shared_ptr<World> windowShot() {
  auto w = street(); auto c = car({.col = PAINT}); const double x0 = 3;
  auto a = driver(*w, x0, c);
  a->key({.t = 0, .dur = 0, .face = "drive", .pose = "drive", .yaw = -0.3, .wind = 1});
  a->key({.t = 0.62, .dur = 0.08, .face = "spot", .gaze = vec2{-0.95, -0.1}});                        // the eyes find it first...
  a->key({.t = 0.70, .dur = 0.16, .ease = "back", .yaw = -0.5, .tilt = -3, .lean = 4});               // ...then the head follows
  a->key({.t = 1.25, .dur = 0.08, .face = "surprised", .browR = -26});                                // the eyes change behind a blink, the brow is still down
  a->key({.t = 1.34, .dur = 0.14, .ease = "back", .browR = 0, .pop = 1});                             // now it goes up
  a->key({.t = 2.0, .dur = 0.2, .face = "nervous", .gaze = vec2{0.4, 0}, .yaw = 0.1, .shake = 1, .squeeze = 1});
  a->blink({0.3, 1.24, 1.98});
  seatDriver(*a, *c); a->live(*w);
  Look& L = w->look; L.hazeLen = 38; L.hazeFrom = 0; L.hazeThin = 0;                                  // more light in the air behind him: his face stays the clearest thing
  w->camera = [=](double t, Camera& cam) {
    double x = x0 + SPEED * t; cam.pos = {x + 0.40 - 0.02 * t, 1.40, LANE - 1.20 + 0.03 * t}; cam.lookAt({x + 0.02, 1.06, LANE - 0.33}, -0.03); cam.fov = 75;
  };
  return w;
}
}  // namespace

RK_SCENE(driver) {
  Film f = joinShots({{"pass", 1.9, passShot}, {"window", 2.8, windowShot}});
  return f;
}
