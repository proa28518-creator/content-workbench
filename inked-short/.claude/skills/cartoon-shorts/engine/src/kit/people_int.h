// Private to the people_*.cpp files. How a figure is put together, from the outside in:
//   Cast (what somebody looks like) + Pose (numbers for spine, arms, legs) + Face (numbers for eyes, brows, mouth)
//   -> Fig (one frame, everything numeric, so any two frames can be mixed) -> drawFigure() paints it.
// Units: head radius = 100. x to the picture's right, y down, z toward the viewer.
#pragma once
#include <cstring>
#include <map>
#include "people.h"

namespace rk::people {
inline const char* INK = "#33262a";       // warm brown-black of every outline
inline const char* INK_FAR = "#6d5458";   // limbs on the far side of the body are lighter

/** Mix two structs made only of doubles. */
template <class T> T mixNumbers(const T& a, const T& b, double k) {
  static_assert(sizeof(T) % sizeof(double) == 0); constexpr size_t n = sizeof(T) / sizeof(double);
  double x[n], y[n]; std::memcpy(x, &a, sizeof(T)); std::memcpy(y, &b, sizeof(T));
  for (size_t i = 0; i < n; i++) x[i] = lerp(x[i], y[i], k);
  T r; std::memcpy(&r, x, sizeof(T)); return r;
}

std::vector<vec2> resample(const Pts& p, int count);         // evenly spaced points along a smooth line

// ------------------------------------------------------------------ face
/** An open eye: a dark oval, cut from above by the upper lid and from below by the cheek, or a small pupil in a white ring (shock). y values are head units. */
struct Ball {
  double y = 17.6, rx = 10, ry = 13.6;                      // the dark oval
  double lid = 1, lidY = 10, lidLen = 25, lidW = 5.8, lidTilt = 0, lidArc = 0;  // lidArc: the lid curves up in the middle, friendlier than a bar. lid = 0: no lid line. lidTilt: inner end lower (positive, angry) or higher (sad)
  double cheek = 0, cheekY = 20;                            // smiling cheek pushing up from below
  double ring = 0, squash = 1;                              // white of a wide open eye (radius)
  double glint = 3.6, glintX = 3, glintY = -3.6;
  double look = 0;                                          // how far a full gaze moves the pupil, units. 0 = the usual 6.5 (9.5 in a white ring)
};
enum class EyeKind { Ball, Arc, Down, Closed, Pinch };       // Arc = happy ^, Down = asleep, Pinch = > <
struct Eye { EyeKind kind = EyeKind::Ball; Ball b; double y = 14, len = 30, w = 5.6; double open = 1; };  // open: 0 = squeezed to a line while one kind changes into another
struct Brow { double x = 26, y = -10, rot = 0, len = 35, w = 9.4, arch = 4, w0 = 4.8, w1 = 4.6, rest = 0; };   // x is mirrored for the left one. rot: positive = clockwise. rest = 1: the brow lies on the rim of the glasses (or of the wide eye), wherever that is
constexpr int LIP = 41;                                     // points along each lip
struct Lips { double x = 0, y = 52, rot = 0, line = 1.6; double top[LIP][2], bot[LIP][2]; };               // every mouth is an upper and a lower edge, so any mouth can turn into any other
enum class Inside { Ink, Open, Grin, Laugh, Grid, Scream, Sneer };   // what shows between the lips
struct Mouth { Lips l; Inside in = Inside::Ink; int teeth = 4; bool tick = false; double wave = 0; };   // wave: a tremble in units. A pen line keeps its shape and quivers, clenched teeth rattle
/** What the skin does round an expression, 0..1: crease = frown lines between the brows, dimple = the fold beside a raised corner of the mouth, jaw = how far the chin drops (units: it stretches the head). */
struct Skin { double crease = 0, dimple = 0, jaw = 0; };
struct Face { Eye eyeL, eyeR; Brow browL, browR; Mouth mouth; bool sweat = false; Skin skin; };

const Eye& eyeOf(const std::string& name);
std::array<Brow, 2> browsOf(const std::string& name);
const Mouth& mouthOf(const std::string& name);
const Face& faceOf(const std::string& name);
std::string talkMouth(const std::string& mood, double t);   // the mouth a talking face shows at time t
Eye mixEye(const Eye& a, const Eye& b, double k);
Mouth mixMouth(const Mouth& a, const Mouth& b, double k);

/** Round glasses. The lenses sit on the eyes, the arms run back to the ears. */
struct Glasses { bool on = false; double r = 28, w = 3.7; std::string col = "#584b4d", tint = "#e4eef2"; bool dark = false; };
/** Everything the face needs to know about the head it is on. */
struct FaceView { double yaw = 0, pitch = 0, eyeX = 28, eyeY = 0, eyeS = 1, browY = 0, browTop = -1e9, mouthY = 0; vec2 gaze; double blink = 0, sweat = 0, sweatSize = 1, glassesAt = 1, lift = 0, time = 0, bold = 1; Glasses glasses; Rgba skin; double shades = 0, glint = -1, slam = 0; bool shadesHere = false; };   // shades: 0 none, 1 on the face, 1.25 slipped. shadesHere: draw them here (not in the hand)
void drawFace(Canvas& c, const Face& f, const FaceView& v);
/** A point on the head ball (x, y in units, on the front half) after the head has turned. z < 0 = behind. */
vec3 onHead(double x, double y, double yaw, double pitch, double r = 106);
vec3 turnHead(vec3 p, double yaw, double pitch);
/** The wraparound sunglasses, drawn round a head ball of radius 100 at the origin, so they turn exactly like the head. on: 1 = on the eyes, 1.25 = slipped. glint: -1 none, 0..1 place of the sun on its way across. inHand: nothing hides the arms */
void drawShades(Canvas& c, double yaw, double pitch, double on, double glint, bool inHand);
double shadesLow(double on);                                        // a mouth has to stay below this
double shadesTop(double lonDeg, double on);                         // upper edge in head units: the brows lie on it
vec2 shadesHinge(double yaw, double pitch, double on);              // where the hand holds them: the lower corner on the picture's right

// ------------------------------------------------------------------ looks
/** Hair is a cap grown on the head ball, so it turns with the head: a hairline (longitude in degrees, height in units, corner) plus locks with depth. */
struct P3 { double x, y, z; int corner = 0; double zr = 1e9; };   // zr: depth used when the head turns to the picture's right. From the front depth does not show, so a lock can lean forward both ways
struct Lock { std::vector<P3> p; bool behind = false; std::vector<std::vector<P3>> strands; std::vector<P3> shine; double sway = 0; };  // sway: how much it trails behind a quick move
struct Hair {
  bool on = false; std::string col = "#6f4a2c", dark = "#40291a", hi = "#8d6540"; std::vector<P3> line;   // x = longitude, y = height; z unused
  double volume = 4, top = 4; int bumps = 0; double bump = 0; std::vector<Lock> locks; std::vector<std::vector<P3>> strands; double dots = 0;
  std::vector<std::vector<P3>> closeStrands, closeShine; double ragged = 0;   // only seen from close by (Fig::close): curl lines, light on them (points on the head, in units), uneven outline
};
struct Body { double wt = 55, wm = 62, wb = 64, h = 184, t = 5.6, cr = 0.6, ch = 0.16; std::string col = "#888888"; double flap = 0, ripple = 0; };  // flap, ripple: the hem swings to one side / waves, units. half widths at shoulder, middle, hip; height; outline; how round the bottom is
struct Fig;
/** No head is a circle: flat stretches and soft corners, as if cut out with scissors. Wobbles of 2 to 6 waves round the head: strength in % of the radius, place in degrees (measured on 26 large heads: 1.6, 1.7, 1.4, 1.6, 0.9 %). */
struct HeadCut { double k[5][2] = {{1.6, 20}, {1.9, -14}, {1.5, 38}, {1.7, 12}, {0.9, -8}}; };
struct Cast {
  std::string name; Body body; Hair hair; Glasses glasses; double legs = 225, h = 1, eyeX = 28, eyeY = 0, eyeS = 1, browY = 0, mouthY = 0, browTop = -1e9;   // browTop: a fringe stops the brows from going higher
  std::function<void(Canvas&, const Body&, double yaw)> outfit;   // drawn inside the torso, origin at the neck
  std::function<void(Canvas&, double yaw, double pitch)> extra;   // on the head, over everything (moustache, earrings, headphones)
  std::string brow = "";                                          // brow colour, default ink
  HeadCut cut;
};
const Cast& castOf(const std::string& name);
std::vector<std::string> castNames();

// ------------------------------------------------------------------ poses
struct Arm { double x = 42, y = 108, bend = 9; Pts path; };  // hand from the shoulder and how far the elbow bows out, or a drawn path from the neck
struct Leg { double x = 31, lift = 0, toe = 1, knee = 5; Pts path; };  // foot from the hip line, or a drawn path from the hip
struct Pose {
  double lean = 0, dy = 0, tilt = 0, hx = 0, hy = 0, yaw = 0, pitch = 0, crouch = 0; bool seat = false;
  Arm armL{-42}, armR; Leg legL{-31, 0, -1}, legR; std::string near, far, farLeg;  // "L", "R", "LR": arms drawn on the card in front of the wheel, limbs behind the body
  bool floor = false;                                               // sits or lies on the ground: the origin is under the seat of the trousers
  double strut = 0;                                                 // 1 = walks with his chest out and a swing in the shoulders
  double growL = 1, growR = 1;                                      // the hand is this much bigger than the shoulder end: reaching toward a wide lens
};
const Pose& poseOf(const std::string& name);
std::vector<std::string> poseList(); std::vector<std::string> faceList();

// ------------------------------------------------------------------ line weights (head radius = 100). Four levels, or the figure looks flat:
//   contour of head and body  4 on the lit side, up to 16 on the shade side   ink
//   parts lying on top        1.5 to 3, heavier below                        ink (belts, collars, button rings)
//   seams and pockets         1.3 to 2.2, thinning out at the ends            darker shade of the cloth
//   stitches and light        1 to 2, dashed or tapered                       lighter shade of the cloth
constexpr double THIN = 4.2, FAT = 9.5;
/** A line with pressure: thin where the pen lands and lifts, fuller in between, never perfectly even. */
void penStroke(Canvas& c, const Pts& p, Rgba col, double w, double ends = 0.45);
/** A piece of clothing lying on another: thin line all round, heavier on its lower side. */
void piece(Canvas& c, const std::function<void()>& shape, Paint fill, Rgba ink, double thin = 1.3, double heavy = 2.2, vec2 toward = {0.35, 0.94});
void button(Canvas& c, double x, double y, double r, Rgba col, double squeeze = 1);
/** Flecks and short threads, so cloth is not a flat fill. */
void weave(Canvas& c, const Body& b, Rgba dark, Rgba light, int seed, double amount = 1);

/** One frame of a figure. */
constexpr int LIMB = 21;
struct Spine { double lean = 0, dy = 0, tilt = 0, hx = 0, hy = 0, yaw = 0, bodyYaw = 0, pitch = 0, hipY = 0, growL = 1, growR = 1; double armL[LIMB][2], armR[LIMB][2], legL[LIMB][2], legR[LIMB][2]; };
/** How a round ball has to be drawn on the paper so that the lens shows a circle: near the edge of a wide picture everything flat is stretched outward, a real ball is not. */
struct Round { double a = 1, b = 0, c = 0, d = 1; };
struct Fig {
  Spine s; Face face; Round ballL, ballR; vec2 gaze; double sweat = 0, sweatSize = 1, blink = 0, glasses = 1, hairLag = 0, time = 0, browL = 0, browR = 0, wind = 0, squeeze = 0, bold = 1, tremor = 0, hairUp = 0; bool lap = false;  // bold: brows, mouth and pupils a little heavier when the head is small on screen
 
