// The demo: three seconds, one unbroken camera move.
//   0.0 - 0.3   sunny street, a speed camera big on the right, the yellow car comes toward us, too fast
//   0.3 - 0.7   the driver sees the box; the car closes in on the lens; FLASH
//   0.75 - 1.5  he brakes, the nerves come, the camera swings round the pillar and into the open window
//   1.5 - 2.1   nervous, sweating
//   2.1 - 3.0   across the street a second box flashes: one eyebrow goes up, and he brakes again
#include "kit/air.h"
#include "kit/car.h"
#include "kit/city.h"
#include "kit/fx.h"
#include "kit/people.h"
using namespace rk;

namespace {
constexpr double LANE = -3.35, BOX_X = 0, BOX_Z = -6.15, FLASH = 0.7, FLASH2 = 2.1, FAST = 14, SLOW = 4, BRAKE_AT = FLASH + 0.06, BRAKE = 0.6, SWING = 0.86, LAND = 1.5, AGAIN = FLASH2 + 0.08, AGAIN_FOR = 0.44, CRAWL = 0;

/** What the second brake, after the second flash, takes off the distance. */
double second(double t) { double u = std::max(0., t - AGAIN), b = std::min(u, AGAIN_FOR); return (SLOW - CRAWL) * (b * b / (2 * AGAIN_FOR) + (u - b)); }
/** Position of the car along the street: too fast, a hard brake right after the flash, then well-behaved, then a full stop. */
double carX(double t) {
  double x0 = 1.6 - FAST * FLASH, u = std::max(0., t - BRAKE_AT), b = std::min(u, BRAKE);
  return x0 + FAST * std::min(t, BRAKE_AT) + FAST * b - (FAST - SLOW) * b * b / (2 * BRAKE) + SLOW * (u - b) - second(t);
}
/** Smooth value through (time, value) stops: monotone cubic, no overshoot. */
double track(const std::vector<std::pair<double, double>>& k, double t) {
  if (t <= k.front().first) return k.front().second;
  if (t >= k.back().first) return k.back().second;
  size_t i = 0; while (t > k[i + 1].first) i++;
  auto slope = [&](size_t j) { return (k[j + 1].second - k[j].second) / (k[j + 1].first - k[j].first); };
  auto tangent = [&](size_t j) { if (j == 0 || j + 1 == k.size()) return 0.; double a = slope(j - 1), b = slope(j); return a * b <= 0 ? 0. : 2 * a * b / (a + b); };
  double h = k[i + 1].first - k[i].first, u = (t - k[i].first) / h, u2 = u * u, u3 = u2 * u;
  return (2 * u3 - 3 * u2 + 1) * k[i].second + (u3 - 2 * u2 + u) * h * tangent(i) + (-2 * u3 + 3 * u2) * k[i + 1].second + (u3 - u2) * h * tangent(i + 1);
}

/** What is left of a flash fired at time f: one full frame, then four that die away. */
double flashAt(double t, double f) { static const double left[] = {1, 0.62, 0.34, 0.15, 0.05}; int n = (int)std::floor((t - f) * 30 + 1e-6); return t < f || n > 4 ? 0 : left[n]; }

}  // namespace

