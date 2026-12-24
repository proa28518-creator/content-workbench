// Cars: body, wheels, glass, lights, full cabin with a moving steering wheel, and the driver's seat position.
#pragma once
#include "../rk/scene.h"

namespace rk {
struct CarOpt {
  std::string type = "coupe", col = "#b49c00", plate = "SUN 303", trim = "charcoal"; bool cabin = true, sport = false; std::string taxi = "";
  bool openDriverWindow = true;      // the driver's side glass is wound down
};
/** Nose along local +x, origin on the ground at the middle of the wheelbase, driver on the car's left (local -z). */
struct Car {
  N node; CarOpt o;
  N body, cabin, steering, glass; std::vector<N> wheels;
  vec3 hip;                          // where a seated figure's origin goes (car space), for somebody 0.83 m tall from the seat to the top of the hair
  vec3 seat(double tall) const;      // the same place for another height: the hair stops 3 cm under the roof lining
  vec3 driverHead;                   // middle of the driver's head (car space)
  double wheelR = 0.33, length = 4.6, width = 1.85, height = 1.4;
  void put(double x, double y, double z, double heading);  // heading in radians: 0 = nose along world +x
  void roll(double metres);          // turns the wheels
  /** Wheels at speed: 0 = sharp spokes, 1 = a smooth see-through smear. Give it spinAt(metres per second). */
  void spinBlur(double k);
  static double spinAt(double speed, double fps = 30);  // when the spokes would seem to turn backwards at this frame rate, they are a smear
  void steer(double a);              // turns the front wheels and the steering wheel
  void headlights(double k);         // 0..1
  void brakelights(double k);
  vec3 steeringAt; quat steeringRest;  // middle of the steering wheel (car space) and its tilt when driving straight: x = the driver's right, y = up the wheel, z = toward the chest
  double steeringR = 0.2;            // where the hands hold it: radius of the rim
  vec3 sparkle{0, 0, 0}, sparkleRim{0, 0, 0};  // where the sun glints (car space): lower corner of the windscreen on the driver's side; top of the driver's front wheel rim. World place: node->matrix().point(sparkle)
  std::vector<N> spokes, smears; Mat alloyMat, holeMat, smearMat;  // what spinBlur() fades
  Mat ledMat, lensMat, brakeMat;     // what headlights() and brakelights() turn up
};
std::shared_ptr<Car> car(const CarOpt& o = {});
/** Cheap parked or passing traffic: several cars, few draw calls. */
struct Parked { double x, y, z, heading; std::string col; std::string type = "sedan"; };
N parked(const std::vector<Parked>& list);
/** One cheap car that moves by itself. */
N trafficCar(const std::string& type, const std::string& col);
}  // namespace rk