  bool nearL = false, nearR = false, farL = false, farR = false, farLegL = false, farLegR = false, belt = false, holdL = false, holdR = false; int beltDir = 1; double ceiling = -1e9; vec2 wall;
  double flap = 0; double shades = 0, inHand = 0, glint = -1, slam = 0, close = 0, strut = 0, hat = 0; vec2 fingerL, fingerR; bool buckleBack = false;   // inHand: the right hand carries the sunglasses. slam: pressed back into the seat. close: 0 far away, 1 full-frame close-up (more hair detail). finger: from the middle of the hand to the tip of the index finger, (0, 0) = none. hat: 1 = wears one
   // hold: this hand is on a 3D thing, so a far hand too must show in front of it. ceiling: tall hair flattens under this height (car roof). wall: how far the inked side of the cut-out shows
};
Spine spineOf(const Cast& c, const Pose& p);
Spine mirrored(Spine s);                                          // the same pose seen in a mirror
/** One moment of a walk. Everything is seen on the drawing card: ahead.x = walking to the picture's right (1) or left (-1), ahead.y = toward the viewer (1) or away (-1). */
struct Foot { vec2 at; double heel = 0, toe = 0, air = 0; };        // where the sole is (units), heel lifted off, toe pointing down (+) or up (-), 0..1 how high in its swing
struct Stride { vec2 ahead{1, 0}; double phase = 0, power = 1; Foot foot[2]; double strut = 0; };
void walkPose(const Cast& c, Spine& s, const Stride& w);           // legs to the feet, arms against the legs, bob, lean, face in the walking direction
void moveHand(Spine& s, bool left, vec2 d);                        // shift a hand by d; the shoulder stays, the elbow follows
struct Light { double ang = 140, amt = 0.8, body = 0.3; Rgba skin = "#fcf1de", shade = "#b4bfe6", bodyCol = "#4a5a8a"; };  // ang = where the shade lies, degrees clockwise from the right
enum class Layer { All, Body, Near };
/** Origin: ground between the feet (standing) or the seat cushion (seated). bodyOn = false: head only. */
void drawFigure(Canvas& c, const Cast& who, const Fig& f, const Light& L, Layer layer, bool bodyOn = true);
void drawLap(Canvas& c, const Pts& p, bool far);                    // one leg of a driver, seen from the side (lap: the figure leaves its own legs out)
/** One moment of being blown away, drawn for a flight to the picture's right. */
struct Stunt { std::string how; double tHit = 1e9, power = 1, land = 0; vec3 dir{1, 0, 0}, post; std::optional<vec3> lookAfter; double lookTime = 1.3, grip = 0.98; };
struct Move {
  Spine s; double mix = 0, along = 0, high = 0, spin = 0;           // mix: how much of it over the acting. along: metres down the wind, high: metres between his lowest point and the ground
  double air = 0, mid = 0;                                          // air = 1: in flight, the middle of his body is `mid` units up, whatever his arms and legs do: that is what makes a clean arc
  double hang = 0, reach = 0; bool grabs = false;                   // grabs: both hands on the post, his hips `reach` metres from it. hang = 1: held by the hands only, and he turns round them
  double squash = 0, flap = 0;                                      // flattened by the ground (0.2 = 20 % lower), swing of the hem
};
constexpr double SEES = 0.15;                                       // he sees it coming this long before it hits
Move stuntAt(const Stunt& q, const Cast& who, double u);            // u: seconds since the blast, from -SEES on
vec2 middleOf(const Cast& c, const Spine& s);                       // the point he tumbles round
double lowest(const Cast& c, const Spine& s, double spinDeg);       // the lowest bit of him after turning by spin round middleOf(), units, down is positive
vec2 neckOf(const Cast& c, const Spine& s);
struct HeadAt { vec2 p; double rot = 0, yaw = 0, pitch = 0; };      // middle of the head on the paper, how it leans and turns
HeadAt headAt(const Cast& c, const Fig& f);
HeadAt shadesAt(const Cast& c, const Fig& f);                       // the head the sunglasses think they sit on: in the hand, on the way, or the real one
void reachArm(double arm[LIMB][2], vec2 to, double side, double k);   // bends an arm so its hand is at `to`; side: -1 left, 1 right. k: how much of this instead of the pose
void carryShades(const Cast& c, Fig& f);                            // brings the right hand to them
void drawHat(Canvas& c, double yaw, const Light& L, double tumble = 12);   // a straw boater round a head at the origin. tumble: degrees it is tipped toward us. 12 = worn, 90 = we look down on its top, 270 = into the hollow, any angle in between
}  // namespace rk::people
