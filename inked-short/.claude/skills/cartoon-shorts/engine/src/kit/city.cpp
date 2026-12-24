// The demo street: a sunny one-way shopping street along world x. The +z side is the backdrop (shops in the sun);
// the -z side stays low between x = -30 and 45 (one-storey shops, then a small square), so road and fronts lie in the light.
#include "city_parts.h"

namespace rk {
using namespace city;
namespace {
struct Lot { double w; FrontOpt f; int roof = 1; };
const char* const ROUND_FONT = "Arimo-Bold"; const char* const TALL = "Anton-Regular"; const char* const NARROW = "ArchivoNarrow-Bold";

/** Row of buildings filling from x0 on, fronts at z = face, looking to -z (side +1) or +z (side -1). */
void row(N out, double x0, double face, int side, const std::vector<Lot>& lots, double depth) {
  double x = x0; int n = (int)lots.size();
  for (int i = 0; i < n; i++) {
    BuildingOpt b; b.f = lots[i].f; b.f.w = lots[i].w; b.depth = depth; b.roof = lots[i].roof; bool first = i == 0, last = i == n - 1;
    // the row on the +z side is mirrored: a building's own left is toward +x
    b.left = side > 0 ? last : first; b.right = side > 0 ? first : last; N g = building(b);
    out->add(side > 0 ? place(g, {x + lots[i].w, WALK_Y, face}, PI) : place(g, {x, WALK_Y, face}, 0)); x += lots[i].w;
  }
}
std::vector<Lot> heroRow() {
  Shop bakery{.w = 6, .name = "MAPLE & RYE", .body = "#7c2f28", .ink = "#f6e3b4", .awning = "#b8242a", .goods = 0, .icon = 1}, books{.w = 6, .name = "PAGE TURNER", .body = "#1f3d33", .ink = "#f2d583", .awning = "#1f6a4c", .goods = 1, .icon = 2, .doorRight = true};
  Shop flowers{.w = 7, .name = "FERN & FIG", .body = "#eadfc8", .ink = "#2f5a34", .awning = "#4a8f3a", .goods = 2, .icon = 3}, sock{.w = 7, .name = "LUCKY SOCK", .body = "#223a66", .ink = "#f7e7c0", .awning = "#2b62b4", .goods = 3, .icon = 4, .doorRight = true};
  Shop records{.w = 8, .name = "SPIN CITY", .body = "#2a2430", .ink = "#ffb52e", .awning = "#e08a1c", .goods = 4, .icon = 5}, tools{.w = 8, .name = "GUS & SON HARDWARE", .body = "#8a1f22", .ink = "#f6efe0", .awning = "#a81e22", .goods = 5, .icon = 6, .doorRight = true};
  Shop noodle{.w = 7, .name = "WET NOODLE", .body = "#d9a520", .ink = "#3a1a16", .awning = "#c8232a", .goods = 0, .icon = 1}, tailor{.w = 7, .name = "BUTTON BROS.", .body = "#3b4a3a", .ink = "#f0e2ba", .awning = "#5b7a2c", .goods = 3, .icon = 4, .doorRight = true};
  Shop coffee{.w = 6, .name = "SLOW DRIP", .body = "#4a2f26", .ink = "#f3dcb0", .awning = "#7a3f22", .goods = 0, .icon = 1}, toys{.w = 6, .name = "TIN ROBOT TOYS", .body = "#1f5a78", .ink = "#ffe07a", .awning = "#1f7fa8", .goods = 5}, plants{.w = 6, .name = "MISS MOSS", .body = "#33523a", .ink = "#eaf0c8", .awning = "#3f8a4c", .goods = 2, .icon = 3};
  Shop vinyl{.w = 7, .name = "HAPPY MOP LAUNDRY", .body = "#dfe6ea", .ink = "#1f4f8a", .awning = "#2b7fc4", .goods = 3}, cheese{.w = 7, .name = "BIG CHEESE DELI", .body = "#e2b23a", .ink = "#5a1c18", .awning = "#d2402f", .goods = 0, .doorRight = true}, lamps{.w = 7, .name = "LIGHT & BRIGHT", .body = "#3a2f4a", .ink = "#ffe9a8", .awning = "#6a4a9a", .goods = 5};
  for (Shop* s : {&noodle, &tools, &toys}) s->font = TALL;
  for (Shop* s : {&tailor, &vinyl}) s->font = NARROW;
  for (Shop* s : {&flowers, &coffee, &plants}) s->font = ROUND_FONT;
  std::vector<Lot> v;  // from x = -39 to 61
  v.push_back({15, {.floors = 3, .brick = "#74453a", .trim = "#cfc4a4", .seed = 1, .windows = 0, .top = 0, .shops = {vinyl, cheese}}});
  v.push_back({12, {.floors = 2, .brick = "#b7a988", .trim = "#d8ceb0", .seed = 2, .windows = 1, .top = 2, .quoins = true, .shops = {coffee, toys}}});
  v.push_back({14, {.floors = 3, .brick = "#96603e", .trim = "#dccfa8", .seed = 3, .windows = 0, .top = 0, .shops = {bakery, books}}, 2});
  v.push_back({14, {.floors = 4, .brick = "#6b362f", .trim = "#d6c9a6", .seed = 4, .windows = 1, .top = 1, .fireEscape = true, .shops = {flowers, sock}}});
  v.push_back({16, {.floors = 2, .brick = "#c2b28e", .trim = "#e0d6bc", .seed = 5, .windows = 2, .top = 2, .pilasters = true, .bay = 3.3, .shops = {records, tools}}});
  v.push_back({14, {.floors = 3, .brick = "#6f8f78", .trim = "#dcd3b8", .seed = 6, .windows = 1, .top = 0, .quoins = true, .shops = {noodle, tailor}}, 2});
  v.push_back({15, {.floors = 4, .brick = "#6b3f42", .trim = "#c9bda4", .seed = 7, .windows = 0, .top = 1, .shops = {plants, lamps}}});
  return v;
}
/** Ordinary blocks with shops, storeys above the shops between minF and maxF. ground = height of the shop floor. */
std::vector<Lot> plainRow(double len, int seed, int minF, int maxF, double ground = 4.0) {
  static const char* br[] = {"#74453a", "#96603e", "#b7a988", "#5f3a3d", "#97714f", "#7f8a86", "#7f4133", "#c2b28e"}; static const char* aw[] = {"#b8242a", "#1f6a4c", "#2b62b4", "#e08a1c", "#4a8f3a", "#6a4a9a"}; static const char* names[] = {"PRIME CUTS", "SHOE REPAIR", "OPTICIAN", "PHARMACY", "TRAVEL", "BARBER", "PIZZA", "KEYS CUT", "FLOOR & TILE", "CAMERA SHOP"};
  rng r(seed * 71 + 3); std::vector<Lot> v; int last = -1, name = (int)(r() * 10); double x = 0;
  while (x < len - 1) {
    double w = std::min(len - x, 12 + std::floor(r() * 4) * 2); if (len - x - w < 9) w = len - x; int c; do c = (int)(r() * 8); while (c == last); last = c;
    Lot l{w, {.floors = minF + (int)(r() * (maxF - minF + 1)), .brick = br[c], .trim = c % 2 ? "#d8ceb0" : "#cfc4a4", .seed = std::floor(r() * 90), .windows = (int)(r() * 4), .top = (int)(r() * 2), .ground = ground, .detail = false}};
    for (int i = 0, n = std::max(1, (int)std::round(w / 7)); i < n; i++) l.f.shops.push_back({.w = 7, .name = names[name++ % 10], .body = r() < 0.5 ? "#23303a" : "#4a2a26", .awning = aw[(int)(r() * 6)], .goods = (int)(r() * 6), .doorRight = r() < 0.5});
    v.push_back(l); x += w;
  }
  return v;
}
/** Iron grate round a trunk. */
N treePit(double x, double z) { return group({slab({x - 0.62, WALK_Y - 0.01, z - 0.62}, {x + 0.62, WALK_Y + 0.006, z + 0.62}, flat("#3a2f2a")), slab({x - 0.66, WALK_Y, z - 0.66}, {x + 0.66, WALK_Y + 0.004, z + 0.66}, surf("#4c4a52", {.pattern = Pat::Grate, .w = 0.07, .h = 0.33}))}); }
/** Dark film on the road: two faint tyre tracks. One picture stretched over 40 m of lane. */
N laneWear(double x0, double x1, double z, double w) {
  static Tex t = tex(2048, 256, [](Canvas& c) {
    for (double v : {0.24, 0.76}) { auto g = c.createLinearGradient(0, (v - 0.13) * 256, 0, (v + 0.13) * 256); g.addColorStop(0, "rgba(24,16,16,0)"); g.addColorStop(0.5, "rgba(24,16,16,.09)"); g.addColorStop(1, "rgba(24,16,16,0)"); c.fillStyle(g); c.fillRect(0, 0, 2048, 256); }
  }, true);
  Geo g = geometry(); double y = 0.0015; quadUV(*g, {x0, y, z + w / 2}, {x1, y, z + w / 2}, {x1, y, z - w / 2}, {x0, y, z - w / 2}, {x0 / 40, 0}, {x1 / 40, 1}); N m = mesh(g, surf("#ffffff", {.pattern = Pat::None, .map = t, .blend = Blend::Alpha, .depthWrite = false, .offset = -1, .key = "wear"})); m->cast = false; m->order = 1; return m;
}
/** Square repair in newer, darker tarmac with a sealed edge. */
N patch(double x0, double z0, double x1, double z1) {
  Geo a = geometry(), b = geometry(); double y = 0.002, e = 0.011; auto flatQuad = [](Geometry& g, double p, double q, double s, double t, double h) { quadUV(g, {p, h, t}, {s, h, t}, {s, h, q}, {p, h, q}); };
  flatQuad(*a, x0, z0, x1, z1, y); flatQuad(*b, x0 - e, z0 - e, x1 + e, z0 + e, y + 0.0005); flatQuad(*b, x0 - e, z1 - e, x1 + e, z1 + e, y + 0.0005); flatQuad(*b, x0 - e, z0, x0 + e, z1, y + 0.0005); flatQuad(*b, x1 - e, z0, x1 + e, z1, y + 0.0005);
  N m = mesh(a, surf("#4f554c", {.pattern = Pat::Asphalt, .offset = -2, .key = "patch"})), k = mesh(b, surf("#2d282a", {.pattern = Pat::None, .offset = -3})); m->cast = k->cast = false; return group({m, k});
}
N drain(double x, double z) { return group({slab({x - 0.36, -0.02, z - 0.2}, {x + 0.36, 0.004, z + 0.2}, flat("#151317")), slab({x - 0.40, -0.02, z - 0.24}, {x + 0.40, 0.006, z + 0.24}, surf("#35352f", {.pattern = Pat::Grate, .w = 0.075, .h = 0.4}))}); }

const double CA = -44, CB = 66, HC = 5;  // cross streets (centre x) and their half width

void ground(N s, double K) {
  s->add(asphalt(-260, -K - 0.3, 320, K + 0.3)); for (double c : {CA, CB}) { s->add(asphalt(c - HC - 0.3, -180, c + HC + 0.3, -K - 0.3)); s->add(asphalt(c - HC - 0.3, K + 0.3, c + HC + 0.3, 180)); }
  const double part[3][2] = {{CA + HC, CB - HC}, {-240, CA - HC}, {CB + HC, 300}};
  for (auto& q : part) {
    s->add(pavement(q[0], K, q[1], 60)); s->add(pavement(q[0], -60, q[1], -K)); double a = q[0] + 4, b = q[1] - 4;  // two lanes, a yellow line along the -z kerb, parking bays on the +z side
    s->add(roadLine({a, -0.75}, {b, -0.75}, 0.17, "#f2eee4", 3, 3)); s->add(roadLine({a, -K + 0.55}, {b, -K + 0.55}, 0.15, KERB_YELLOW)); s->add(roadLine({a, 3.2}, {b, 3.2}, 0.12)); for (double x = a; x < b; x += 6.2) s->add(roadLine({x, 3.2}, {x, K - 0.15}, 0.11)); s->add(laneWear(a - 4, b + 4, -3.0, 3.4)); s->add(laneWear(a - 4, b + 4, 1.3, 3.4));
  }
  for (double c : {CA, CB}) {
    for (int k : {-1, 1}) { double x = c + k * (HC + 1.9); s->add(zebra(x - 1.3, x + 1.3, -K + 0.4, K - 0.3)); N zb = zebra(-1.3, 1.3, -HC + 0.4, HC - 0.3); s->add(place(zb, {c, 0, k * (K + 1.9)}, PI / 2)); }
    s->add(roadLine({c - HC - 4.0, -K + 0.3}, {c - HC - 4.0, 3.2}, 0.34));  // stop line
  }
  for (auto [x, z] : {std::pair{-20.0, 1.6}, {0.55, -3.9}, {8.0, 1.4}, {17.5, 2.0}, {34.0, -3.0}, {52.0, 1.2}, {-66.0, 1.0}, {90.0, 0.5}}) s->add(manhole(x, z));
  for (auto [a, b, c, d] : {std::tuple{-9.0, -5.0, -6.2, -1.6}, {12.2, 0.4, 15.6, 2.4}, {29.0, -2.2, 30.4, 1.8}, {44.0, -4.8, 48.0, -3.0}, {80.0, -3.0, 84.0, 0.0}}) s->add(patch(a, b, c, d));
  // sealed cracks: thin tar lines that swell and taper
  Geo tar = geometry(); for (auto& p : std::vector<std::vector<vec3>>{{{-2.6, 0, -4.8}, {-3.0, 0, -4.0}, {-2.8, 0, -3.1}, {-3.3, 0, -2.2}, {-3.2, 0, -1.2}}, {{9.6, 0, -4.6}, {9.2, 0, -3.4}, {9.5, 0, -2.3}, {9.1, 0, -1.0}}, {{24.0, 0, 2.8}, {23.6, 0, 1.5}, {23.9, 0, 0.3}, {23.4, 0, -1.4}}}) brush(*tar, p, {0, 1, 0}, 0.022, 0.0025);
  N seal = mesh(tar, surf("#23211f", {.pattern = Pat::None, .offset = -3, .key = "tar"})); seal->cast = false; s->add(seal);
  for (double x : {-26.0, 11.4, 30.0, 56.0}) { s->add(drain(x, -K + 0.32)); s->add(drain(x, K - 0.32)); }
}
void houses(N s, double W, int seed) {
  row(s, CA + HC, W, 1, heroRow(), 17); row(s, CB + HC, W, 1, plainRow(84, seed + 1, 2, 4), 17); row(s, CB + HC + 84, W, 1, plainRow(110, seed + 2, 3, 5), 17); row(s, CA - HC - 170, W, 1, plainRow(170, seed + 3, 2, 5), 17);
  row(s, -30, -W, -1, plainRow(18, seed + 4, 0, 0, 3.5), 9); row(s, 45, -W, -1, plainRow(CB - HC - 45, seed + 5, 1, 2), 17); row(s, CB + HC, -W, -1, plainRow(84, seed + 6, 2, 4), 17); row(s, CB + HC + 84, -W, -1, plainRow(110, seed + 7, 3, 5), 17); row(s, CA - HC - 170, -W, -1, plainRow(170, seed + 8, 2, 4), 17);
  row(s, CA + HC, -W, -1, plainRow(9, seed + 11, 1, 1), 17);
  // second rows close the views through the cross streets and behind the square
  row(s, CA + HC + 2, -36, -1, plainRow(96, seed + 9, 1, 2), 15); row(s, CA + HC, 46, 1, plainRow(100, seed + 10, 3, 5), 15);
  // skyline in the haze: x, z, width, height, kind, top
  const double T[][6] = {{-262, 24, 30, 88, 0, 1}, {-215, -46, 26, 70, 2, 2}, {-190, 52, 28, 96, 2, 1}, {-120, 78, 26, 74, 3, 3}, {-70, 96, 30, 110, 0, 2}, {-14, 104, 24, 78, 2, 1}, {34, 98, 28, 92, 1, 0}, {88, 92, 26, 84, 3, 1}, {140, 74, 30, 104, 0, 0}, {214, 54, 28, 90, 2, 2}, {330, -10, 34, 96, 0, 1}, {236, -56, 26, 78, 1, 1}, {150, -84, 30, 100, 2, 2}, {84, -114, 26, 80, 0, 0}, {26, -122, 28, 96, 3, 1}, {-34, -114, 26, 74, 1, 2}, {-96, -100, 30, 86, 2, 0}, {-160, -78, 26, 82, 0, 3}};
  for (auto& t : T) s->add(tower({t[0], 0, t[1]}, t[2], t[2] * 0.9, t[3], (int)t[4], (int)t[5]));
}
void trees(N s, double K) {
  const double tz = K + 1.35; int k = 0; auto street = [&](double x, double z, double h, double seed, double detail) { s->add(tree({x, WALK_Y, z}, {.h = h, .seed = seed, .detail = detail})); s->add(treePit(x, z)); k++; };
  for (double x : {-33.0, -23.0, -13.0, -3.0, 7.5, 18.0, 28.5, 39.0, 50.0}) street(x, tz, 5.0 + (k * 37 % 10) * 0.09, 3.0 + k, 0.8);
  for (double x : {-33.0, -20.0, -8.5, 25.5, 36.5, 50.0}) street(x, -tz, 4.9 + (k * 53 % 10) * 0.1, 3.0 + k, 1);
  for (double x : {8.6, 16.4}) s->add(tree({x, WALK_Y + 0.3, -13.6}, {.h = 5.4, .seed = 3.0 + k++, .detail = 1}));  // on the lawn: the lane stays in the sun where the driver is seen up close
  for (double x = 76; x < 200; x += 12) for (int q : {-1, 1}) street(x, q * tz, 5.2, 3.0 + k % 5, 0.42);
  for (double x = -56; x > -200; x -= 12) for (int q : {-1, 1}) street(x, q * tz, 5.2, 3.0 + k % 5, 0.42);
}
/** The square on the -z side: lawns behind a low wall with a railing, trees, benches. */
void square(N s, double W) {
  const double g0 = -W - 1.6, g1 = -33; Mat stone = surf("#8d867a", {.pattern = Pat::Block, .w = 1.1, .h = 0.3, .ink = 0.4}), cope = surf("#a19a8d", {.pattern = Pat::Speckle}), lawn = surf("#4f7a26", {.pattern = Pat::Grass}); Bag b; Mat iron = metal("#24252c");
  for (auto [a, e] : {std::pair{-11.0, 10.5}, {14.5, 44.0}}) {
    s->add(slab({a, WALK_Y, g1}, {e, WALK_Y + 0.34, g0}, lawn)); s->add(slab({a, WALK_Y, g0}, {e, WALK_Y + 0.42, g0 + 0.3}, stone)); s->add(slab({a - 0.06, WALK_Y + 0.42, g0 - 0.06}, {e + 0.06, WALK_Y + 0.50, g0 + 0.36}, cope, {.r = 0.02}));
    for (double x : {a, e}) { s->add(slab({x - 0.15, WALK_Y, g1}, {x + 0.15, WALK_Y + 0.42, g0 + 0.3}, stone)); s->add(slab({x - 0.21, WALK_Y + 0.42, g1}, {x + 0.21, WALK_Y + 0.50, g0 + 0.36}, cope)); }
    Geometry& g = b[iron]; double y = WALK_Y + 0.5, z = g0 + 0.15; for (double h : {0.12, 0.62}) slabInto(g, {a, y + h, z - 0.015}, {e, y + h + 0.03, z + 0.015}); for (double x = a + 0.1; x < e; x += 0.15) slabInto(g, {x - 0.008, y, z - 0.008}, {x + 0.008, y + 0.74, z + 0.008}); for (double x = a; x <= e + 0.1; x += (e - a) / std::round((e - a) / 2.4)) { slabInto(g, {x - 0.03, y, z - 0.03}, {x + 0.03, y + 0.84, z + 0.03}); b.add(iron, sphereGeo(0.045, 10, 8), {x, y + 0.88, z}); }
    int i = 0; for (double x = a + 1.2; x < e - 0.8; x += 2.35) s->add(planter({x, WALK_Y - 0.12, g0 - 0.55}, 2.3, 0, 60.0 + i++));  // hedge with flowers behind the railing
  }
  int k = 0; for (auto [x, z, h] : {std::tuple{-5.0, -16.5, 6.2}, {5.0, -20.0, 7.0}, {21.5, -16.5, 6.4}, {30.0, -21.0, 7.2}, {39.5, -17.0, 5.8}, {12.5, -30.0, 6.6}, {-8.0, -26.0, 6.8}}) s->add(tree({x, WALK_Y + 0.3, z}, {.h = h, .seed = 40.0 + k++, .detail = 0.7}));
  for (double x : {-5.0, 4.4, 20.5, 31.0}) s->add(bench({x, WALK_Y, g0 + 0.75}, 0)); for (double x : {11.4, 13.6}) s->add(bollard({x, WALK_Y, g0 + 0.2})); s->add(b.node());
}
void furniture(N s, double K, double W) {
  auto lamp = [&](double x, int side) { s->add(streetLamp({x, WALK_Y, side * (K + 0.6)}, side * PI / 2)); };
  for (double x : {-37.0, -8.0, 23.0, 45.0}) lamp(x, 1); for (double x : {-26.0, 5.6, 32.5, 57.5}) lamp(x, -1); for (double x = 80; x < 200; x += 28) { lamp(x, 1); lamp(x + 14, -1); lamp(-x + 22, 1); lamp(-x + 8, -1); }
  s->add(trafficLight({CB - HC - 1.0, WALK_Y, -K - 0.6}, -PI / 2, "green")); s->add(trafficLight({CA - HC - 1.0, WALK_Y, -K - 0.6}, -PI / 2, "green")); s->add(trafficLight({CA + HC + 0.9, WALK_Y, K + 0.6}, PI / 2, "red"));
  for (double x = -30; x < 58; x += 6.2) s->add(parkingMeter({x, WALK_Y, K + 0.42}, PI)); for (double x : {-14.5, 13.0, 38.5}) s->add(parkingMeter({x, WALK_Y, -K - 0.55}, 0)); s->add(speedSign({19.5, WALK_Y, -K - 0.6}, -PI / 2, 25));
  s->add(hydrant({3.6, WALK_Y, -K - 0.95}, 0, "#d8382a")); s->add(hydrant({26.0, WALK_Y, K + 0.8}, PI, "#e2b01c")); s->add(litterBin({7.4, WALK_Y, -K - 0.95})); s->add(litterBin({30.0, WALK_Y, -K - 0.95})); s->add(litterBin({-5.6, WALK_Y, K + 0.8})); s->add(litterBin({36.0, WALK_Y, K + 0.85}));
  s->add(bench({-13.5, WALK_Y, -K - 1.1}, 0)); s->add(bench({12.5, WALK_Y, K + 1.0}, 0)); s->add(bench({44.5, WALK_Y, K + 1.0}, 0)); s->add(letterBox({10.8, WALK_Y, -K - 1.0}, PI)); s->add(letterBox({3.5, WALK_Y, K + 0.8}, 0)); s->add(newsBox({15.2, WALK_Y, -K - 0.95}, 0.2, "#d8382a")); s->add(newsBox({20.6, WALK_Y, K + 0.7}, 0, "#2b62b4")); s->add(newsBox({21.25, WALK_Y, K + 0.7}, 0, "#e2b01c"));
  double wz = W - 0.55; int p = 0; for (double x : {-33.0, -19.0, -9.5, 1.6, 8.6, 15.6, 23.6, 31.9, 38.8, 44.9, 52.0}) s->add(planter({x, WALK_Y, wz}, 1.3, PI, 1.0 + p++));
  s->add(menuBoard({-6.6, WALK_Y, wz - 0.5}, PI + 0.3)); s->add(menuBoard({35.6, WALK_Y, wz - 0.5}, PI - 0.25, "HOT", "NOODLES")); s->add(menuBoard({-20.8, WALK_Y, wz - 0.5}, PI + 0.2, "DRIP", "OF THE DAY"));
}
}  // namespace

N cityStreet(const StreetOpt& o) {
  N s = group(); const double K = o.road / 2, W = K + o.walk;  // kerb line, wall line
  ground(s, K); houses(s, W, o.seed); trees(s, K); square(s, W); furniture(s, K, W); return bake(s);
}
}  // namespace rk