RK_SCENE(demo) {
  Film film; film.to = 3; auto w = film.world = std::make_shared<World>("cityDay");
  w->sun({0.45, 0.85, -0.75});
  Look& L = w->look; L.sky = {"#5f7fce", "#86a0dd", "#c3d3ec"}; L.clouds = 0.42; L.bank.reset(); L.face.cast = "#dcd6ea";  // clean blue with a wisp or two; faces stay near-white even under the roof

  breathe(*w, {.place = "city"});
  w->add(cityStreet());
  auto box = std::make_shared<SpeedCamera>(speedCamera(2.45, -0.16)); box->node->pos = {BOX_X, 0.15, BOX_Z}; w->add(box->node);
  auto birds = pigeons({{1.15, WALK_Y, -5.95}, {1.85, WALK_Y, -6.55}, {-1.0, WALK_Y, -6.75}, {-1.7, WALK_Y, -7.05}}); w->add(birds.node);   // the flash scares them off
  auto box2 = std::make_shared<SpeedCamera>(speedCamera(1.2, 1.9)); box2->node->pos = {carX(FLASH2) - 0.45, 0.15, 5.85}; box2->node->scl = vec3{1, 1, 1} * 1.12; w->add(box2->node);   // and one more on the other side of the street
  auto burst2 = std::make_shared<Star>(8, true); w->add(burst2->node);
  auto burst = std::make_shared<Star>(8, true), glint = std::make_shared<Star>(4, false); w->add(burst->node); w->add(glint->node);

  auto c = car({}); w->add(c->node);
  auto max = w->keep(std::make_shared<Actor>("max", ActorOpt{.at = c->hip, .seated = true, .armsFront = 0.12}));
  c->node->add(max->node);
  max->key({.t = 0, .dur = 0, .face = "drive", .pose = "drive", .yaw = -0.3, .wind = 1});
  max->key({.t = 0.24, .dur = 0.08, .face = "spot", .gaze = vec2{0.95, -0.25}});                              // the eyes find the box first...
  max->key({.t = 0.31, .dur = 0.16, .ease = "back", .yaw = 0.48, .tilt = -3});                                // ...then the head follows
  max->key({.t = FLASH + 0.02, .dur = 0.07, .face = "notice", .gaze = vec2{0.5, -0.2}, .yaw = 0.2, .tilt = -5, .lean = -4});
  max->key({.t = BRAKE_AT + 0.04, .dur = 0.12, .lean = 14});                                                   // the brake throws him forward
  max->key({.t = 0.93, .dur = 0.1, .face = "nervous", .gaze = vec2{0.6, 0}, .yaw = 0.1, .tilt = 2, .shake = 1, .squeeze = 1});  // the nerves come while we still look at him from the front
  max->key({.t = 1.02, .dur = 0.2, .lean = 0, .sweat = 1});
  max->key({.t = 1.36, .dur = 0.12, .gaze = vec2{0.35, 0}, .yaw = 0.05});
  max->key({.t = 1.8, .dur = 0.08, .gaze = vec2{-0.5, 0.05}, .shake = 1.7});                                 // a look ahead, down the road
  max->key({.t = 1.93, .dur = 0.08, .gaze = vec2{0.3, 0.05}, .shake = 1.2});
  max->key({.t = FLASH2 + 0.07, .dur = 0.03, .face = "surprised", .gaze = vec2{-0.95, -0.35}, .browR = -26, .shake = 0, .squeeze = 0});   // under shut lids: the eyes change, the brow is still down
  max->key({.t = FLASH2 + 0.07, .dur = 0.12, .ease = "back", .yaw = -0.34, .tilt = 5, .pop = 1});
  max->key({.t = FLASH2 + 0.16, .dur = 0.14, .ease = "back", .browR = 0});                                     // ...and now it goes up
  max->key({.t = FLASH2 + 0.2, .dur = 0.16, .sweat = 0});
  max->key({.t = AGAIN + 0.05, .dur = 0.14, .lean = 6}).key({.t = AGAIN + AGAIN_FOR, .dur = 0.2, .lean = 0});
  max->blink({0.88, FLASH2 + 0.03});
  seatDriver(*max, *c);
  max->live(*w);

  // Life in the street: parked cars at the far kerb, two that roll along, people on the pavement.
  std::vector<Parked> kerb; rng r(11); const char* paint[] = {"#c9ccd6", "#1f4fa8", "#8a1a26", "#16202e", "#2c8a86", "#6d727c", "#d8d4cc"}; const char* kind[] = {"sedan", "estate", "van", "sedan"};
  for (double x = -46; x < 60; x += 6.4) if (r() < 0.62 && (x < 9 || x > 19)) kerb.push_back({x + r() * 0.5, 0, 4.35, 0, paint[(int)(r() * 7)], kind[(int)(r() * 4)]});
  w->add(parked(kerb));
  auto blue = trafficCar("sedan", "#1f4fa8"), white = trafficCar("van", "#d3d6de"); w->add(blue); w->add(white);
  walker(*w, "gus", {5.2, 0.15, 7.4}, {9.1, 0.15, 7.4}, 1.2); walker(*w, "leo", {21, 0.15, 7.6}, {17, 0.15, 7.6}, 1.2); walker(*w, "leo", {-7.5, 0.15, 6.9}, {-4, 0.15, 6.9}, 1.0);
  for (auto p : {walker(*w, "ivy", {-9, 0.15, -7.6}, {-5, 0.15, -7.6}, 1.2), walker(*w, "leo", {-16, 0.15, -8.2}, {-12, 0.15, -8.2}, 1.1)}) p->key({.t = FLASH + 0.1, .dur = 0.08, .face = "surprised"});   // the flash makes them look up

  w->tick([=](double t, World& q) mutable {
    birds.put(t, FLASH);
    blue->pos = {-12.5 + 4.6 * t, 0, 0.25}; white->pos = {-52 + 10 * t, 0, LANE};   // he overtakes the blue one: that is how fast he is
    double x = carX(t); c->put(x, 0, LANE, 0); c->roll(x); c->spinBlur(Car::spinAt((carX(t + 0.01) - carX(t - 0.01)) / 0.02));
    // Weight: the nose dives with the brake, comes back up a little too far, settles. The road keeps the body moving.
    double u = std::max(0., t - BRAKE_AT), hold = smoothstep(0, 0.13, u) * (1 - smoothstep(BRAKE - 0.05, BRAKE + 0.1, u)), v = std::max(0., u - BRAKE), again = smoothstep(0, 0.12, t - AGAIN) * (1 - smoothstep(AGAIN_FOR - 0.05, AGAIN_FOR + 0.12, t - AGAIN)), w2 = std::max(0., t - AGAIN - AGAIN_FOR), dive = 0.115 * hold + 0.045 * again - 0.026 * (w2 > 0 ? std::exp(-7 * w2) * std::sin(15 * w2) : 0) - 0.034 * (v > 0 ? std::exp(-6 * v) * std::sin(15 * v) : 0);
    double bump = 0.0045 * std::sin(x * 2.1) + 0.0025 * std::sin(x * 5.3 + 1) + 0.0045 * smoothstep(1.35, 1.65, t) * (std::sin(12.1 * t) + 0.7 * std::sin(19.7 * t + 1)) * (1 - smoothstep(2.6, 2.95, t));
    c->node->pos.y = std::max(0., bump + 0.003); c->node->rot = quat::axis({1, 0, 0}, 0.005 * std::sin(x * 1.3)) * quat::axis({0, 0, 1}, -dive + bump * 0.4); c->steer(0.03 * std::sin(t * 2.6) + smoothstep(0.86, 1.06, t) * (1 - smoothstep(FLASH2 - 0.04, FLASH2 + 0.1, t)) * (0.034 * std::sin(8.5 * t + 1.2) + 0.012 * std::sin(31 * t)) + 0.06 * std::exp(-30 * (t - FLASH - 0.12) * (t - FLASH - 0.12))); c->brakelights(std::max(hold, again));
    double k = flashAt(t, FLASH), k2 = flashAt(t, FLASH2); box->flash(k); box2->flash(k2); q.flash = 0.30 * k + 0.16 * k2; q.look.expo = 1 + 0.55 * k2;
    q.lamps.clear(); if (k > 0) q.lamps.push_back({box->node->pos + box->node->rot * (box->lens + vec3{0.9, 0, 0.35}), {0.9, 0.95, 1}, 7 * k, 9}); if (k2 > 0) q.lamps.push_back({{x + 1.2, 1.35, LANE + 1.5}, {0.9, 0.95, 1}, 5 * k2, 5});
    double close = smoothstep(SWING + 0.05, LAND - 0.05, t); q.look.face.cast = close < 0.5 ? "#cfd6f0" : "#dcd6ea"; q.look.hazeLen = lerp(75, 38, close); q.look.hazeFrom = lerp(25, 0, close); q.look.hazeThin = lerp(0.5, 0, close);   // a veil of light behind him in the close shot: his face stays the clearest thing
    double wide = 1 - smoothstep(0.2, 0.7, t); q.nearShadow.at = {x + 4 * wide, 0.5, LANE - 1 * wide}; q.nearShadow.size = track({{0.2, 27}, {0.65, 18}, {1.24, 7}}, t);  // tighter as we get closer: finer shadow edges
    q.farShadow.at = {x + 6, 0, 0};
  });
  w->lateTick([=](double t, World& q) { burst->show(flashAt(t, FLASH), box->node->pos + box->node->rot * box->lens, 1.5, q, 0.12); burst2->show(flashAt(t, FLASH2), box2->node->pos + box2->node->rot * box2->lens, 3.4, q, 0.1);
    glint->show(0.9 * smoothstep(0.08, 0.2, t) * (1 - smoothstep(0.5, 0.65, t)) + 0.8 * smoothstep(0.98, 1.04, t) * (1 - smoothstep(1.16, 1.24, t)), c->node->matrix().point(c->sparkle), 0.32, q, 0.2 * t); });

  // Camera. It stands by the kerb until the car is on top of it, then swings round the pillar and settles in the open window.
  w->camera = [](double t, Camera& cam) {
    double x = carX(t), side = track({{SWING, 0}, {LAND, 1}}, t);
    auto softMax = [](double a, double b, double k) { double h = clamp(0.5 + 0.5 * (a - b) / k); return lerp(b, a, h) + k * h * (1 - h); };  // the car seems to push the camera along
    vec3 stand{softMax(4.8 - 0.25 * t, x + 2.75, 0.5), 1.72, track({{-0.25, -4.86}, {0.2, -4.65}, {FLASH, -3.95}}, t)}, standLook = stand + vec3{-5, track({{-0.3, 0.22}, {FLASH, -0.35}}, t), track({{-0.25, -0.2}, {0.2, -0.4}, {0.55, -0.62}, {FLASH, -0.66}}, t)};
    vec3 ride{x + track({{SWING, 2.75}, {LAND, 0.40}, {3, 0.36}}, t), track({{SWING, 1.72}, {1.22, 1.62}, {LAND + 0.03, 1.40}, {3, 1.37}}, t), LANE + track({{SWING, -0.6}, {1.22, -1.8}, {LAND + 0.05, -1.17}, {3, -1.12}}, t)}, rideLook{x + track({{SWING, -1}, {1.29, 0.0}, {LAND + 0.03, 0.12}, {3, 0.105}}, t), 1.06, LANE - 0.33};
    cam.pos = mix(stand, ride, side); vec3 a = normalize(standLook - stand), b = normalize(rideLook - ride); cam.lookAt(cam.pos + normalize(mix(a, b, side)), track({{0, 0}, {0.76, 0.03}, {1.34, -0.05}, {3, -0.02}}, t)); cam.fov = lerp(73, 75, side);
  };
  return film;
}
