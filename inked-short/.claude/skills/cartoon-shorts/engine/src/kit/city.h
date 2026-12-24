// City kit: buildings, shop fronts, pavements, road markings, trees, lamps, signs, traffic lights, speed camera.
#pragma once
#include "../rk/scene.h"

namespace rk {
/** Wall in the XY plane, front face at z, with rectangular holes {x0, y0, x1, y1}. */
N wall(double x0, double x1, double y0, double y1, double z, const std::vector<std::array<double, 4>>& holes, double depth, Mat m);
struct TreeOpt { double h = 5; std::string col = "#ffffff"; double seed = 1; double detail = 1; /* 1 = close to the lens, 0.4 = down the street */ };  // col tints the painted leaves
N tree(vec3 at, TreeOpt o = {});
/** Roadside speed camera: grey pole, yellow box with a chequered band, lens, flash windows. */
struct SpeedCamera { N node; N head; Mat flashGlass; void flash(double k); /* 0..1 */ vec3 lens; /* world-relative to node */ };
SpeedCamera speedCamera(double h = 2.45, double turn = 0);  // stands at the origin; lens, flash and red lamp look along local +x, turned by `turn` round the pole (node->rot). Give the turn here, then the heavy outline falls on the shade side. h = middle of the yellow box
N streetLamp(vec3 at, double heading, double h = 7);
N trafficLight(vec3 at, double heading, const std::string& state = "green");
N speedSign(vec3 at, double heading, int limit = 25);
/** The demo street: a straight sunny shopping street along world x. Road centre z = 0, lanes run along +x; pavements both sides. from..to = built length. */
// Street furniture. All stand at `at` (foot), front along local +z, turned by `turn`.
N hydrant(vec3 at, double turn = 0, const std::string& col = "#d8382a");
N litterBin(vec3 at, double turn = 0);
N bench(vec3 at, double turn = 0);
N parkingMeter(vec3 at, double turn = 0);
N letterBox(vec3 at, double turn = 0, const std::string& col = "#2c50b4");
N newsBox(vec3 at, double turn = 0, const std::string& col = "#d8382a");
N planter(vec3 at, double w = 1.6, double turn = 0, double seed = 1);
N menuBoard(vec3 at, double turn = 0, const std::string& a = "SOUP", const std::string& b = "OF THE DAY");
N bollard(vec3 at);
N waterTower(vec3 at, double s = 1);
/** A few pigeons on the pavement: they peck, look round and fly off toward -z one after another once something scares them. Call put(t) every frame. */
struct Pigeons { N node; std::function<void(double t, double scareAt)> move; void put(double t, double scareAt = 1e9) const { move(t, scareAt); } };
Pigeons pigeons(const std::vector<vec3>& feet, double seed = 1);  // feet: where each bird stands

/** Striped shop awning. Back edge on the wall z = 0, from x to x + w at height y. */
struct AwningOpt { double x = 0, y = 3, w = 4, out = 1.25, drop = 0.7, stripe = 0.3; std::string col = "#c8232a", col2 = "#d9d4ca"; };
N awning(const AwningOpt& o);
/** One shop unit of the ground floor. goods: 0 bakery, 1 books, 2 flowers, 3 clothes, 4 records, 5 tools. icon on the hanging sign: 0 none, 1 cup, 2 book, 3 flower, 4 button, 5 record, 6 spanner. */
struct Shop { double w = 5; std::string name; std::string body = "#23402f", ink = "#f3e6c4", awning = "#c8232a"; int goods = 0, icon = 0; bool doorRight = false; std::string font = "ArchivoBlack-Regular"; };
/** A brick front in the XY plane, facing +z, from (0, 0) to (w, height()). Shops along the ground floor when `shops` is not empty. */
struct FrontOpt {
  double w = 16; int floors = 3; std::string brick = "#9c4a36", trim = "#d9cda9"; double seed = 1;
  int windows = 0;       // 0 arched with stone hoods, 1 flat stone lintels with keystone, 2 wide pairs, 3 plain
  int top = 0;           // 0 deep cornice on brackets, 1 stepped cornice with dentils, 2 parapet with a raised middle
  bool pilasters = false, quoins = false, belts = true, fireEscape = false;
  double bay = 2.9, ground = 4.0, floorH = 3.4; std::vector<Shop> shops; bool detail = true;  // false: leaves out the goods in the windows (houses far down the street)
  double height() const { return ground + floors * floorH + 0.9; }  // floors = storeys above the shops, 0 = a low shop
};
N front(const FrontOpt& o);
/** Whole building: fronts on the street side and, when asked, on the two ends; roof with clutter. Street side faces +z, corner at the origin, depth goes to -z. */
struct BuildingOpt { FrontOpt f; double depth = 16; bool left = false, right = false, back = false; int roof = 1; };
N building(const BuildingOpt& o);
/** Glass and stone tower for the skyline. kind: 0 blue glass, 1 dark mullions, 2 stone grid, 3 white floor bands. */
N tower(vec3 at, double w, double d, double h, int kind = 0, int top = 0);

// The ground. The road surface is y = 0, pavement top y = 0.15.
constexpr double WALK_Y = 0.15;
N asphalt(double x0, double z0, double x1, double z1, double y = 0);
/** Pavement block with rounded corners and a stone kerb all round. */
N pavement(double x0, double z0, double x1, double z1, double corner = 2.5);
/** Worn road paint: a line from a to b (x, z), or dashes of len with gaps. */
N roadLine(vec2 a, vec2 b, double w = 0.13, const std::string& col = "#f2eee4", double len = 0, double gap = 0);
N zebra(double x0, double x1, double z0, double z1);  // bars run along x
N manhole(double x, double z, double r = 0.4);

/** Where the demo's speed camera belongs on cityStreet(): foot on the -z pavement, kept free of other things. */
constexpr double SPEED_CAMERA_X = 0, SPEED_CAMERA_Z = -6.15;
struct StreetOpt { double from = -60, to = 160; double road = 11; double walk = 4.2; int seed = 3; };
N cityStreet(const StreetOpt& o = {});
}  // namespace rk
