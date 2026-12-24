// People: flat ink-outlined figures standing (or sitting) in the 3D world. Two layers:
//   Person / Pose / FaceSpec  - what somebody looks like and does, plain data
//   Actor                     - a node in the world that acts over time, redrawn every frame at the size it has on screen
#pragma once
#include "../rk/scene.h"

namespace rk {
constexpr double UNIT = 0.0028;  // metres per figure unit: head radius = 100 units
/** One change in the acting. From time t, over dur seconds. Fields left empty carry on. */
struct Key {
  double t = 0, dur = 0.28; std::string ease = "inOut"; double settle = 0.07;
  std::string face, pose;                    // names from the libraries: "deadpan", "nervous", "surprised"... / "drive", "relaxed"...
  std::string eyes, eyeL, eyeR, brows, mouth; // override one part of the face
  std::optional<vec2> gaze;                  // pupils: x -1 (picture left) .. 1, y -1 (up) .. 1
  std::optional<double> browL, browR;        // extra lift of one eyebrow in units (positive = up). picture left / right
  std::optional<double> yaw, pitch, tilt, lean, sweat, shake, glasses;  // yaw -1.5 (profile, facing picture left) .. 1.5; sweat = size of a drop at the temple (0 none, 1 full): it swells, hangs and slides down by itself; shake = nervous tremble in units
  std::optional<vec2> handL, handR;          // hand targets in figure units from the neck
  std::optional<vec3> gripL, gripR;          // the hand holds this 3D point (same space as `at`, so car space for a driver): it stays on the steering wheel whatever the camera does
  std::string talk;                          // "calm", "shout", "off"
  std::optional<vec3> at; int walk = 0;      // walk = 1: go to `at` on foot over dur seconds. Feet are planted on the ground, so any speed works
  std::optional<double> squeeze, wind, pop;  // squeeze 0..1: hands press the wheel, shoulders come up 2 cm. wind 0..1: hair flutters (open window). pop: the head jumps up (1 = 3 % of its height) with an overshoot
  std::optional<vec2> dart;                  // a quick look at this gaze and back again, 0.2 s
  bool blink = false;                        // one blink that starts at t: shut for two frames, half open for one
  // Fields must be written in this order. What follows came with "The launch".
  std::optional<double> shades;              // wraparound sunglasses: 0 = none, 1 = on the face (eyes fully covered), 1.25 = slipped down the nose, the eyes show over the rim. They follow every turn and tilt of the head
  std::optional<double> shadesInHand;        // 1 = the hand on the picture's right carries them, 0 = it lets go. The whole beat in one line: actor.putOnShades(t)
  double glint = 0;                          // seconds: from t on the sun runs once across the lens in this time (0.35 to 0.5 looks right)
  std::optional<vec3> pressL, pressR;        // the index finger comes out and its tip goes to this 3D point (same space as `at`: car space for a driver). The next pose, hand or grip key takes the hand away
  std::optional<double> push;                // 0 = the fingertip waits 5 cm in front of the point, 1 = it presses
  std::optional<double> slam;                // 0..1: thrown back into the seat: cheeks and hair dragged back and flapping, arms pulled straight on the wheel. Add pose "slammed" for raised shoulders and the chin up
};
struct ActorOpt {
  vec3 at; double base = 0, turn = 0.75;     // resting heading (radians, 0 = facing +z) and how much it swings to face the camera
  double h = 1; bool seated = false; double armsFront = 0; bool groundShadow = true, receive = true, cast = false; double density = 3; double fps = 30;
  bool shoulders = true;
};
struct Actor {
  Actor(const std::string& person, ActorOpt o = {});
  ~Actor();
  N node;                                    // add this to the world or to a car
  Actor& key(Key k);
  /** Blinks at these seconds. Once a scene places blinks, the automatic ones stop. */
  Actor& blink(std::vector<double> at);
  /** Puts the sunglasses on: the hand comes up with them, sets them on the nose, a glint runs across, the hand goes back to where it was. dur = until they sit; the hand is back 0.35 s later. */
  Actor& putOnShades(double t, double dur = 0.75);
  /** From standing beside the open door into the seat (positions in the space of `at`). Call seatDriver() too: it hands the size. Or use getIn(), which does both. */
  Actor& sitDown(double t, vec3 seat, double dur = 0.7);
  /** Press something and let go again: the hand arrives at t, pushes for hold seconds. The next press or grip key moves it on. left: the hand on the picture's left (seen from the passenger's side that is his right one). */
  Actor& press(double t, vec3 point, double hold = 0.14, double travel = 0.28, bool left = false);
  /** Call once: hooks the figure up so it updates itself every frame. */
  void live(World& w);
  void update(double t, World& w);
  vec3 placeAt(double t) const;              // where the keys put him at that time (space of `at`)
  double headAbove() const;                  // metres from the figure's origin (seat cushion or ground) to the middle of the head, in the pose of the first key
  struct Impl; std::unique_ptr<Impl> impl;
};
struct Car;
/** Puts somebody behind the wheel: hip on the seat, sized so the head sits at the car's driverHead, both hands on the rim. Call after the keys are set and before live(). */
void seatDriver(Actor& a, const Car& c);
/**
 * Struts to the car and gets in. Add the actor's node to the car's node: every position is in car space (nose +x, the driver's side is -z, the road is y = 0).
 *   auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.armsFront = 0.12})); truck->node->add(leo->node);
 *   getIn(*leo, *truck, {.from = {2.6, 0, -2.4}, .beside = {0.1, 0, -1.5}, .start = 0, .arrive = 1.4, .sit = 1.75}); leo->live(*w);
 * More keys (faces, looks) can be added before or after. He is in the seat, hands on the wheel, at sit + dur.
 */
struct GetIn { vec3 from, beside; double start = 0, arrive = 1.4, sit = 1.7, dur = 0.7; std::string face = "smug"; };
void getIn(Actor& a, const Car& c, GetIn o);
/** Only an arm and its hand, big in the picture: for a camera that looks over his arm onto a panel. Points in the space of `parent` (the car's node). The arm comes from `elbow` and presses one point after the other; the last one is held until the end.
 *   pressArm(*w, truck->node, {{0.25, b[0]}, {0.7, b[1]}, {1.15, b[2], 9}}, {.elbow = {0.1, 0.75, -0.2}}); */
struct Press { double t; vec3 point; double hold = 0.14; };        // t: the fingertip touches; hold: seconds it stays down
struct PressArmOpt { vec3 elbow{0, 0.7, 0}; std::string person = "leo"; vec3 normal{-0.94, 0.34, 0}; double size = 1, enter = 0; };  // normal: out of the panel, toward the hand. enter: when the arm starts to come in
std::shared_ptr<void> pressArm(World& w, N parent, std::vector<Press> list, PressArmOpt o = {});
/**
 * Hit by a shockwave at tHit: walks or stands, is thrown along dir (world, on the ground), tumbles, lands, looks up and moves on. Everybody lands well.
 *   how: "roll" (head over heels once, comes down sitting, dazed), "cartwheel" (arms and legs out like a star, once round, lands on his feet, staggers), "slide" (sits down and slides away on the bottom, legs up),
 *        "cling" (grabs the post at `post` and stands out from it like a flag, to the side of the picture that dir points to; sags, feet down, staggers, keeps holding on), "hat" (leans into it, slides back on his heels, the hat flies off, runs after it)
 *   He sees it coming 4 frames before tHit, leans back with his arms up, then flies ONE arc and comes down with a squash, a small bounce and a few puffs of dust.
 *   power 1 = thrown about 3 m along dir. How far that is in the picture depends on dir: straight at the lens he only gets bigger, so give it a good part sideways
 *   blown(*w, "gus", {4, .15, -6}, 1.0, {1, 0, -0.3}, 1.0, {.how = "hat", .walkFrom = vec3{2, .15, -6}});
 */
struct BlownOpt { std::string how = "roll"; std::optional<vec3> walkFrom; std::string face = "content", pose = "relaxed"; vec3 post{0, 0, 0}; double h = 1; double land = 0; bool hat = false; std::optional<vec3> lookAfter; double lookTime = 0, grip = 0.98; std::optional<vec3> hatTo; };  // lookAfter: a point in the world he turns his head to when it is over, lookTime seconds after the hit (0 = as soon as he has settled). grip: height of the hands on the post. hatTo: where the hat comes to lie, whole and flat (left out: a metre from where he ends up, on the side he came from). walkFrom: walks from there and is at `at` when it hits him. land: ground height where he comes down, counted from at.y. hat: wears one (it flies off)
std::shared_ptr<Actor> blown(World& w, const std::string& person, vec3 at, double tHit, vec3 dir, double power = 1, BlownOpt o = {});
/** Somebody walking from a to b at a speed (metres a second), in one line: walker(*w, "ivy", {-9, .15, 7}, {6, .15, 7}, 1.2). */
struct WalkOpt { double start = 0; bool underway = true; std::string face = "content", pose = "relaxed"; double h = 1; };  // start: when he is at a. underway: already walking when the scene begins; false = stands at a until start
std::shared_ptr<Actor> walker(World& w, const std::string& person, vec3 a, vec3 b, double speed = 1.2, WalkOpt o = {});
/** Draw one figure flat onto a canvas (character sheets, tests). origin = neck for seated, ground between the feet for standing. */
void drawPerson(Canvas& c, const std::string& person, const Key& state, double x, double y, double scale, bool seated, const FaceLight& light, double lightAngle = 140);
vec2 headPlace(const std::string& person, const Key& state, bool seated);
std::vector<std::string> peopleNames(); std::vector<std::string> faceNames(); std::vector<std::string> poseNames();
}  // namespace rk
