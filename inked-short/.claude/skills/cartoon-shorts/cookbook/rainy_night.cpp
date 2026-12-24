// Night, rain and lamplight
// The look "street" is a city at night. `w->lamps` are small lights with a visible pool: at most eight, warm against the blue. Rain comes from the air.
// Other weather in the same place: "foggy", "snow", "windy", "hazy". Other hours: look "dawn", "golden", "dusk" with the same street.
#include "kit.h"
using namespace rk;

RK_SCENE(rainy_night) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("street");
  w->look.face.cast = "#f3dcc4";                                                                                  // he walks in the shade of the awnings: this keeps his face bright and warm
  breathe(*w, {.place = "city", .time = "night", .weather = "rain", .strength = 1.4}); w->add(cityStreet());
  for (double x : {-9., -2.8, 0.2, 9.}) w->lamps.push_back({{x, 2.7, 6.7}, hex("#ffc070"), 3.4, 9});            // over the pavement, in front of the shops
  auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.at = {-3.2, WALK_Y, 8.3}, .base = PI / 2})); w->add(leo->node);
  leo->key({.t = 0, .dur = 0, .face = "tired", .pose = "pockets"}).key({.t = 0.001, .dur = 3, .ease = "linear", .at = vec3{0.1, WALK_Y, 8.3}, .walk = 1});
  leo->key({.t = 1.5, .dur = 0.1, .face = "stern", .gaze = vec2{0, -0.9}}).key({.t = 1.6, .dur = 0.2, .pitch = -0.3}); leo->blink({0.8, 1.48}); leo->live(*w);
  w->add(parked({{-9, 0, 4.35, 0, "#1f4fa8", "sedan"}, {7, 0, 4.35, 0, "#8a1a26", "estate"}})); w->nearShadow = {{-1, 0.5, 7}, 14};
  w->camera = [](double t, Camera& c) { double x = -3.2 + 1.1 * t; c.pos = {x + 2.1, 1.35, 6.4}; c.lookAt({x + 0.1, 1.3, 8.3}); c.fov = 72; };   // walks along with him
  return f;
}
