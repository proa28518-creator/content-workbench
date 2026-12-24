// The pickup of the launch sequence: a wedge of folded steel with one light bar, a door that slides open by itself and a black glass panel with a LAUNCH button.
#pragma once
#include "car.h"

namespace rk {
struct TruckOpt {
  std::string plate = "VOLT 9";
  bool cabin = true;                 // false: a dark dummy behind the glass is enough (seen from outside only)
  bool openDriverWindow = true;      // the driver's side glass is wound down
};
/**
 * A Car like any other: nose along local +x, origin on the ground in the middle of the wheelbase, driver on the car's left (local -z).
 * Everything of Car works: put, roll, steer, seat, spinBlur, brakelights, seatDriver(actor, *truck).
 * Things that sit in the truck (the driver) belong on `sprung`, not on `node`: then they rock with the body when it pitches.
 */
struct Truck : Car {
  N sprung;                          // body, cabin, doors, glass: everything above the springs. In car space at rest, so hip, button[] and so on hold for it too
  N door, windscreen, driverGlass, screen;
  vec3 button[3];                    // where a fingertip presses (car space): 0 and 1 the small ones, 2 = LAUNCH
  vec3 panelAt; quat panelRot;       // middle of the glass panel; local x = right on the picture, y = up, z = out toward the driver
  double panelW = 0.27, panelH = 0.36;

  /** The driver's door: 0 shut, 1 open. It comes 25 cm out of the side, then glides back along the body. */
  void doorOpen(double k);
  /** The light bar across the nose: 0 dark, 1 full. It wakes in the middle and runs outwards, with a little flash as it reaches the corners; the small lamps come on last. */
  void lightbar(double k);
  /**
   * The picture on the glass panel at time t. pressed: -1 nothing, 0 and 1 the small buttons, 2 = LAUNCH held. charge 0..1 fills the ring round LAUNCH.
   * armed: which of the small buttons have been switched over already (1 = the first, 2 = the second, 3 = both). They stay lit.
   */
  void panel(double t, int pressed = -1, double charge = 0, int armed = 0);
  /** Nose up (positive, radians) round the rear axle, and the body up or down in metres. The wheels stay on the road. */
  void pitch(double noseUp, double lift = 0);
  void showWindscreen(bool on);      // off for a camera that stands where the glass is
  void driverWindow(double k);       // 0 wound down, 1 shut
  static double spinAt(double speed, double fps = 30);  // as Car::spinAt, for these bigger wheels

  Tex barTex, screenTex; Mat barMat; double barAt = -1; std::array<double, 4> screenAt{-9, 0, 0, 0};  // what is drawn at the moment
};
std::shared_ptr<Truck> truck(const TruckOpt& o = {});
}  // namespace rk
