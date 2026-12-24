// Poses: a few numbers for spine, arms and legs, turned into one Spine (21 points per limb), so any pose can ease into any other.
#include <stdexcept>
#include "people_int.h"

namespace rk::people {
static Arm hand(double x, double y, double bend) { Arm a; a.x = x; a.y = y; a.bend = bend; return a; }
static Arm path(Pts p) { Arm a; a.path = std::move(p); return a; }
static Leg legPath(Pts p) { Leg l; l.path = std::move(p); return l; }
static Pts mirror(Pts p) { for (auto& q : p) q.x = -q.x; return p; }
static Pose arms(Arm l, Arm r, double tilt = 0, double lean = 0) { Pose p; p.armL = l; p.armR = r; p.tilt = tilt; p.lean = lean; return p; }

// ------------------------------------------------------------------ sitting in a car. Arm points count from the neck, leg points from the seat cushion
static const Pts THIGH_NEAR{{20, -6}, {92, 2}, {152, 38}, {178, 98}, {198, 128, 1}, {226, 116}}, THIGH_FAR{{34, -14}, {112, -12}, {166, 12}, {204, 74}, {222, 100, 1}, {250, 88}};
/** Car faces right in the picture: the camera is on the passenger side. */
static Pose sitRight(Pts armL, Pts armR, const char* near, const char* far) {
  Pose p; p.seat = true; p.lean = -10; p.yaw = 0.27; p.pitch = -0.6; p.tilt = 4; p.hx = 2; p.hy = 4; p.armL = path(armL); p.armR = path(armR); p.legL = legPath(THIGH_NEAR); p.legR = legPath(THIGH_FAR); p.near = near; p.far = far; p.farLeg = "R"; p.growL = 1.12; return p;
}
/** Car faces left: the camera is at the driver's own window. */
static Pose sitLeft(Pts armL, Pts armR) {
  Pose p; p.seat = true; p.lean = 9; p.yaw = -0.24; p.pitch = -0.6; p.hx = -4; p.hy = 4; p.armL = path(armL); p.armR = path(armR); p.legL = legPath(mirror(THIGH_FAR)); p.legR = legPath(mirror(THIGH_NEAR)); p.near = "R"; p.far = "L"; p.farLeg = "L"; p.growR = 1.4; return p;
}
/** Seen from the dashboard, through the windscreen. */
static Pose sitFront(Pts armL, Pts armR, double hy = 2) {
  Pose p; p.seat = true; p.pitch = -0.5; p.tilt = 3; p.hy = hy; p.armL = path(armL); p.armR = path(armR); p.legL = legPath({{-20, -4}, {-24, 40}, {-28, 120}, {-30, 190}}); p.legR = legPath({{20, -4}, {40, 30}, {58, 84}, {70, 150}}); p.near = "LR"; p.growL = p.growR = 1.16; return p;
}
static const std::map<std::string, Pose>& poses() {
  static const std::map<std::string, Pose> lib = [] {
    std::map<std::string, Pose> m;
    m["stand"] = Pose{}; m["relaxed"] = arms(hand(-46, 98, 14), hand(46, 98, 14)); m["hipsHands"] = arms(hand(-34, 92, 44), hand(34, 92, 44)); m["handOnHip"] = arms(hand(-42, 108, 9), hand(34, 92, 48));
    m["armsUp"] = arms(hand(-104, -92, -34), hand(104, -92, -34), -3); m["point"] = arms(hand(-42, 108, 9), hand(118, -18, 14), 0, 2); m["wave"] = arms(hand(-42, 108, 9), hand(108, -98, -44)); m["shrug"] = arms(hand(-78, 10, 34), hand(78, 10, 34)); m["shrug"].hy = 6;
    m["think"] = arms(hand(-14, 88, 26), hand(-22, 12, 56), 6); m["pockets"] = arms(hand(-24, 118, 30), hand(24, 118, 30)); m["holdPhone"] = arms(hand(-42, 104, 12), hand(-34, 44, 46), 5); m["slump"] = arms(hand(-8, 104, 6), hand(8, 104, 6), 10, 5); m["slump"].pitch = 0.5;
    m["driveR"] = sitRight({{-24, 18}, {-6, 74}, {34, 100}, {82, 98}, {128, 92}}, {{34, 12}, {78, 40}, {124, 52}}, "L", "R");                 // both hands on the wheel
    m["driveROne"] = sitRight({{-24, 18}, {-19, 78}, {14, 112}, {74, 113}, {132, 110}}, {{22, 10}, {27, 66}, {14, 108}, {0, 136}}, "LR", "");   // one on the wheel, one in the lap
    m["driveL"] = sitLeft({{-40, 24}, {-82, 22}, {-118, -8}}, {{44, 18}, {59, 86}, {56, 142}, {26, 156}, {-146, 88}});                        // hands at ten and four
    m["driveLTen"] = sitLeft({{-40, 24}, {-82, 12}, {-114, -26}}, {{44, 18}, {50, 78}, {44, 114, 1}, {-30, 80}, {-126, 30}});                  // hands at ten and two
    m["driveLReach"] = sitLeft({{-42, 24}, {-100, 42}, {-150, 42}, {-184, 22}}, {{36, 38}, {-10, 60}, {-80, 66}, {-140, 58}, {-182, 36}});      // arm straight over the top of the wheel
    m["driveFront"] = sitFront({{-46, 14}, {-96, 72}, {-100, 132}, {-66, 186}}, {{46, 14}, {90, 70}, {92, 130}, {66, 184}});
    m["driveFrontTense"] = sitFront({{-46, 14}, {-98, 52}, {-104, 112}, {-46, 160}}, {{46, 14}, {98, 52}, {104, 112}, {50, 160}}, 8);          // elbows up, shoulders tight, hands close together

    // pressed back into the seat: shoulders up, arms stiff on the wheel (they are pulled straight by Key::slam)
    m["slammed"] = sitFront({{-48, 10}, {-80, 60}, {-88, 110}, {-62, 160}}, {{48, 10}, {80, 60}, {88, 110}, {62, 160}}, 12); m["slammed"].pitch = -3.4; m["slammed"].tilt = -2;
    m["strut"] = arms(hand(-52, 90, 26), hand(52, 90, 26), 3, 0); m["strut"].strut = 1; m["strut"].pitch = -1.6;
    // getting into a car whose nose points to the picture's left: a foot goes in and the head dips, then he drops
    { Pose p = arms(path({{-42, 18}, {-88, 20}, {-128, -24}}), path({{44, 18}, {70, 78}, {58, 128}}), -10, -14); p.crouch = 26; p.yaw = -0.35; p.pitch = 0.8; p.hy = 8; p.legL = legPath({{-18, -6}, {-74, 34}, {-84, 104}, {-92, 150, 1}, {-116, 146}}); p.legR = legPath({{18, -6}, {34, 100}, {22, 200}, {20, 232, 1}, {-2, 234}}); m["stepIn"] = p; }
    { Pose p = arms(path({{-40, 24}, {-92, 40}, {-134, 22}}), path({{44, 18}, {84, 66}, {66, 124}}), -16, -20); p.crouch = 84; p.yaw = -0.45; p.pitch = 1.4; p.hy = 14; p.legL = legPath({{-18, -6}, {-98, 0}, {-136, 60}, {-150, 116, 1}, {-176, 110}}); p.legR = legPath({{18, -6}, {-34, 52}, {-10, 130}, {-14, 172, 1}, {-38, 174}}); m["duck"] = p; }
    // hit by a shockwave from the left: everything here is drawn for a flight to the right
    { Pose p = arms(path({{-42, 18}, {-96, 6}, {-122, -58}}), path({{44, 16}, {98, -8}, {116, -80}}), 9, 13); p.yaw = -0.55; p.hy = 6; p.legL = legPath({{-20, -6}, {-66, 62}, {-62, 134}, {-76, 164, 1}, {-100, 152}}); p.legR = legPath({{20, -6}, {16, 110}, {36, 216}, {38, 248, 1}, {62, 250}}); m["seesIt"] = p; }    // oh no
    { Pose p = arms(path({{-40, 18}, {-78, 58}, {-122, 12}}), path({{40, 24}, {-10, 78}, {-120, 52}}), -4, -16); p.crouch = 70; p.yaw = -0.5; p.hy = 10; p.legL = legPath({{-20, -6}, {-86, 62}, {-40, 142}, {-44, 178, 1}, {-68, 176}}); p.legR = legPath({{20, -6}, {74, 70}, {52, 146}, {58, 180, 1}, {84, 178}}); m["hugLow"] = p; }     // feet down, knees give
    { Pose p = arms(path({{-38, 18}, {-96, 24}, {-150, 0}}), path({{40, 22}, {-20, 62}, {-104, 60}}), 12, 26); p.yaw = -0.35; p.legL = legPath({{-18, -6}, {-84, 24}, {-140, 4}, {-172, -14, 1}, {-182, -38}}); p.legR = legPath({{18, -6}, {-46, 54}, {-112, 52}, {-150, 44, 1}, {-160, 20}}); m["flyBack"] = p; }
    { Pose p = arms(path({{-36, 30}, {-84, 70}, {-104, 118}}), path({{36, 34}, {-10, 104}, {-88, 134}}), -22, -34); p.floor = true; p.yaw = -0.7; p.pitch = 2; p.hy = 18; p.legL = legPath({{-14, -10}, {-92, -92}, {-124, -40}, {-104, -2, 1}, {-128, 4}}); p.legR = legPath({{14, -10}, {-62, -84}, {-102, -34}, {-78, 0, 1}, {-102, 8}}); m["tuck"] = p; }
    { Pose p = arms(path({{-44, 14}, {-96, -26}, {-146, -72}}), path({{44, 14}, {96, -26}, {146, -72}})); p.legL = legPath({{-20, -6}, {-64, 84}, {-108, 170}, {-124, 202, 1}, {-146, 194}}); p.legR = legPath({{20, -6}, {64, 84}, {108, 170}, {124, 202, 1}, {146, 194}}); m["star"] = p; }
    { Pose p = arms(path({{-42, 18}, {-88, -34}, {-84, -98}}), path({{44, 16}, {96, -22}, {126, -84}}), 8, 24); p.floor = true; p.yaw = -0.4; p.legL = legPath({{-16, -10}, {-92, -44}, {-164, -84}, {-204, -106, 1}, {-214, -132}}); p.legR = legPath({{10, -10}, {-72, -16}, {-148, -42}, {-192, -56, 1}, {-204, -82}}); m["slideSit"] = p; }
    { Pose p = arms(path({{-42, 20}, {-70, 84}, {-60, 150}}), path({{44, 18}, {86, 86}, {98, 176}}), 6, 9); p.floor = true; p.yaw = -0.3; p.pitch = -2; p.legL = legPath({{-16, -9}, {-84, -16}, {-156, -9}, {-186, -9, 1}, {-192, -34}}); p.legR = legPath({{14, -9}, {-34, -78}, {-82, -22}, {-102, -7, 1}, {-128, -7}}); m["sitFloor"] = p; }
    { Pose p = arms(path({{-30, 6}, {-66, -16}, {-104, -4}}), path({{20, 30}, {-40, 24}, {-104, 22}}), -8, -76); p.yaw = -0.3; p.legL = legPath({{6, -16}, {90, -34}, {166, -8}, {222, -34, 1}, {232, -58}}); p.legR = legPath({{6, 12}, {86, 12}, {160, 44}, {214, 26, 1}, {228, 4}}); m["cling"] = p; }
    { Pose p = arms(path({{-42, 20}, {-86, 44}, {-126, 8}}), path({{40, 24}, {-20, 74}, {-124, 48}}), -8, -7); p.yaw = -0.5; p.legL = legPath({{-20, -6}, {-46, 90}, {-34, 196}, {-36, 226, 1}, {-60, 222}}); p.legR = legPath({{20, -6}, {30, 100}, {14, 200}, {14, 230, 1}, {-8, 230}}); m["hug"] = p; }
    { Pose p = arms(path({{-42, 18}, {-98, 16}, {-96, -52}}), path({{40, 22}, {-26, 58}, {-92, -8}}), -14, -26); p.crouch = 22; p.yaw = -0.5; p.pitch = 1; p.legL = legPath({{-20, -6}, {-52, 74}, {-16, 170}, {-2, 208, 1}, {-28, 200}}); p.legR = legPath({{20, -6}, {34, 90}, {84, 170}, {108, 210, 1}, {84, 196}}); m["brace"] = p; }
    { Pose p = arms(path({{-44, 14}, {-100, 10}, {-150, -14}}), path({{44, 14}, {96, 40}, {144, 22}}), -8, 7); p.yaw = -0.2; m["wobbly"] = p; }
    m["drive"] = m["driveL"]; return m;   // the usual shot: through his own window
  }();
  return lib;
}
const Pose& poseOf(const std::string& name) { auto it = poses().find(name); if (it != poses().end()) return it->second; std::string s; for (auto& q : poses()) s += (s.empty() ? "" : ", ") + q.first; throw std::runtime_error("no pose called '" + name + "'. Have: " + s); }
std::vector<std::string> poseList() { std::vector<std::string> r; for (auto& q : poses()) r.push_back(q.first); return r; }

// ------------------------------------------------------------------ pose -> spine
static vec2 turn(double x, double y, double deg) { double a = rad(deg); return {x * std::cos(a) - y * std::sin(a), x * std::sin(a) + y * std::cos(a)}; }
static void store(const Pts& p, vec2 o, double out[LIMB][2]) { auto q = resample(p, LIMB); for (int i = 0; i < LIMB; i++) { out[i][0] = q[i].x + o.x; out[i][1] = q[i].y + o.y; } }
/** Arm hanging from its shoulder: a bow through the elbow, which always points away from the body. */
static void bowArm(const Cast& w, const Pose& p, const Arm& a, int s, vec2 neck, double out[LIMB][2]) {
  double turnIn = 1 - 0.42 * std::fabs(p.yaw); vec2 S = neck + turn(w.body.wt * 0.84 * turnIn * s + p.yaw * 6, 14, p.lean); double L = std::hypot(a.x, a.y); if (L < 1) L = 1;
  vec2 e{a.x * 0.5 + a.y / L * a.bend * s, a.y * 0.5 - a.x / L * a.bend * s}, k{2 * e.x - a.x / 2, 2 * e.y - a.y / 2};
  Pts q; for (int i = 0; i <= 8; i++) { double t = i / 8.0, u = 1 - t; q.push_back({S.x + 2 * u * t * k.x + t * t * a.x, S.y + 2 * u * t * k.y + t * t * a.y}); } store(q, {}, out);
}
static void standLeg(const Leg& l, int s, double hipY, double yaw, double out[LIMB][2]) {
  double hx = s * 21 * (1 - 0.42 * std::fabs(yaw)), hy = hipY - 6, fx = l.x, fy = -l.lift, mx = (hx + fx) / 2 + l.knee * (std::fabs(yaw) > 0.5 ? 1 : s), my = (hy + fy) / 2;
  store({{hx, hy}, {lerp(hx, mx, 0.62), lerp(hy, my, 0.56)}, {lerp(mx, fx, 0.45), lerp(my, fy, 0.5)}, {fx, fy - 7, 1}, {fx + l.toe * 23, fy - 5 + (l.lift ? 6 : 0)}}, {}, out);
}
Spine spineOf(const Cast& w, const Pose& p) {
  Spine s; s.lean = p.lean; s.dy = p.dy; s.tilt = p.tilt; s.hx = p.hx; s.hy = p.hy; s.yaw = s.bodyYaw = p.yaw; s.pitch = p.pitch; s.hipY = (p.seat || p.floor ? 0 : -(w.legs - p.crouch)) + p.dy; s.growL = p.growL; s.growR = p.growR;
  vec2 neck = neckOf(w, s); auto arm = [&](const Arm& a, int side, double out[LIMB][2]) { if (a.path.empty()) bowArm(w, p, a, side, neck, out); else store(a.path, neck, out); };
  auto leg = [&](const Leg& l, int side, double out[LIMB][2]) { if (l.path.empty()) standLeg(l, side, s.hipY, p.yaw, out); else store(l.path, {0, s.hipY}, out); };
  arm(p.armL, -1, s.armL); arm(p.armR, 1, s.armR); leg(p.legL, -1, s.legL); leg(p.legR, 1, s.legR); return s;
}
Spine mirrored(Spine s) {
  Spine m = s; m.lean = -s.lean; m.tilt = -s.tilt; m.hx = -s.hx; m.yaw = -s.yaw; m.bodyYaw = -s.bodyYaw; std::swap(m.growL, m.growR);
  for (int i = 0; i < LIMB; i++) for (int j = 0; j < 2; j++) { double k = j ? 1 : -1; m.armL[i][j] = k * s.armR[i][j]; m.armR[i][j] = k * s.armL[i][j]; m.legL[i][j] = k * s.legR[i][j]; m.legR[i][j] = k * s.legL[i][j]; } return m;
}
void moveHand(Spine& s, bool left, vec2 d) { auto* a = left ? s.armL : s.armR; for (int i = 0; i < LIMB; i++) { double k = smoothstep(0, 1, i / double(LIMB - 1)); a[i][0] += d.x * k; a[i][1] += d.y * k; } }
/** Arms swing against the legs, hips rise over the planted foot, the head stays level. The feet come from outside: they stand on real points of the ground. */
void walkPose(const Cast& w, Spine& s, const Stride& q) {
  const double side = std::fabs(q.ahead.x), dir = q.ahead.x < 0 ? -1 : 1, k = q.power, high = std::cos((q.phase - 0.27) * 4 * PI);
  const double face = clamp(std::atan2(q.ahead.x, q.ahead.y) / 0.95, -1.25, 1.25);                         // walking away he still shows a cheek: a back of the head says nothing
  s.yaw = clamp(s.yaw + face * k, -1.4, 1.4); s.bodyYaw = clamp(face, -1.1, 1.1) * k; s.lean += q.ahead.x * 3.5 * k; s.tilt += std::sin(q.phase * 2 * PI) * 1.6 * k;
  s.hipY += (8 - 7 * high) * k; s.hy += 2.4 * high * k;                                                     // legs spread = low, legs together = high
  if (q.strut > 0) { const double g = q.strut * k, beat = std::sin(q.phase * 4 * PI); s.lean -= q.ahead.x * 9 * g; s.hy -= (3 + 4 * beat) * g; s.hx -= q.ahead.x * 3 * g; s.tilt += (std::sin(q.phase * 2 * PI) * 5 - q.ahead.x * 5) * g; s.hipY -= 5 * std::fabs(beat) * g; const double front = 1 - side, roll = std::sin(q.phase * 2 * PI); s.lean += roll * 6 * front * g; s.hx += roll * 5 * front * g; }   // chest out, head back, a bounce and a roll of the head on every step
  const vec2 neck = neckOf(w, s); Pose arms; arms.yaw = s.bodyYaw; arms.lean = s.lean;
  for (int i = 0; i < 2; i++) {
    const int out = i ? 1 : -1; const double sw = -std::cos((q.phase + i * 0.5 - 0.1) * 2 * PI) * k;       // +1: this hand is in front
    Arm a; a.x = out * lerp(40, 7, side) + sw * q.ahead.x * 46; a.y = 97 - std::fabs(sw) * 6 * side - sw * q.ahead.y * 15; a.bend = lerp(14, -dir * out * 15.0, side); if (q.strut > 0) { a.x += (sw * q.ahead.x * 20 + out * lerp(24, 6, side) - out * std::max(0.0, sw) * 26 * (1 - side)) * q.strut; a.y -= (14 + lerp(30, 16, side) * std::max(0.0, sw)) * q.strut; a.bend *= 1 + lerp(1.9, 1.1, side) * q.strut; } bowArm(w, arms, a, out, neck, i ? s.armR : s.armL);
    const Foot& f = q.foot[i]; double hx = out * 21 * (1 - 0.42 * std::fabs(s.bodyYaw)), hy = s.hipY - 6, fx = f.at.x, fy = f.at.y - f.heel, knee = 7 + (30 + 22 * q.strut) * f.air, mx = (hx + fx) / 2 + q.ahead.x * knee + (1 - side) * out * 5, my = (hy + fy) / 2 - f.air * (5 * q.ahead.y + 12 * q.strut);
    const double tx = q.ahead.x * 23 + (1 - side) * out * 15, ty = f.toe * 9 + q.ahead.y * 3;
    store({{hx, hy}, {lerp(hx, mx, 0.68), lerp(hy, my, 0.62)}, {lerp(mx, fx, 0.42), lerp(my, fy, 0.46)}, {fx, fy - 6, 1}, {fx + tx, fy - 5 + ty}}, {}, i ? s.legR : s.legL);
  }
}
}  // namespace rk::people
