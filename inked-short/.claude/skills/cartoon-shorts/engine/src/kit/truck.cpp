// The pickup put together: body, cabin, sliding door, wheels, and the things that move and light up.
#include "truck_parts.h"

namespace rk {
using namespace truckkit;

void Truck::doorOpen(double k) {  // out of the side first, then back along the body
  k = clamp(k); if (!door) return; door->pos = {-1.44 * ease(clamp((k - 0.14) / 0.86), "inOut"), 0.012 * smoothstep(0, 0.2, k), -0.25 * smoothstep(0, 0.30, k)};
}
void Truck::lightbar(double k) { k = clamp(k); if (std::fabs(k - barAt) < 1e-6) return; barAt = k; drawBar(barTex->c, k); barTex->dirty = true; if (ledMat) ledMat->s.emit = 1.5 * smoothstep(0.85, 1, k); }  // the small lamps come on last
void Truck::panel(double t, int pressed, double charge, int armed) {
  if (!screenTex) return; double beat = pressed >= 0 || charge > 0 || armed == 3 ? std::floor(t * 30 + 1e-6) : 0; std::array<double, 4> now{beat, (double)pressed, charge, (double)armed}; if (now == screenAt) return;  // an idle panel is drawn once
  screenAt = now; drawPanel(screenTex->c, t, pressed, charge, armed); screenTex->dirty = true;
}
void Truck::pitch(double noseUp, double lift) {  // round the rear axle: the tail squats on its wheels, the nose comes up
  vec3 axle{WHEEL_X[1], WHEEL_R, 0}; quat q = quat::axis({0, 0, 1}, noseUp); sprung->rot = q; sprung->pos = axle - q * axle + vec3{0, lift, 0};
}
void Truck::showWindscreen(bool on) { windscreen->visible = on; }
void Truck::driverWindow(double k) { driverGlass->visible = k > 0.001; double down = 0.62 * (1 - clamp(k)); driverGlass->pos = {0, -down, -0.35 * down}; }
double Truck::spinAt(double speed, double fps) { double step = speed / WHEEL_R / fps * 180 / PI; return smoothstep(14, 32, std::fabs(step)); }

std::shared_ptr<Truck> truck(const TruckOpt& o) {
  auto c = std::make_shared<Truck>(); c->o.type = "pickup"; c->o.plate = o.plate; c->o.openDriverWindow = o.openDriverWindow; c->length = NOSE_X - TAIL_X + 0.1; c->width = 2.08; c->height = PEAK_Y; c->wheelR = WHEEL_R; c->steeringR = WHEEL_RIM;
  c->node = group(); c->node->dynamic = true; c->node->name = "truck"; c->sprung = group(); c->node->add(c->sprung);
  c->barTex = tex(BAR_W, 4, [](Canvas& q) { drawBar(q, 1); }); TruckMats m = truckMats(o, c->barTex); c->barMat = m.bar; c->ledMat = m.lamp; c->lensMat = m.lamp; c->brakeMat = m.tail; c->alloyMat = m.alloy; c->holeMat = m.hole; c->smearMat = m.smear; c->lightbar(1);
  TruckBody body; buildTruckBody(m, body); c->body = body.fixed.node(); c->door = body.door.node(); c->door->dynamic = true;
  if (o.cabin) {
    auto k = buildTruckCabin(); c->cabin = k.fixed.node(); c->cabin->add(k.bezel.node()); c->steering = k.steering; c->steeringRest = k.steering->rot; c->steeringAt = k.steering->pos; c->cabin->add(k.steering); const auto parts = k.door.node()->kids; for (auto& n : parts) c->door->add(n);   // held by name: a loop over the kids of a temporary reads freed memory
    c->screenTex = tex(PANEL_PX, PANEL_PY, [](Canvas& q) { drawPanel(q, 0, -1, 0, 0); }); Mat sm = uniqueMat("#ffffff", {.pattern = Pat::None, .map = c->screenTex, .unlit = true}); c->screen = mesh(planeGeo(c->panelW, c->panelH), sm); c->screen->cast = false; c->screen->dynamic = true; c->screen->local = k.panel * mat4::translate({0, 0, 0.0012}); c->cabin->add(c->screen);
    c->panelAt = k.panel.position(); c->panelRot = quat::axis({0, 1, 0}, -PI / 2 - 0.22) * quat::axis({1, 0, 0}, -0.24); for (int i = 0; i < 3; i++) { vec2 p = panelButton(i); c->button[i] = k.panel.point({(p.x / PANEL_PX - 0.5) * c->panelW, (0.5 - p.y / PANEL_PY) * c->panelH, 0.004}); }
  } else { c->cabin = box({2.4, 0.55, 1.5}, {-0.4, 0.86, 0}, m.black); }
  N glassScreen, glassDriver; c->glass = truckGlass(glassScreen, glassDriver); c->windscreen = glassScreen; c->driverGlass = glassDriver; c->sprung->add(c->body, c->cabin, c->door, c->glass); c->driverWindow(o.openDriverWindow ? 0 : 1);
  WheelBags W; truckWheel(m, W); auto ring = truckSmear();
  for (double x : WHEEL_X) for (int side : {1, -1}) {  // hub (steers) > spin (rolls) + calliper + smear, all turned round on the driver's side
    quat out = quat::axis({0, 1, 0}, side < 0 ? PI : 0); auto rest = W.turning.node(), arms = W.spokes.node(), still = W.still.node(), smear = mesh(ring, c->smearMat); for (auto& n : {rest, arms, still, smear}) n->rot = out; smear->cast = false; smear->visible = false; smear->order = 1;
    auto spin = group({rest, arms}), hub = group({spin, still, smear}); hub->pos = {x, WHEEL_R, side * WHEEL_Z}; hub->dynamic = true; c->wheels.push_back(hub); c->spokes.push_back(arms); c->smears.push_back(smear); c->node->add(hub); }
  {  // the dark patch where a tyre presses on the road, and a wide soft one under the whole body: without them it floats
    auto spot = tex(128, 128, [](Canvas& q) { q.clear(); for (int i = 0; i < 40; i++) { double u = 1 - i / 40.; q.fillStyle(Rgba(0.02f, 0.025f, 0.06f, 0.10f)); q.beginPath(); q.arc(64, 64, 62 * std::pow(u, 0.7), 0, 7); q.fill(); } });
    Mat s = surf("#ffffff", {.pattern = Pat::None, .map = spot, .local = true, .blend = Blend::Alpha, .depthWrite = false, .unlit = true, .offset = -6, .key = "contact"}); for (double x : WHEEL_X) for (int side : {-1, 1}) { auto n = plane(0.62, 0.46, s, {x, 0.006, side * WHEEL_Z}, {-PI / 2, 0, 0}); n->cast = false; c->node->add(n); }
    Mat wide = surf("#ffffff", {.pattern = Pat::None, .map = spot, .local = true, .opacity = 0.45, .blend = Blend::Alpha, .depthWrite = false, .unlit = true, .offset = -5, .key = "under"}); auto n = plane(5.6, 2.5, wide, {0, 0.005, 0}, {-PI / 2, 0, 0}); n->cast = false; c->node->add(n); }
  c->hip = {0, 0, -SEAT_Z}; c->hip.y = c->seat(0.835).y; c->driverHead = c->hip + vec3{0.02, 0.555, 0}; c->sparkle = onTop(1.50, -railZ(1.50) + 0.03, 0.012); c->sparkleRim = {CORNER_X, shoulder(CORNER_X), -SHOULDER_Z}; return c;
}
}  // namespace rk
