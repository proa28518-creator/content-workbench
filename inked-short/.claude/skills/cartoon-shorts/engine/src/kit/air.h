// The air of a scene. Say where it is, when it is and what the weather does; the engine picks haze, low fog, wind and what floats about.
#pragma once
#include "../rk/scene.h"

namespace rk {
/** place:   city  desert  river  field  forest  sea  mountains  battlefield  mine  room  space
 *  time:    day  dawn  morning  golden  dusk  night    (empty: taken from the look)
 *  weather: clear  hazy  foggy  rain  snow  windy      (windy in a desert = sandstorm)
 *  strength: 1 = as in life, 0 = no air effect, 1.5 = heavy. ground = height of the ground or the water. */
struct AirOpt { std::string place = "city", time = "", weather = "clear"; double strength = 1, ground = 0; };
/** What the rules came up with. Change any of it and hand it to breathe(). */
struct Air {
  std::string col = "#b2bdd6"; double haze = 0.62, len = 75, from = 0, thin = 0, soft = 0.3, veil = 0.25;  // distance haze: its colour, limit, how fast it builds up, how far away it starts, how much thinner it is high up; far things softer; share of the sky it covers
  double mist = 0, mistH = 1.5, ground = 0;                                            // low fog
  std::string bits = ""; double amount = 0; vec3 wind{0.3, 0, 0.1};                     // "" dust sand ash pollen motes rain snow
  double sun = 1, fill = 1;                                                            // what gets through of the sun, and how much brighter the shade gets
};
Air airFor(const AirOpt& o, const Look& l);
/** Fills the world with this air. Call it after the look is set. */
void breathe(World& w, const Air& a);
Air breathe(World& w, const AirOpt& o);   // breathe(*w, {.place = "river", .time = "morning", .weather = "foggy"});
}  // namespace rk
