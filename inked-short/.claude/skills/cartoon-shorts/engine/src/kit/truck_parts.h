// Inside the pickup: the folded shape as a handful of flat planes, and the builders shared by truck.cpp, truck_body.cpp and truck_cabin.cpp.
// Truck space in metres: nose toward +x, y up, driver on the left (-z), wheels stand on y = 0. `side` is +1 on the right, -1 on the driver's side.
#pragma once
#include "car_parts.h"
#include "truck.h"

namespace rk::truckkit {
using namespace carkit;
// Side view. The whole silhouette is five straight lines: nose, bonnet + windscreen in one, short flat roof, fastback + bed cover in one, tail.
constexpr double PEAK_X = 0.30, PEAK_Y = 1.77, BACK_X = -0.65, BACK_Y = 1.74;   // front and rear end of the flat roof
constexpr double CORNER_X = 2.42, NOSE_X = 2.72, NOSE_HW = 0.62, TAIL_X = -2.62; // the nose is cut off at the corners: middle part 1.24 m wide, then a facet back to the side
constexpr double SHOULDER_Z = 0.86, FOLD_Z = 1.0, SILL = 0.54, FOLD_DROP = 0.17; // half widths of the shoulder and of the widest crease; lower edge of the steel; how far the crease lies under the shoulder
constexpr double DOOR0 = -0.56, DOOR1 = 1.02, FRAME = 0.04;                     // the doors from back to front, thickness of the window frames
constexpr double WHEEL_X[2] = {1.72, -1.66}, WHEEL_R = 0.44, WHEEL_Z = 0.80;    // middle of the tyre is 80 cm out
constexpr double SEAT_Z = 0.42, LIFT = 0.27;                                    // the driver sits 27 cm higher than in the yellow car, everything round him keeps its distance to him

inline double shoulder(double x) { return 1.097 - 0.047 * x; }                  // bottom of the windows: falls toward the nose
inline double fold(double x) { return shoulder(x) - FOLD_DROP; }
inline double frontTop(double x) { return PEAK_Y - (PEAK_Y - shoulder(CORNER_X)) / (CORNER_X - PEAK_X) * (x - PEAK_X); }  // runs exactly into the shoulder at the corner of the nose
inline double rearTop(double x) { return BACK_Y + (BACK_Y - 1.235) / (BACK_X - TAIL_X) * (x - BACK_X); }
inline double topY(double x) { return x > PEAK_X ? frontTop(x) : x > BACK_X ? lerp(BACK_Y, PEAK_Y, (x - BACK_X) / (PEAK_X - BACK_X)) : rearTop(x); }
/** Half width of the body at a point of the side view. Three planes: leaning in under the crease, leaning in over it, and the windows. */
inline double sideZ(double x, double y) { double f = fold(x), s = shoulder(x); return y < f ? FOLD_Z - 0.12 * (f - y) : y < s ? FOLD_Z - (FOLD_Z - SHOULDER_Z) / FOLD_DROP * (y - f) : SHOULDER_Z - 0.35 * (y - s); }
inline vec3 onSide(double x, double y, int side, double off = 0) { double z = sideZ(x, y), e = 0.002, dz = (sideZ(x, y + e) - sideZ(x, y - e)) / (2 * e); vec3 n = normalize({0, -dz, 1}); return {x, y + n.y * off, side * (z + n.z * off)}; }
inline vec3 sideNormal(double x, double y, int side) { double e = 0.002, dz = (sideZ(x, y + e) - sideZ(x, y - e)) / (2 * e); return normalize({0, -dz, (double)side}); }
/** Point on the top: z across the truck. */
inline vec3 onTop(double x, double z, double off = 0) { double e = 0.002; vec3 n = normalize({topY(x - e) - topY(x + e), 2 * e, 0}); return vec3{x, topY(x), z} + n * off; }
inline double railZ(double x) { return sideZ(x, topY(x)); }                     // where the top meets the side

/** A flat outline (with holes) laid onto a plane: the outer sheet, the inner sheet and the walls of the holes. at(u, v, depth) places it. */
struct Sheet { Geo outer, inner, reveal; };
Sheet sheet(const rk::Shape& s, const std::function<vec3(double, double, double)>& at, vec3 out, double thick);
/** Turn all triangles of a flat part so that they face `out`, one normal for all. */
Geo facing(Geo g, vec3 out);

struct Steel { Mat low, high, house, rail, top, roof, rear, nose; };                  // one painting per kind of panel
struct TruckMats { Steel s; Mat ink, black, clad, rubber, gloss, trim, edge, gleam, tyre, alloy, hole, smear, barrel, disc, red, lamp, tail, bar, plate, strip; };
TruckMats truckMats(const TruckOpt& o, Tex bar);
struct TruckBody { Bag fixed, door; };
void buildTruckBody(const TruckMats& m, TruckBody& b);
N truckGlass(N& windscreen, N& driver);
void truckWheel(const TruckMats& m, WheelBags& w);
Geo truckSmear();
constexpr int BAR_W = 512;
void drawBar(Canvas& c, double k);

struct TruckCabin { Bag fixed, door, bezel; N steering; mat4 panel; };
TruckCabin buildTruckCabin();
constexpr double WHEEL_RIM = 0.2; inline const vec3 COLUMN{0.385, 0.815 + LIFT, -SEAT_Z};
constexpr int PANEL_PX = 1080, PANEL_PY = 1440;
/** Middle of a button on the panel picture, in pixels. */
vec2 panelButton(int i);
void drawPanel(Canvas& c, double t, int pressed, double charge, int armed);
}  // namespace rk::truckkit
