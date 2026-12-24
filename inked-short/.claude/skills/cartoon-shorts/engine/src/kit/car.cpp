// Cars put together: the hero car with its cabin, and cheap traffic made from the same bodies.
#include "car_parts.h"

namespace rk {
using namespace carkit;

void Car::put(double x, double y, double z, double heading) { node->pos = {x, y, z}; node->rot = quat::axis({0, 1, 0}, heading); }
void Car::roll(double metres) { for (size_t i = 0; i < wheels.size(); i++) wheels[i]->kids[0]->rot = quat::axis({0, 0, 1}, -metres / wheelR); }
double Car::spinAt(double speed, double fps) {  // five pairs of spokes repeat every 72 degrees: up to a third of that per frame reads as rolling, half of it flips
  double step = speed / 0.345 / fps * 180 / PI; return smoothstep(14, 32, std::fabs(step)); }
void Car::spinBlur(double k) {
  k = clamp(k); for (auto& m : {alloyMat, holeMat}) if (m) { m->s.blend = k > 0.001 ? Blend::Alpha : Blend::Opaque; m->s.opacity = 1 - k; m->s.depthWrite = k <= 0.001; } for (auto& n : spokes) n->visible = k < 0.999; if (smearMat) smearMat->s.opacity = k; for (auto& n : smears) n->visible = k > 0.001;
}
void Car::steer(double a) {  // positive = to the driver's left; the steering wheel turns five times as far
  for (size_t i = 0; i < 2 && i < wheels.size(); i++) wheels[i]->rot = quat::axis({0, 1, 0}, a);
  if (steering) steering->rot = steeringRest * quat::axis({0, 0, 1}, a * 5);
}
static void glow(Mat m, double k, color c) { if (!m) return; m->s.emit = k; (void)c; }
void Car::headlights(double k) { glow(ledMat, 0.75 + 1.6 * k, {}); glow(lensMat, 0.2 + 1.8 * k, {}); }
void Car::brakelights(double k) { glow(brakeMat, 0.35 + 1.5 * k, {}); }

vec3 Car::seat(double tall) const { return {hip.x, height - 0.067 - 0.03 - tall, hip.z}; }  // over the seat the lining hangs 6.7 cm below the top of the roof

std::shared_ptr<Car> car(const CarOpt& o) {
  const BodyShape& B = shapeOf(o.type); auto c = std::make_shared<Car>(); c->o = o; c->length = B.L; c->width = B.W; c->height = B.roof + B.crown; c->wheelR = B.r; c->node = group(); c->node->dynamic = true; c->node->name = "car";
  Mats m = bodyMats(o); Bag body; buildBody(B, m, 2, body); c->body = body.node(); c->ledMat = m.led; c->lensMat = m.ledDim; c->brakeMat = m.red;
  if (o.cabin) { auto k = buildCabin(B, o); c->cabin = k.node; c->steering = k.steering; c->steeringRest = k.steering->rot; c->steeringAt = k.steering->pos; }
  c->glass = buildGlass(B, o.openDriverWindow, true); c->node->add(c->body, c->cabin, c->glass);
  auto metal = [](const char* col, Surf q) { q.pattern = Pat::None; q.local = true; return uniqueMat(col, q); };  // this car's own, because they fade
  c->alloyMat = metal("#5d6172", {.rough = 0.25, .metal = 0.6, .env = 0.6}); c->holeMat = metal("#100e14", {.rough = 0.8}); c->smearMat = metal("#ffffff", {.rough = 0.45, .map = smearTex(), .env = 0.1, .opacity = 0, .blend = Blend::Alpha, .depthWrite = false});
  WheelBags W; buildWheel(B.r, 2, W, c->alloyMat, c->holeMat); auto ring = smearGeo(B.r);
  for (double x : B.wx) for (int side : {1, -1}) {  // hub (steers) > spin (rolls) + calliper + smear, all turned round on the driver's side
    quat out = quat::axis({0, 1, 0}, side < 0 ? PI : 0); auto rest = W.turning.node(), arms = W.spokes.node(), still = W.still.node(), smear = mesh(ring, c->smearMat); for (auto& n : {rest, arms, still, smear}) n->rot = out; smear->cast = false; smear->visible = false; smear->order = 1;
    auto spin = group({rest, arms}), hub = group({spin, still, smear}); hub->pos = {x, B.r, side * (B.W / 2 - 0.118)}; hub->dynamic = true; c->wheels.push_back(hub); c->spokes.push_back(arms); c->smears.push_back(smear); c->node->add(hub); }
  {  // the dark patch where a tyre presses on the road: without it the car floats
    auto spot = tex(128, 128, [](Canvas& q) { q.clear(); for (int i = 0; i < 40; i++) { double u = 1 - i / 40.; q.fillStyle(Rgba(0.02f, 0.025f, 0.06f, 0.10f)); q.beginPath(); q.arc(64, 64, 62 * std::pow(u, 0.7), 0, 7); q.fill(); } });
    Mat m = surf("#ffffff", {.pattern = Pat::None, .map = spot, .local = true, .blend = Blend::Alpha, .depthWrite = false, .unlit = true, .offset = -6, .key = "contact"}); for (double x : B.wx) for (int side : {-1, 1}) { auto n = plane(0.46, 0.34, m, {x, 0.006, side * (B.W / 2 - 0.125)}, {-PI / 2, 0, 0}); n->cast = false; c->node->add(n); } }
  House H{B}; c->sparkle = H.at(11.02, 0.075, 0.012); c->sparkleRim = {B.wx[0] - 0.12, B.r + 0.20, -(B.W / 2 - 0.01)};
  c->hip = SEAT_HIP; c->hip.y = c->seat(0.835).y; c->driverHead = HEAD_AT; return c;
}

// ------------------------------------------------------------------ traffic
/** All shapes of one cheap car, wheels included. The first part is the paint. */
static const Bag& cheap(const std::string& type) {
  static std::map<std::string, Bag> made; auto it = made.find(type); if (it != made.end()) return it->second;
  Bag& bag = made[type]; const BodyShape& B = shapeOf(type); CarOpt o; o.type = type; o.plate = type == "van" ? "HBR 118" : type == "estate" ? "SEA 640" : "TID 275"; o.col = "#ffffff"; Mats m = bodyMats(o); Bag body; buildBody(B, m, 1, body);
  auto S = [](const std::string& c, Surf s) { s.pattern = Pat::None; s.local = true; return surf(c, s); };
  Bag w; buildWheel(B.r, 1, w); for (double x : B.wx) for (int side : {1, -1}) for (auto& p : w.parts) body.add(p.second, p.first, mat4::compose({x, B.r, side * (B.W / 2 - 0.118)}, quat::axis({0, 1, 0}, side > 0 ? 0 : PI), {1, 1, 1}));
  // plain dark seats, so that something sits behind the glass
  Mat seat = S("#2c2a36", {.rough = 0.95}); double floor = B.sill + 0.08, sx = B.bp0 + 0.42; for (double z : {-0.38, 0.38}) { body.box({0.5, 0.2, 0.5}, {sx, floor + 0.24, z}, seat, 0.05); body.box({0.14, 0.6, 0.48}, {sx - 0.27, floor + 0.58, z}, seat, 0.05, {0, 0, 0.16}); body.box({0.09, 0.15, 0.25}, {sx - 0.35, floor + 0.93, z}, seat, 0.04); } body.box({0.42, 0.3, 1.45}, {B.xf0 - 0.42, B.topAt(B.xf0) - 0.14, 0}, seat, 0.05);
  auto glass = buildGlass(B, false, false); for (auto& g : glass->kids) bag.add(g->geo, g->mat); std::stable_sort(body.parts.begin(), body.parts.end(), [&](auto& a, auto& b) { return (a.first == m.paint) > (b.first == m.paint); }); Bag all = body; for (auto& p : bag.parts) all.parts.push_back(p); bag = all; return bag;
}
static N instances(const std::string& type, const std::vector<Parked>& list) {
  auto g = group(); auto& bag = cheap(type); for (size_t i = 0; i < bag.parts.size(); i++) {
    auto n = mesh(bag.parts[i].second, bag.parts[i].first); if (n->mat->s.blend == Blend::Alpha) { n->cast = n->receive = false; n->order = 6; }
    for (auto& q : list) { n->inst.push_back(mat4::compose({q.x, q.y, q.z}, quat::axis({0, 1, 0}, q.heading), {1, 1, 1})); if (!i) n->instCol.push_back(hex(q.col)); } g->add(n); }
  return g;
}
N parked(const std::vector<Parked>& list) { std::map<std::string, std::vector<Parked>> by; for (auto& p : list) by[p.type == "wagon" ? "estate" : p.type].push_back(p); auto g = group(); for (auto& q : by) g->add(instances(q.first, q.second)); return g; }
N trafficCar(const std::string& type, const std::string& col) { auto g = instances(type == "wagon" ? "estate" : type, {{0, 0, 0, 0, col, type}}); g->dynamic = true; return g; }
}  // namespace rk
