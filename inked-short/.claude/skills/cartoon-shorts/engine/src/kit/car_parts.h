// Inside the car kit: the body as a smooth surface you can stick parts on, and the builders shared by car.cpp, car_body.cpp and cabin.cpp.
// Car space in metres: nose toward +x, y up, driver on the left (-z), wheels stand on y = 0.
#pragma once
#include "car.h"

namespace rk::carkit {
/** Numbers that make one body type. */
struct BodyShape {
  double L = 4.95, W = 1.9, sill = 0.2;            // length, width, underside of the body
  double wx[2] = {1.5, -1.42}, r = 0.345, arch = 0.402;  // wheel positions (front, rear), wheel radius, arch radius
  double front = 0.62, rear = 0.5;                  // how long the rounded nose and tail are
  std::vector<vec2> top;                            // side silhouette without the glasshouse: bonnet, belt line, boot (x falling)
  double roof = 1.445, crown = 0.055;               // height of the roof edge; how much the middle bulges above it
  double xf0 = 1.2, xf1 = 0.45, xr0 = -1.85, xr1 = -0.75;  // windscreen and rear window in the middle of the car: at the belt (0) and at the roof (1)
  double hw0 = 0.812, hw1 = 0.615;                  // half width of the glasshouse at belt and roof
  double sweepF[2] = {0.24, 0.14}, sweepR[2] = {0.2, 0.1};  // how far the screens curve back at their corners
  double bp0 = -0.55, bp1 = -0.38;                  // B-pillar at belt and roof
  std::vector<vec2> side;                           // rear side windows, in glasshouse stations (3 = B-pillar, 5 = rear corner)
  double doorF = 0.98; bool four = false, pickupBed = false;
  double noseTop() const { return top.front().y; }
  double tailTop() const { return top.back().y; }
  double topAt(double x) const;
};
const BodyShape& shapeOf(const std::string& type);      // coupe sedan estate van

/** The painted lower body as one surface S(q, v): q runs from tail (0) to nose (3), v from the sill (0) over the shoulder to the middle of the bonnet (15). */
struct Skin {
  BodyShape B; std::vector<double> arcQ[2];              // plan length from the middle of the tail / nose -> station
  explicit Skin(const BodyShape& b);
  static constexpr double BELT = 10, TOP = 15;
  struct Station { double x, w, lip, s; int end; };
  Station station(double q) const;
  vec3 at(double q, double v, int side) const;
  double qOfX(double x) const;                       // station whose cross-section stands at x
  double vOfY(double q, double y) const;
  /** Point on the nose (end +1) or tail (-1): u = metres round the outline from the middle (positive = the car's right, z > 0), y = height, off = metres above the paint. */
  vec3 wrap(int end, double u, double y, double off = 0) const;
  vec3 wrapNormal(int end, double u, double y) const;
  /** Point on the flank at x, y; side +1 = car's right, -1 = driver's side. */
  vec3 flank(double x, double y, int side, double off = 0) const;
  vec3 flankNormal(double x, double y, int side) const;
  /** Point on the bonnet or boot lid. */
  vec3 deck(double x, double z, double off = 0) const;
 private:
  vec3 wrapRaw(int end, double u, double y) const; vec3 deckRaw(double x, double z) const;
};

/** Windows, pillars and roof. Stations run round the car: 0 windscreen middle, 1 its corner, 3 B-pillar, 5 rear corner, 6 rear window middle, 6..12 back along the driver's side. v: 0 belt, 1 roof edge. */
struct House {
  BodyShape B;
  vec3 edge(int row, double s) const;
  vec3 at(double s, double v, double off = 0) const;
  vec3 normal(double s, double v) const;
  struct Opening { double a, b, r, v0, v1; double lo(double s) const, hi(double s) const; };
  std::vector<Opening> openings() const;             // 0 windscreen, 1 rear window, then right side front to back, then left side front to back
  std::vector<double> half(bool low) const;          // sample stations 0..6, dense at window corners
};

/** Collects shapes by material: every material becomes one mesh, so a whole car is a few draw calls. */
struct Bag {
  std::vector<std::pair<Mat, Geo>> parts;
  void add(Geo g, Mat m);
  void add(Geo g, Mat m, const mat4& place) { auto c = std::make_shared<Geometry>(*g); c->apply(place); add(c, m); }  // a copy: the same shape is often set down several times
  void box(vec3 size, vec3 centre, Mat m, double r = 0, vec3 rot = {});
  N node(bool cast = true) const;
};
/** Turn every triangle so that it faces away from the car's middle line. */
Geo outward(Geo g, double y = 0.5);
/** Flat strip lying on a surface: p = points, n = surface normals. */
Geo ribbon(const std::vector<vec3>& p, const std::vector<vec3>& n, double width, double off = 0.0008, bool closed = false);
/** Lines that swell and taper, like ink from a pen: the width (or radius) is a function of the way along the line, 0..1. */
using Pen = std::function<double(double)>;
Geo penRibbon(const std::vector<vec3>& p, const std::vector<vec3>& n, const Pen& width, double off);
Geo penTube(const std::vector<vec3>& p, const Pen& radius, int seg = 8, bool closed = false);
inline Pen taper(double w, double ends = 0.25) { return [=](double u) { return w * (ends + (1 - ends) * std::pow(std::max(0., std::sin(PI * u)), 0.6)); }; }
mat4 frame(vec3 p, vec3 x, vec3 y, vec3 z);          // place something with its own axes

struct Mats { Mat paint, black, rubber, gloss, seam, chrome, dim, hex, hexBack, led, ledDim, amber, red, redDark, lens, plate, rearPlate, cover, lining, mirror, blink, edge, glassEdge, shine, gap, ink, gleam, gleamSoft, bead; };
Mats bodyMats(const CarOpt& o);
/** Paint panels, pillars, roof, lamps, grille, seams, mirrors. detail 0 = distant traffic, 1 = near traffic, 2 = hero. */
void buildBody(const BodyShape& B, const Mats& m, int detail, Bag& bag);
/** Panes, front to back. hero: the driver's window can be left out. */
N buildGlass(const BodyShape& B, bool openDriver, bool dark);
/** One wheel, outer face toward +z, middle at the origin. */
void buildWheel(double r, int detail, Bag& bag);
/** The hero's wheel in three bags: what turns and looks the same at any angle, the brake calliper that stays put, and the spokes, which fade into a smear at speed. */
struct WheelBags { Bag turning, still, spokes; };
void buildWheel(double r, int detail, WheelBags& w, Mat alloy, Mat dark);
/** A spinning wheel as the eye sees it: a see-through ring, as dense at every radius as the spokes are there. */
Geo smearGeo(double r);
Tex smearTex();
/** Where the driver sits: hip, and the middle of the face. The face is 0.36-0.42 m across; chin just above the door, hair just under the roof. */
inline const vec3 SEAT_HIP{0.0, 0.665, -0.40}, HEAD_AT{0.02, 1.17, -0.40};
struct CabinParts { N node, steering; };
CabinParts buildCabin(const BodyShape& B, const CarOpt& o);
Tex plateTex(const std::string& text);
}  // namespace rk::carkit
