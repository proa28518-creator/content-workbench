// Speed and pressure you can see: a shockwave over the road, dust from the wheels, things that whirl away, streaks past a window, a kicked camera.
// Everything is a pure function of the time: any frame can be drawn on its own, in any order.
//   auto wave = w->keep(std::make_shared<Shockwave>(ShockOpt{.at = {0, 0, -2}, .start = 0.55}));   w->add(wave->node);
//   w->lateTick([=](double t, World& q) { wave->show(t, q); });      // lateTick: the camera is already placed
#pragma once
#include "../rk/scene.h"

namespace rk {
/** The blast. It races out fast and slows down: `size` is the radius it would reach in the end, `speed` how fast it starts (metres a second). */
struct ShockOpt {
  vec3 at; double start = 0;                 // where on the ground and when
  double speed = 38, size = 24;
  double height = 1.7;                       // how high the curved front of pressed air stands
  double strength = 1; std::string col = "#fffdf4";
};
struct Shockwave {
  N node; ShockOpt o;
  explicit Shockwave(ShockOpt o = {});
  void show(double t, const World& w);
  double radius(double t) const;             // of the front, in metres (0 before the start)
  double reaches(vec3 p) const;              // the second at which the front gets to this point (1e9 = never). Hand it to people, papers, pigeons
  vec3 away(vec3 p) const;                   // which way it throws something standing there: level, length 1
  double force(vec3 p) const;                // 1 near the middle, less further out: how hard it hits there
 private:
  struct Impl; std::shared_ptr<Impl> I;
};

/** Rolling dust behind wheels. `path` gives the place on the ground between the rear wheels at a time; dust is made while from <= t <= to. */
struct DustOpt {
  std::function<vec3(double)> path; double from = 0, to = 1;
  double track = 1.6;                        // distance between left and right wheel
  double size = 1, amount = 1, life = 1.8;   // size of the clouds, how many, how many seconds one lives
  double rise = 1;                           // how high they climb
  std::string col = "#f4ead9"; double opacity = 0.9, seed = 1;
  double blown = 1e9;                        // the second at which a blast tears the dust apart: it is gone about half a second later, and the people behind it can be seen
};
struct DustTrail {
  N node; DustOpt o;
  explicit DustTrail(DustOpt o);
  void show(double t, const World& w);       // in a lateTick: the clouds turn to the lens
 private:
  struct Impl; std::shared_ptr<Impl> I;
};

/** Papers, leaves and cups lie about, hats sit on heads; when the front of `wave` gets to them they whirl away, tumble, float down and lie still again. */
struct DebrisOpt {
  vec3 at; vec2 half{9, 8};                  // they lie in this rectangle round `at` (metres along x and z)
  int papers = 34, leaves = 46, cups = 7;
  double power = 1, seed = 1, fall = 1;     // fall: 2 = things come down twice as fast
  std::optional<vec3> lens; int close = 5;   // give the camera position and this many papers and leaves fly close past it
  std::function<double(double x, double z)> ground;  // height of the ground. Default: cityStreet() (road 0, pavements 0.15)
  std::function<bool(double x, double z)> keepOff;   // true where nothing may lie
};
struct Debris {
  N node; DebrisOpt o;
  Debris(DebrisOpt o, const Shockwave& wave);
  /** A hat that sits on a head until the front comes. head(t) = middle of the head in the world. kind: "fedora" "cap" "straw" "beanie". r = radius of the head in metres. */
  Debris& hat(std::function<vec3(double)> head, const std::string& kind = "fedora", const std::string& col = "#8a5a34", double r = 0.28, double turn = 0);
  Debris& hat(vec3 head, const std::string& kind = "fedora", const std::string& col = "#8a5a34", double r = 0.28, double turn = 0);
  /** One more thing at a place of your choice. kind: "paper" "leaf" "cup". */
  Debris& put(const std::string& kind, vec3 at);
  void show(double t, const World& w);
 private:
  struct Impl; std::shared_ptr<Impl> I;
};

/** The street outside a car that is far too fast: city colours stretched into streaks on both sides, over the road and behind the rear window. Car space: nose along +x. */
struct SpeedLinesOpt {
  double side = 2.3, back = 60, front = 6;   // distance of the streaked walls from the middle of the car; how far they run back and forward (metres)
  double low = -0.1, high = 7;               // from the road to the roofs. Above that is sky
  double seed = 1;
};
struct SpeedLines {
  N node; SpeedLinesOpt o;                   // add the node to the CAR's node, so it travels with the car
  explicit SpeedLines(SpeedLinesOpt o = {});
  /** k = 0 the normal street .. 1 all streaks. metres = how far the car has driven. */
  void show(double k, double metres);
 private:
  struct Impl; std::shared_ptr<Impl> I;
};

/** A blow to the camera at one moment and the shaking after it. Add kick(t) to the camera position and roll(t) to its roll. */
struct Kick {
  double at = 0, power = 0.12, fade = 5;     // when, how far (metres), how fast it dies out (per second)
  vec3 push{0, 0.35, 1};                     // the direction of the first shove
  vec3 operator()(double t) const;
  double roll(double t) const;               // radians
};
/** Steady shaking inside a racing car: k = 0 none .. 1 rough. */
vec3 rumble(double t, double k = 1);
}  // namespace rk
