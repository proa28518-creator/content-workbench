// Props, sets and cartoon FX for "The Exploding Trousers" (pants.cpp).
// Everything here is our own: the engine in .claude/skills/cartoon-shorts/engine is never edited.
#pragma once
#include "kit.h"

namespace pants {
using namespace rk;

// ---------------------------------------------------------------- little helpers
std::shared_ptr<Actor> addActor(World& w, const std::string& who, vec3 at, double base, double turn = 0.75);
N signPost(const std::string& text, double w, double h, vec3 at, double yaw = 0, const std::string& bg = "#f0e2c0", const std::string& fg = "#2a2018", double fontPx = 0.62);
N woodCrate(vec3 centre, vec3 size, const std::string& col = "#9a744a");

// ---------------------------------------------------------------- sets
std::shared_ptr<World> parlour();
std::shared_ptr<World> field(const std::string& mode = "day", double density = 1.0);   // mode: day | golden | dusk
std::shared_ptr<World> yard();
std::shared_ptr<World> dairy();
std::shared_ptr<World> office(bool emptyShelf = false);

// ---------------------------------------------------------------- props
Tex trousersTex(bool torn = false, bool singed = false, bool sulphur = false);
Mat trousersMat(bool torn = false, bool singed = false, double emit = 0, bool sulphur = false);
N trousersNode(double w = 0.74, double h = 1.12, bool torn = false, bool singed = false, double emit = 0, bool sulphur = false);
N bottleNode(double h = 0.34, const std::string& label = "WEEDKILLER");
N churnNode(double h = 0.72);
N sprayerTankNode();
N flowerNode(vec3 at, double s = 1.0);
N yellowBottle(double h = 0.3);
N cowNode(bool sick = true);

// ---------------------------------------------------------------- FX
/** Falling spray droplets or rising steam wisps: a handful of tiny meshes, pure function of t. */
struct Droplets {
  std::vector<N> nodes;
  std::vector<vec3> base;      // x, unused y, z
  std::vector<double> phase, size;
  double top = 2.4, bottom = 0.0, speed = 2.2, swirl = 0.04;
  bool rise = false, grow = false;
  std::string col = "#d8ecff";
  void init(World& w, int n, vec3 lo, vec3 hi, double speed_, double size_, const std::string& col_, double opacity, bool rise_ = false, double seed = 1, bool grow_ = false);
  void show(double t) const;
};
/** A blast: expanding fireballs, rolling smoke, a bright flash, camera kick helper. */
struct Fireball {
  std::vector<N> fire, smoke;
  std::vector<vec3> dir;
  std::vector<double> r0, delay;
  vec3 at;
  void init(World& w, vec3 at_, double seed = 3);
  void show(double t, double hit) const;
};

}  // namespace pants
