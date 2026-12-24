// Eyes, brows, mouths, sweat and glasses. A face is only numbers, so every part eases into the next expression instead of jumping.
#include <stdexcept>
#include "people_int.h"

namespace rk::people {
static const Rgba TEETH("#fffaf0"), DARK("#4a1216"), TONGUE("#ee6a78"), WHITE("#fffdf6");

// ------------------------------------------------------------------ placing things on the head ball
vec3 turnHead(vec3 p, double yaw, double pitch) {
  double a = yaw * 0.95, b = pitch * 0.16, x = p.x * std::cos(a) + p.z * std::sin(a), z = -p.x * std::sin(a) + p.z * std::cos(a);  // 0.95: measured, a "yaw" of 1 is 54 degrees
  return {x, p.y * std::cos(b) + z * std::sin(b), z * std::cos(b) - p.y * std::sin(b)};
}
vec3 onHead(double x, double y, double yaw, double pitch, double r) {
  double z = std::sqrt(std::max(0.0, r * r - x * x - y * y * 0.3));  // 0.3: the face is flatter than a ball from top to bottom
  return turnHead({x, y, z}, yaw, pitch);
}

/** n points, evenly spaced, along a smooth line through a few points (corner = 1 keeps a point sharp). */
std::vector<vec2> resample(const Pts& p, int count) {
  std::vector<vec2> d, out; int n = (int)p.size(); auto P = [&](int i) { const P2& q = p[std::clamp(i, 0, n - 1)]; return vec2{q.x, q.y}; };
  for (int i = 0; i + 1 < n; i++) for (int s = 0; s < 16; s++) {
    double t = s / 16.0, t2 = t * t, t3 = t2 * t; vec2 a = P(i - 1), b = P(i), c = P(i + 1), e = P(i + 2); if (p[i].corner) a = b; if (p[i + 1].corner) e = c;
    d.push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - e) * t2 + (b * 3 - a - c * 3 + e) * t3) * 0.5);
  }
  d.push_back(P(n - 1)); std::vector<double> L{0}; for (size_t i = 1; i < d.size(); i++) L.push_back(L.back() + length(d[i] - d[i - 1]));
  size_t j = 0; for (int i = 0; i < count; i++) { double want = L.back() * i / (count - 1); while (j + 2 < L.size() && L[j + 1] < want) j++; double k = L[j + 1] > L[j] ? (want - L[j]) / (L[j + 1] - L[j]) : 0; out.push_back(d[j] + (d[j + 1] - d[j]) * clamp(k)); }
  return out;
}

// ------------------------------------------------------------------ libraries
template <class T> static const T& pick(const std::map<std::string, T>& lib, const std::string& k, const char* what) {
  auto it = lib.find(k); if (it != lib.end()) return it->second;
  std::string s; for (auto& q : lib) s += (s.empty() ? "" : ", ") + q.first; throw std::runtime_error(std::string("no ") + what + " called '" + k + "'. Have: " + s);
}
static Eye ball(Ball b) { Eye e; e.b = b; return e; }
static Eye shape(EyeKind k, double y, double len, double w) { Eye e; e.kind = k; e.y = y; e.len = len; e.w = w; return e; }
const Eye& eyeOf(const std::string& name) {
  static const std::map<std::string, Eye> lib = {
    {"lid", ball({.glint = 0})},                                                                                                    // the resting eye: oval cut flat by a lid bar
    {"bright", ball({.y = 16.5, .ry = 14.5, .lidY = 5.5, .lidLen = 24, .lidW = 5.6, .glint = 4, .glintX = 3.4, .glintY = -5})},   // awake, lid higher
    {"half", ball({.y = 15.7, .lidY = 13, .glint = 0})},
    {"sleepy", ball({.y = 14, .lidY = 14.5, .glint = 0})},
    {"open", ball({.y = 15, .rx = 9, .ry = 14.5, .lid = 0, .lidY = -2, .glintX = 3.2, .glintY = -6})},
    {"oval", ball({.y = 14, .rx = 9, .ry = 14, .lid = 0, .lidY = -2, .glint = 4, .glintX = 3, .glintY = -5.6})},
    {"smile", ball({.y = 14, .ry = 14, .lidY = 7, .lidLen = 26, .lidW = 5.6, .cheek = 1, .cheekY = 27, .glint = 0})},
    {"doubt", ball({.y = 16.5, .rx = 10.4, .ry = 12, .lidY = 13.4, .lidLen = 30, .lidW = 6.4, .lidTilt = 1, .glint = 0})},   // the narrowed eye under a pressed-down brow
    {"tense", ball({.y = 16, .rx = 9.4, .ry = 12, .lidY = 9, .lidW = 6, .lidTilt = 3, .glint = 0})},
    {"squint", ball({.y = 16, .rx = 11, .ry = 10, .lidY = 12, .lidLen = 30, .lidW = 5.4, .lidTilt = 1.5, .cheek = 1, .cheekY = 25, .glint = 0})},
    {"spot", ball({.y = 13.5, .rx = 9, .ry = 10.4, .lid = 0, .lidY = -14, .ring = 20, .glint = 3.2, .glintX = 2.8, .glintY = -3.6, .look = 13})},   // wide awake, looking at something: a big pupil that can go right to the rim
    {"calmOpen", ball({.y = 16.4, .rx = 10, .ry = 14.2, .lidY = 7.4, .lidLen = 27, .lidW = 5, .lidArc = 5.5, .glint = 4, .glintX = 3.2, .glintY = -3})},            // the quiet eye beside a wide one: about 70 % open
    {"nerves", ball({.y = 14, .rx = 6.2, .ry = 9.6, .lid = 0, .lidY = -2, .glint = 2.7, .glintX = 2, .glintY = -4})},                // small pupils: the more white, the more fear
    {"wide", ball({.y = 13, .rx = 6.6, .ry = 6.8, .lid = 0, .lidY = -14, .ring = 20, .glint = 2, .glintX = 2, .glintY = -2.2})},
    {"wideBig", ball({.y = 13, .rx = 4.9, .ry = 5, .lid = 0, .lidY = -16, .ring = 22.5, .glint = 0})},
    {"wideHalf", ball({.y = 14, .rx = 5.6, .ry = 5.8, .lid = 1, .lidY = 6, .lidLen = 38, .ring = 20, .glint = 0})},
    {"dizzyL", ball({.y = 13, .rx = 6.4, .ry = 6.6, .lid = 1, .lidY = 2, .lidLen = 42, .lidW = 5.4, .ring = 20, .glint = 0})}, {"dizzyR", ball({.y = 13, .rx = 5.2, .ry = 5.4, .lid = 0, .lidY = -14, .ring = 21.5, .glint = 0})},   // knocked silly: one lid hangs, the pupils do not agree
    {"sly", ball({.y = 15, .rx = 10.4, .ry = 13, .lidY = 11.6, .lidLen = 31, .lidW = 6, .lidTilt = 0.4, .cheek = 0.35, .cheekY = 27, .glint = 0})},        // self-pleased: heavy lids, half the eye gone
    {"cold", ball({.y = 15.4, .rx = 10.4, .ry = 11.6, .lidY = 10.6, .lidLen = 31, .lidW = 6.4, .lidTilt = 4.2, .glint = 0})},
    {"terror", ball({.y = -8, .rx = 4.1, .ry = 4.3, .lid = 0, .lidY = -44, .ring = 25, .squash = 1.1, .glint = 0})},
    {"arc", shape(EyeKind::Arc, 16, 31, 5.8)}, {"down", shape(EyeKind::Down, 15, 28, 5.4)}, {"closed", shape(EyeKind::Closed, 15, 28, 5.6)}, {"pinch", shape(EyeKind::Pinch, 14, 24, 5.6)},
  };
  return pick(lib, name, "eye");
}
std::array<Brow, 2> browsOf(const std::string& name) {
  using B = std::array<Brow, 2>;
  static const std::map<std::string, B> lib = {
    {"flat", {Brow{.rot = 3}, Brow{.rot = -1}}}, {"calm", {Brow{.y = -10, .rot = 2}, Brow{.y = -9, .rot = 3}}}, {"soft", {Brow{.y = -13, .rot = -8, .arch = 6}, Brow{.y = -13, .rot = 6, .arch = 6}}},
    {"up", {Brow{.y = -21, .rot = -7, .arch = 6}, Brow{.y = -21, .rot = 7, .arch = 6}}}, {"high", {Brow{.y = -28, .rot = -10, .arch = 8}, Brow{.y = -28, .rot = 11, .arch = 8}}},
    {"sad", {Brow{.y = -13, .rot = -22}, Brow{.y = -13, .rot = 22}}}, {"worry", {Brow{.x = 25, .y = -20, .rot = -32, .len = 35, .w = 10, .arch = 5}, Brow{.x = 25, .y = -20, .rot = 34, .len = 35, .w = 10, .arch = 5}}}, {"spot", {Brow{.x = 27, .y = -30, .rot = -7, .len = 36, .w = 10, .arch = 10}, Brow{.x = 27, .y = -30, .rot = 7, .len = 36, .w = 10, .arch = 10}}},
    {"angry", {Brow{.x = 24, .y = -4, .rot = 24, .len = 38, .w = 12}, Brow{.x = 24, .y = -4, .rot = -24, .len = 38, .w = 12}}},
    {"stern", {Brow{.y = -7, .rot = 8}, Brow{.y = -8, .rot = -16}}},
    // one brow shot up, the other a flat line on the rim of the glasses: the distance between the two is the surprise. R / L = side of the picture that goes up
    {"raiseR", {Brow{.x = 27, .y = -6, .rot = 0, .len = 36, .arch = -1.6, .rest = 1}, Brow{.x = 29, .y = -46, .rot = 9, .len = 41, .w = 10.4, .arch = 13, .w0 = 5, .w1 = 5}}},
    {"raiseL", {Brow{.x = 27, .y = -44, .rot = -8, .len = 40, .w = 10.4, .arch = 13, .w0 = 5, .w1 = 5}, Brow{.x = 27, .y = -6, .rot = 0, .len = 36, .arch = -1.6, .rest = 1}}},
    {"dizzy", {Brow{.x = 26, .y = -14, .rot = -16, .len = 36, .arch = 5}, Brow{.x = 27, .y = -28, .rot = 20, .len = 37, .w = 10, .arch = 8}}},
    {"cocky", {Brow{.x = 27, .y = -5, .rot = 7, .len = 38, .w = 9.6, .arch = 3}, Brow{.x = 29, .y = -27, .rot = 8, .len = 40, .w = 10, .arch = 11, .w0 = 5, .w1 = 5}}},
    {"evil", {Brow{.x = 25, .y = -8, .rot = 27, .len = 44, .w = 13, .arch = 5}, Brow{.x = 27, .y = -10, .rot = -23, .len = 44, .w = 13, .arch = 8}}},
    {"horror", {Brow{.x = 27, .y = -50, .rot = -20, .len = 38, .w = 10.6, .arch = 9, .w0 = 5, .w1 = 5}, Brow{.x = 27, .y = -50, .rot = 21, .len = 38, .w = 10.6, .arch = 9, .w0 = 5, .w1 = 5}}},
    {"skeptic", {Brow{.y = -5, .rot = 13}, Brow{.y = -20, .rot = 2, .arch = 7}}},
  };
  return pick(lib, name, "brows");
}

// ------------------------------------------------------------------ mouths as two edges
static void sampleEdge(const Pts& p, double out[LIP][2]) { auto q = resample(p, LIP); for (int i = 0; i < LIP; i++) { out[i][0] = q[i].x; out[i][1] = q[i].y; } }
/** Mouth from its upper and lower edge, both left to right. */
static Mouth lips(Pts top, Pts bot, double y = 52, double line = 1.6, Inside in = Inside::Ink, int teeth = 4, double rot = 0) {
  Mouth m; m.l.y = y; m.l.line = line; m.l.rot = rot; m.in = in; m.teeth = teeth; sampleEdge(top, m.l.top); sampleEdge(bot, m.l.bot); return m;
}
/** Mouth that is one pen line: the two edges lie w apart. */
static Mouth penLine(Pts p, double w, double y = 52, double wave = 0) {
  Mouth m; m.l.y = y; m.l.line = 1.8; m.wave = wave; double c[LIP][2]; sampleEdge(p, c);
  for (int i = 0; i < LIP; i++) {
    int a = std::max(0, i - 1), b = std::min(LIP - 1, i + 1); double dx = c[b][0] - c[a][0], dy = c[b][1] - c[a][1], l = std::hypot(dx, dy); if (l < 1e-6) l = 1;
    double h = w / 2 * (i == 0 || i == LIP - 1 ? 0.55 : 1); m.l.top[i][0] = c[i][0] + dy / l * h; m.l.top[i][1] = c[i][1] - dx / l * h; m.l.bot[i][0] = c[i][0] - dy / l * h; m.l.bot[i][1] = c[i][1] + dx / l * h;
  }
  return m;
}
/**
 * The worried mouth: one pen line with two uneven humps (the second 70 % as high), 16 to 17 % of the head wide, 2.3 % thick, thin at both ends, a little hook where the pen lands.
 * Skin has to show under both humps, otherwise it turns into a moustache. Flat tops and corners: cut with scissors, not a sine wave.
 */
static Mouth wobble() {
  const Pts p{{-18, 4, 1}, {-15.6, 7, 1}, {-12.8, 6.4, 1}, {-6.6, -6, 1}, {-3, -7.4, 1}, {0, -5.4, 1}, {5.2, 5.6, 1}, {7.4, 5.4, 1}, {11, -2.4, 1}, {13.6, -3.4, 1}, {15.6, -1.6, 1}, {18, 5.4, 1}};
  Mouth m = penLine(p, 5, 54, 1); for (int i = 0; i < LIP; i++) { double u = i / double(LIP - 1), k = lerp(0.42, 1, smoothstep(0, 0.2, std::min(u, 1 - u)) ); for (int j = 0; j < 2; j++) { double mid = (m.l.top[i][j] + m.l.bot[i][j]) / 2; m.l.top[i][j] = lerp(mid, m.l.top[i][j], k); m.l.bot[i][j] = lerp(mid, m.l.bot[i][j], k); } } return m;
}
static Mouth oval(double w, double h, double y, double line, Inside in) {
  Pts t, b; for (int i = 0; i <= 8; i++) { double a = PI * i / 8, x = -std::cos(a) * w / 2, q = std::sin(a) * h / 2; t.push_back({x, -q}); b.push_back({x, q}); } return lips(t, b, y, line, in, 0);
}
static Mouth withTick(Mouth m) { m.tick = true; return m; }
static Mouth trembling(Mouth m, double wave) { m.wave = wave; return m; }
const Mouth& mouthOf(const std::string& name) {
  static const std::map<std::string, Mouth> lib = {
    {"woozy", lips({{-19, 1}, {-15, -5}, {-6, -2.6}, {3, -6.4}, {13, -4}, {19, 1.6}}, {{-19, 1}, {-14, 8.4}, {-4, 6}, {5, 11}, {14, 8}, {19, 1.6}}, 57, 5, Inside::Open, 3)},
    {"smirkBig", lips({{-20, 3, 1}, {-8, 4.4}, {6, 2.2}, {18, -6}, {28, -17, 1}}, {{-20, 3, 1}, {-8, 7.8}, {5, 10.4}, {19, 4}, {28, -17, 1}}, 58, 1.8)},                              // flat and shut on one side, the other corner pulled right up into the cheek
    {"sneer", lips({{-31, -1, 1}, {-12, 5.5}, {10, 1}, {36, -20, 1}}, {{-31, -1, 1}, {-20, 12}, {-2, 20.5}, {19, 14}, {36, -20, 1}}, 57, 5.8, Inside::Sneer, 6)},                    // the smirk shows its teeth
    {"scream", lips({{-27, 2}, {-27, -17}, {-12, -27}, {12, -27}, {27, -17}, {27, 2}}, {{-27, 2}, {-35, 20}, {-18, 34}, {18, 34}, {35, 20}, {27, 2}}, 78, 6.4, Inside::Scream, 6)},      // narrower above, the jaw hangs
    {"flat", lips({{-11.5, -2, 1}, {-2, -3.4}, {11.5, 2, 1}}, {{-11.5, -2, 1}, {1, 3.8}, {11.5, 2, 1}}, 52, 1.6, Inside::Ink, 4, -4)},
    {"small", lips({{-8, -1.6, 1}, {-1, -3}, {8, 1.6, 1}}, {{-8, -1.6, 1}, {1, 3.4}, {8, 1.6, 1}})},
    {"pout", withTick(lips({{-11, 1.6, 1}, {-7, -3.8}, {2, -4.6}, {8.4, -1}, {11, 4.6, 1}}, {{-11, 1.6, 1}, {0, 2.8}, {11, 4.6, 1}}))},       // drivers' neutral mouth: domed lip and a faint tick above it
    {"smirk", lips({{-15, 1.6, 1}, {0, 2.2}, {15, -11, 1}}, {{-15, 1.6, 1}, {-7, 7}, {3, 9.4}, {11, 3}, {15, -11, 1}}, 52, 1.4)},
    {"smile", lips({{-18, -6.4, 1}, {-8.6, -0.8}, {1.4, 0.8}, {10, -1}, {18, -7.2, 1}}, {{-18, -6.4, 1}, {-9.7, 3.4}, {1.8, 6}, {12, 3}, {18, -7.2, 1}}, 49)},
    {"softSmile", lips({{-15, -5.4, 1}, {-7, -0.6}, {2, 0.4}, {9, -1.4}, {15, -6.6, 1}}, {{-15, -5.4, 1}, {-8, 2.6}, {2, 4.8}, {10, 2}, {15, -6.6, 1}}, 50)},
    {"grin", lips({{-35, -14, 1}, {-17, -4.6}, {7, -1.4}, {35, -10, 1}}, {{-35, -14, 1}, {-24, 1}, {-11, 9.6}, {6, 13.4}, {24, 6}, {35, -10, 1}}, 52, 6, Inside::Grin, 6, 2)},
    {"laugh", lips({{-28, -4}, {-24, -9.5}, {0, -8.8}, {24, -9.5}, {28, -4}}, {{-28, -4}, {-23, 5}, {-9, 9.6}, {9, 9.2}, {23, 4.4}, {28, -4}}, 50, 6, Inside::Laugh)},
    {"open", lips({{-21, -13, 1}, {0, -10}, {21, -13, 1}}, {{-21, -13, 1}, {-15, 7}, {0, 15}, {15, 7}, {21, -13, 1}}, 48, 6, Inside::Open)},
    {"shout", lips({{-20, 0}, {-16, -15}, {0, -19}, {16, -16}, {20, 0}}, {{-20, 0}, {-17, 16}, {0, 19}, {17, 16}, {20, 0}}, 53, 6, Inside::Open)},
    {"gasp", oval(26, 40, 55, 6, Inside::Open)}, {"o", oval(13, 15, 53, 1.6, Inside::Ink)}, {"drip", oval(6, 9, 52, 1.4, Inside::Ink)},
    {"ooh", oval(18, 23, 55, 6, Inside::Open)}, {"oh", oval(15, 17, 54, 2, Inside::Ink)},                                                                          // small round mouth with a dark hole: surprise
    {"purse", lips({{-7.5, 0}, {-4.5, -5.6}, {1, -6.6}, {6, -4}, {7.5, 1}}, {{-7.5, 0}, {-4.4, 5.6}, {1, 6.8}, {6, 4.6}, {7.5, 1}}, 53, 1.6)},
    {"gritted", lips({{-20, 0}, {-18, -10}, {0, -11.5}, {18, -10}, {20, 0}}, {{-20, 0}, {-18, 10}, {0, 11.5}, {18, 10}, {20, 0}}, 52, 6, Inside::Grid, 4)},
    {"wave", penLine({{-15, 1}, {0, 0}, {15, 1}}, 4.6, 52, 3.4)}, {"squig", wobble()},
    {"chatter", trembling(lips({{-30, 1}, {-28, -10}, {-13, -12}, {13, -12}, {28, -10}, {30, 1}}, {{-30, 1}, {-28, 11}, {-13, 13}, {13, 13}, {28, 11}, {30, 1}}, 57, 6, Inside::Grid, 5), 2)},   // peak of the nerves: gritted teeth that tremble
    {"frown", penLine({{-13, 4}, {-5, -2.6}, {4, -3}, {13, 3.6}}, 5.2)}, {"line", penLine({{-12, 0}, {0, 0.6}, {12, 0}}, 5)},
  };
  return pick(lib, name, "mouth");
}

// ------------------------------------------------------------------ expressions
static Face make(const char* eyeL, const char* eyeR, const char* brows, const char* mouth, bool sweat = false) { Face f; f.eyeL = eyeOf(eyeL); f.eyeR = eyeOf(eyeR); auto b = browsOf(brows); f.browL = b[0]; f.browR = b[1]; f.mouth = mouthOf(mouth); f.sweat = sweat; return f; }
static Face make(const char* eyes, const char* brows, const char* mouth, bool sweat = false) { return make(eyes, eyes, brows, mouth, sweat); }
static Face skinned(Face f, Skin s) { f.skin = s; return f; }
static const std::map<std::string, Face>& faces() {
  static const std::map<std::string, Face> lib = {
    // the drive-by story, in order
    {"drive", make("bright", "soft", "softSmile")}, {"cheerful", make("bright", "soft", "smile")}, {"spot", make("spot", "spot", "oh")}, {"glance", make("spot", "spot", "oh")}, {"notice", make("wide", "high", "ooh")}, {"nervous", make("nerves", "worry", "squig", true)}, {"nervousPeak", make("wide", "worry", "chatter", true)}, {"surprised", make("wide", "wide", "raiseR", "oh")}, {"surprisedL", make("wide", "wide", "raiseL", "oh")},
    // general use
    {"deadpan", make("lid", "calm", "flat")}, {"happy", make("arc", "up", "open")}, {"content", make("arc", "soft", "smile")}, {"grin", make("smile", "soft", "grin")}, {"laugh", make("arc", "up", "laugh")}, {"smug", skinned(make("sly", "cocky", "smirkBig"), {.dimple = 1})}, {"shock", make("wideBig", "high", "gasp")},
    {"panic", make("wideBig", "worry", "gritted", true)}, {"angry", make("tense", "angry", "gritted")}, {"stern", make("lid", "stern", "pout")}, {"suspicious", make("doubt", "skeptic", "small")}, {"sad", make("half", "sad", "frown")}, {"tired", make("sleepy", "flat", "small")}, {"asleep", make("down", "calm", "drip")},
    {"wince", make("pinch", "angry", "gritted")}, {"relieved", make("closed", "up", "softSmile")}, {"wink", make("lid", "closed", "soft", "smirk")}, {"talk", make("bright", "calm", "laugh")},
    {"dazed", make("dizzyL", "dizzyR", "dizzy", "woozy")}, {"mean", skinned(make("cold", "evil", "sneer"), {.crease = 1, .dimple = 1})}, {"terror", skinned(make("terror", "horror", "scream"), {.jaw = 20})},
  };
  return lib;
}
const Face& faceOf(const std::string& name) { return pick(faces(), name, "face"); }
std::vector<std::string> faceList() { std::vector<std::string> r; for (auto& q : faces()) r.push_back(q.first); return r; }
std::string talkMouth(const std::string& mood, double t) {
  static const std::map<std::string, std::vector<std::string>> lib = {
    {"calm", {"laugh", "flat", "open", "small", "gritted", "o"}}, {"happy", {"laugh", "open", "smile", "open", "grin"}}, {"angry", {"shout", "gritted", "shout", "frown", "gritted"}}, {"shout", {"shout", "gasp", "shout", "gritted"}}, {"worried", {"wave", "o", "open", "small", "gritted"}} };
  auto& m = pick(lib, mood, "way of talking"); int i = (int)(t * 8.5); return m[(i * 7 + (i >> 2)) % m.size()];   // about 8 mouth shapes a second, no lip-sync
}
/** Eyes of the same kind slide into each other; otherwise the old one squeezes shut and the new one opens, like a very fast blink. */
Eye mixEye(const Eye& a, const Eye& b, double k) {
  if (a.kind == b.kind) { Eye e = b; e.b = mixNumbers(a.b, b.b, k); e.y = lerp(a.y, b.y, k); e.len = lerp(a.len, b.len, k); e.w = lerp(a.w, b.w, k); e.open = lerp(a.open, b.open, clamp(k)); return e; }
  Eye e = k < 0.5 ? a : b; e.open = clamp(std::fabs(k - 0.5) * 2, 0.12, 1); return e;
}
Mouth mixMouth(const Mouth& a, const Mouth& b, double k) { if (a.wave != b.wave && ((a.in == Inside::Ink && a.wave > 0.05) || (b.in == Inside::Ink && b.wave > 0.05))) return k < 0.5 ? a : b;   // a zigzag half way to a round mouth is only a blot: swap it in one frame, as the house style do
  bool toOpen = a.in == Inside::Ink && b.in != Inside::Ink, toInk = a.in != Inside::Ink && b.in == Inside::Ink; Mouth m = k < (toOpen ? 0.12 : toInk ? 0.88 : 0.5) ? a : b;   // teeth show as soon as the lips part, so no black blob in between
  m.l = mixNumbers(a.l, b.l, k); m.wave = lerp(a.wave, b.wave, clamp(k)); return m; }

// ------------------------------------------------------------------ drawing: eyes
static void drawBall(Canvas& c, const Ball& b, double gx, double gy, int side, double blink, const FaceView& v) {
  Rgba ink(INK); const bool glass = v.glasses.on; double cy = b.y + gy;
  if (b.ring > 1 && !glass) ell(c, 0, b.y, b.ring, b.ring * b.squash * (1 - 0.86 * blink), 0, bothInk(WHITE, ink, 6.2));      // behind glasses the lens itself is the white of the eye
  double lid = std::max(b.lid, blink), lidY = lerp(b.lidY, b.y + 3, blink), tilt = b.lidTilt * -side;
  c.save(); const double arc = b.lidArc * (1 - blink); Pts cut{{-60, lidY - tilt * 2, 1}, {60, lidY + tilt * 2, 1}, {60, 60, 1}, {-60, 60, 1}}; if (arc > 0.1) cut.insert(cut.begin() + 1, {P2{-b.lidLen / 2, lidY, 1}, P2{-b.lidLen * 0.28, lidY - arc * 0.78}, P2{0, lidY - arc}, P2{b.lidLen * 0.28, lidY - arc * 0.78}, P2{b.lidLen / 2, lidY, 1}});
  if (b.cheek > 0.02) { double q = lerp(40, b.cheekY - 5, b.cheek) + 3; cut = {{-60, lidY - tilt * 2, 1}, {60, lidY + tilt * 2, 1}, {60, q + 26, 1}, {gx + 13, q + 5}, {gx, q}, {gx - 13, q + 5}, {-60, q + 26, 1}}; }
  if (lid > 0.02 || b.cheek > 0.02) { if (lid <= 0.02) cut[0].y = cut[1].y = -60; curve(c, cut); c.clip(); }
  const double big = b.ring > 1 ? v.bold : 1; if (blink < 0.9) ell(c, gx, cy, b.rx * big, b.ry * big * (1 - 0.35 * blink), 0, fillInk(ink)); if (b.glint > 0.3 && blink < 0.5) ell(c, gx + b.glintX, cy + b.glintY, b.glint, b.glint, 0, fillInk(Rgba("#fffaf2"))); c.restore();
  if (b.cheek > 0.4) { double q = b.cheekY - 5; line(c, {{gx - 13, q + 6}, {gx - 7, q + 1.4}, {gx, q}, {gx + 7, q + 1.4}, {gx + 13, q + 6}}, ink, b.lidW * 0.82 * smoothstep(0.4, 0.9, b.cheek)); }
  if (lid > 0.02) { double h = b.lidLen / 2 * (0.6 + 0.4 * lid); if (arc > 0.1) line(c, {{-h, lidY - tilt}, {-h * 0.56, lidY - arc * 0.78}, {0, lidY - arc}, {h * 0.56, lidY - arc * 0.78}, {h, lidY + tilt}}, ink, b.lidW * lid); else line(c, {{-h, lidY - tilt}, {0, lidY - 0.6}, {h, lidY + tilt}}, ink, b.lidW * lid); }
}
static void drawEye(Canvas& c, const Eye& e, vec2 at0, double k, int side, const FaceView& v) {
  Rgba ink(INK); const double L = e.len;
  const double ring = clamp(e.b.ring / 20), usual = lerp(6.5, 9.5, ring), far = e.b.look > 0 ? lerp(usual, e.b.look, clamp(e.b.look / 13)) : usual, gx = v.gaze.x * far + v.yaw * 2, gy = v.gaze.y * lerp(4, 9.5, ring);
  at(c, {.x = at0.x, .y = at0.y, .s = v.eyeS, .sx = k, .sy = 1}, [&] {
    if (e.open < 1) { double y = e.kind == EyeKind::Ball ? e.b.y : e.y; c.translate(0, y * (1 - e.open)); c.scale(1, e.open); }
    switch (e.kind) {
      case EyeKind::Ball: drawBall(c, e.b, gx, gy, side, v.blink, v); break;
      case EyeKind::Arc: line(c, {{-L * 0.5, e.y + 5.5}, {-L * 0.3, e.y - 3}, {0, e.y - 6.4}, {L * 0.3, e.y - 3}, {L * 0.5, e.y + 5.5}}, ink, e.w); break;
      case EyeKind::Down: line(c, {{-L * 0.5, e.y - 3}, {-L * 0.22, e.y + 3}, {L * 0.12, e.y + 4}, {L * 0.5, e.y - 2}}, ink, e.w); break;
      case EyeKind::Closed: line(c, {{-L / 2, e.y}, {0, e.y + 1}, {L / 2, e.y - 0.4}}, ink, e.w); break;
      case EyeKind::Pinch: line(c, {{side * 11.0, e.y - 9}, {side * -10.0, e.y}, {side * 11.0, e.y + 9}}, ink, e.w, false); break;
    }
  });
}
static void drawBrow(Canvas& c, const Brow& b, vec2 p, double k, int side, Rgba col, double bold) {
  at(c, {.x = p.x, .y = p.y - (bold - 1) * 12, .rot = b.rot, .s = bold, .sx = k, .sy = 1}, [&] { taper(c, {-b.len / 2, b.arch / 2}, {0, -b.arch}, {b.len / 2, b.arch / 2}, side < 0 ? b.w0 : b.w1, b.w, side < 0 ? b.w1 : b.w0, col); });
}

// ------------------------------------------------------------------ drawing: mouth
static void lipPath(Canvas& c, const Lips& l) { c.beginPath(); for (int i = 0; i < LIP; i++) i ? c.lineTo(l.top[i][0], l.top[i][1]) : c.moveTo(l.top[i][0], l.top[i][1]); for (int i = LIP - 1; i >= 0; i--) c.lineTo(l.bot[i][0], l.bot[i][1]); c.closePath(); }
/** A row of rounded teeth hanging from (dir = 1) or standing on (-1) the edge of the lips. */
static void teethRow(Canvas& c, const double e[LIP][2], int n, double from, double to, double tall, int dir) {
  for (int i = 0; i < n; i++) { double u0 = lerp(from, to, i / double(n)), u1 = lerp(from, to, (i + 1) / double(n)), mid = std::fabs((u0 + u1) - 1), h = tall * (1 - 0.34 * mid); auto P = [&](double u) { double x = u * (LIP - 1); int j = std::min(LIP - 2, (int)x); return vec2{lerp(e[j][0], e[j + 1][0], x - j), lerp(e[j][1], e[j + 1][1], x - j)}; };
    vec2 a = P(u0), b = P(u1); const double g = 0.7; curve(c, {{a.x + g, a.y - dir * 9, 1}, {b.x - g, b.y - dir * 9, 1}, {b.x - g, b.y + dir * h * 0.72}, {(a.x + b.x) / 2, (a.y + b.y) / 2 + dir * h}, {a.x + g, a.y + dir * h * 0.72}}); paint(c, bothInk(TEETH, Rgba("#4a2a2e"), 1.7)); }
}
static void insideMouth(Canvas& c, const Mouth& m, double x0, double x1, double y0, double y1, double time) {
  const Rgba ink(INK); double w = x1 - x0, h = y1 - y0, cx = (x0 + x1) / 2; int n = m.teeth;
  auto tooth = [&](double x, double y, double tw, double th) { c.beginPath(); c.roundRect(x, y, tw, th, 1.6); paint(c, fillInk(TEETH)); };
  if (m.in == Inside::Scream) {
    Gradient g = c.createLinearGradient(0, y0, 0, y1); g.addColorStop(0, "#2a080e").addColorStop(0.55, "#5a141b").addColorStop(1, "#7a1d25"); c.fillStyle(Paint(g)); c.fillRect(x0, y0, w, h);
    double q = std::sin(time * 38) * 2.2, s = std::sin(time * 33) * 3.2 + std::sin(time * 14) * 2, up = 1 + 0.16 * std::sin(time * 41);                                                  // the tongue and the little thing at the back shake with the scream
    line(c, {{cx, y0 + h * 0.16}, {cx + q * 0.4, y0 + h * 0.36}}, Rgba("#c0444f"), 6); ell(c, cx + q * 0.8, y0 + h * 0.41, 4.6, 5.6, 0, bothInk(Rgba("#d65763"), Rgba("#3a0c12"), 1.6));
    curve(c, {{cx - w * 0.36, y1 + 6}, {cx - w * 0.33 + s, y1 - h * 0.27 * up}, {cx - w * 0.14 + s, y1 - h * 0.38 * up}, {cx + s, y1 - h * 0.33 * up}, {cx + w * 0.15 + s, y1 - h * 0.38 * up}, {cx + w * 0.33 + s, y1 - h * 0.26 * up}, {cx + w * 0.36, y1 + 6}}); paint(c, bothInk(TONGUE, Rgba("#7d2029"), 2.2)); line(c, {{cx + s, y1 - h * 0.31}, {cx + s * 0.6, y1 - h * 0.1}}, Rgba("#b83c4a"), 2.4);
    teethRow(c, m.l.top, n, 0.2, 0.8, h * 0.17, 1); teethRow(c, m.l.bot, n, 0.24, 0.76, h * 0.11, -1);
  } else if (m.in == Inside::Sneer) { c.fillStyle(DARK); c.fillRect(x0, y0, w, h); teethRow(c, m.l.top, n, 0.12, 0.93, h * 0.36, 1); teethRow(c, m.l.bot, n - 1, 0.22, 0.86, h * 0.2, -1);
  } else if (m.in == Inside::Open) {
    if (h > 26) ell(c, cx, y0 + h * 0.93, w * 0.31, h * 0.27, 0, fillInk(TONGUE));
    if (n) { double tw = w * 0.6 / n; for (int i = 0; i < n; i++) tooth(cx - w * 0.3 + i * tw + 0.7, y0 + h * 0.06, tw - 1.4, h * (i == 0 || i == n - 1 ? 0.14 : 0.18)); }
  } else if (m.in == Inside::Grin) { for (int i = 1; i < n; i++) { double u = cx + (double(i) / n - 0.5) * w * 0.86; line(c, {{u * 1.03, y0 - 2}, {u, y1 + 2}}, ink, 3.2, false); }
  } else if (m.in == Inside::Laugh) { double tw = w * 0.86 / n; for (int i = 0; i < n; i++) tooth(cx - w * 0.43 + i * tw + 0.9, y0 + h * 0.12, tw - 1.8, h * 0.42); line(c, {{cx - w * 0.28, y0 + h * 0.77}, {cx, y0 + h * 0.82}, {cx + w * 0.3, y0 + h * 0.72}}, TEETH, h * 0.1);
  } else if (m.in == Inside::Grid) { for (int i = 1; i < n; i++) { double u = x0 + w * i / n; line(c, {{u, y0}, {u, y1}}, ink, 2.6, false); } Pts bite; for (int i = 0; i <= 24; i++) bite.push_back({x0 + w * i / 24, (y0 + y1) / 2 + m.wave * 1.1 * std::sin(i * 0.8 - time * 20)}); line(c, bite, ink, 2.6, false); }
}
static void drawMouth(Canvas& c, const Mouth& m, vec2 p, double k, double time, double bold) {
  const Rgba ink(INK); Lips l = m.l;
  if (m.wave > 0.05) { double beat = std::floor(time * 15 + 1e-6), up = 1 + 0.07 * std::sin(beat * 2.4) * m.wave; if (m.in == Inside::Ink) { for (auto* e : {l.top, l.bot}) for (int i = 0; i < LIP; i++) e[i][1] *= up; } else { p.x += std::sin(time * 58) * m.wave * 0.6; p.y += std::sin(time * 83) * m.wave * 0.5; } }   // the line keeps its shape and quivers on every second frame; clenched teeth rattle
  double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9; for (auto* e : {l.top, l.bot}) for (int i = 0; i < LIP; i++) { x0 = std::min(x0, e[i][0]); x1 = std::max(x1, e[i][0]); y0 = std::min(y0, e[i][1]); y1 = std::max(y1, e[i][1]); }
  at(c, {.x = p.x, .y = p.y, .rot = l.rot, .s = bold, .sx = k, .sy = 1}, [&] {
    lipPath(c, l); paint(c, fillInk(m.in == Inside::Ink ? ink : m.in == Inside::Laugh ? ink : m.in == Inside::Open || m.in == Inside::Scream || m.in == Inside::Sneer ? DARK : TEETH));
    if (m.in != Inside::Ink) clipped(c, [&] { insideMouth(c, m, x0, x1, y0, y1, time); });
    lipPath(c, l); paint(c, strokeInk(ink, l.line)); if (m.tick) line(c, {{-5.4, -10}, {4.4, -10.4}}, Rgba("#8d8580"), 2.4, false);
  });
}

// ------------------------------------------------------------------ drawing: sweat
/** life 0..1: the drop swells at the temple (0-0.3), hangs, slides down the side of the head and thins out at the end. */
static void drawSweat(Canvas& c, double life, const FaceView& v) {
  if (life <= 0.01 || life >= 1 || v.sweatSize < 0.2) return;
  double grow = smoothstep(0, 0.28, life), slide = std::pow(clamp((life - 0.3) / 0.7), 1.25), a = 1 - smoothstep(0.86, 1, life), s = 0.9 * grow * v.sweatSize * lerp(1.05, 0.95, slide), side = v.yaw > 0.45 ? -1 : 1, out = 11 * smoothstep(0, 0.35, -v.yaw * side);   // out: turned away from it, the drop sits further back, clear of the glasses
  vec3 p = onHead(side * (60 + out * 0.6 + 8 * std::sin(slide * PI * 0.55)), -42 + slide * 44 - (1 - grow) * 5, v.yaw, v.pitch, 104); double x = p.x, y = p.y;   // on the skin of the temple, between the end of the brow and the hair
  c.save(); c.globalAlpha(c.globalAlpha() * a);
  at(c, {.x = x, .y = y, .rot = 7.0 * side, .s = s, .sx = 1 - 0.08 * slide, .sy = 1 + 0.16 * slide}, [&] {
    auto drop = [&] { curve(c, {{0, -18, 1}, {6.4, -4.4}, {9, 5}, {0, 13.8}, {-9, 5}, {-6.4, -4.4}}); };
    drop(); paint(c, strokeInk(Rgba(INK), 7)); Gradient g = c.createLinearGradient(-7, 10, 7, -10); g.addColorStop(0, "#dcf2fd").addColorStop(0.45, "#a6d4ef").addColorStop(1, "#74b0d8"); drop(); paint(c, fillInk(Paint(g)));
    ell(c, -3.4, 5.4, 2.2, 3.8, 0.35, fillInk(Rgba("rgba(255,255,255,.88)")));
  });
  c.restore();
}

// ------------------------------------------------------------------ drawing: glasses
struct Lens { double x, y, k, r; bool seen; };
static void drawLensBack(Canvas& c, const Lens& q, const Glasses& g, double r, double white) {
  Rgba t(g.tint); Gradient f = c.createLinearGradient(q.x - r * q.k, q.y - r, q.x + r * q.k * 0.6, q.y + r);
  if (g.dark) f.addColorStop(0, "#3a4a50").addColorStop(1, "#12191d"); else f.addColorStop(0, rgba(mixHex(t, WHITE, 0.25 + 0.75 * white), lerp(0.34, 0.9, white))).addColorStop(0.6, rgba(mixHex(t, WHITE, 0.55 + 0.45 * white), lerp(0.2, 0.9, white))).addColorStop(1, rgba(t, lerp(0.34, 0.45, white)));
  ell(c, q.x, q.y, r * q.k, r, 0, fillInk(Paint(f)));
}
static void drawLensFront(Canvas& c, const Lens& q, const Glasses& g, double r) {
  Rgba col(g.col);
  ell(c, q.x, q.y, r * q.k, r, 0, {}); clipped(c, [&] {                                                  // glint: two slanted bars in the upper left corner, clear of the pupil
    Rgba w("rgba(255,255,255,.30)"); double x = q.x - r * q.k * 0.72, s = r * q.k;
    poly(c, {{x, q.y - r}, {x + s * 0.34, q.y - r}, {x - s * 0.26, q.y + r * 0.1}, {x - s * 0.6, q.y + r * 0.1}}); paint(c, fillInk(w)); poly(c, {{x + s * 0.48, q.y - r}, {x + s * 0.6, q.y - r}, {x + s * 0.02, q.y + r * 0.08}, {x - s * 0.1, q.y + r * 0.08}}); paint(c, fillInk(w)); });
  ell(c, q.x, q.y, r * q.k, r, 0, strokeInk(col, g.w));
}
/** Arms of the glasses: from the outer rim round the side of the head to the ear. */
static void drawTemple(Canvas& c, const Lens& q, int side, const FaceView& v, double r, double y0) {
  Pts p; if (q.seen) p.push_back({q.x + side * r * q.k * 0.98, q.y - r * 0.18});
  for (int i = 0; i <= 8; i++) { double lon = side * rad(lerp(34 + r * 0.55, 84, i / 8.0)); vec3 w = turnHead({std::sin(lon) * 104, y0 - r * 0.18 - i * 0.35, std::cos(lon) * 104}, v.yaw, v.pitch); if (w.z > -6 && (!q.seen || side * (w.x - q.x) > r * q.k + 6)) p.push_back({w.x, w.y}); }
  if (p.size() > 1) line(c, p, Rgba(v.glasses.col), v.glasses.w * 0.95);
}

// ------------------------------------------------------------------ folds of the skin
/** How far below its usual place the mouth sits: a long face, or sunglasses in the way of a grin that goes up to the cheek. */
static double mouthDrop(const Face& f, const FaceView& v) {
  double top = 1e9; for (int i = 0; i < LIP; i++) top = std::min(top, f.mouth.l.top[i][1]); return v.mouthY + (v.shades > 0.6 ? std::max(0.0, shadesLow(std::max(1.0, v.shades)) - (f.mouth.l.y + v.mouthY + top)) * smoothstep(0.6, 0.95, v.shades) : 0);
}
static void drawSkin(Canvas& c, const Face& f, const FaceView& v) {
  const Rgba soft("#8f7f86"), ink(INK); auto on = [&](double x, double y) { vec3 p = onHead(x, y, v.yaw, v.pitch); return P2{p.x, p.y}; };
  if (f.skin.crease > 0.05) for (int s : {-1, 1}) { double k = f.skin.crease, y = (v.shades > 0.9 ? shadesTop(0, v.shades) - 4 : -2) + v.browY; penStroke(c, {on(s * 4.6, y), on(s * 3.0, y - 8 * k), on(s * 5.2, y - 15 * k)}, rgba(ink, k), 2.6, 0.15); }   // two short lines where the brows push together
  if (f.skin.dimple > 0.05) { double k = f.skin.dimple; const Lips& l = f.mouth.l; double x = l.x + l.top[LIP - 1][0], y = l.y + mouthDrop(f, v) + l.top[LIP - 1][1]; penStroke(c, {on(x - 5 * k, y - 5.5 * k), on(x + 1.5 * k, y - 2 * k), on(x + 5 * k, y + 5 * k)}, rgba(ink, clamp(k)), 3.8, 0.3); }   // the cheek folds at the raised corner
  if (v.slam > 0.05) { const double y0 = v.shades > 0.9 ? 52 : 26; for (int s : {-1, 1}) for (int i = 0; i < 3; i++) { double q = std::sin(v.time * 47 + i * 1.9 + s) * 1.6; penStroke(c, {on(s * (48 + i * 3), y0 + i * 11 + q), on(s * (61 + i * 1.5), y0 - 4 + i * 11.5 + q), on(s * (74 - i * 4), y0 - 5 + i * 13 + q)}, rgba(soft, 0.9 * v.slam), 3.2, 0.15); } }   // the skin is dragged toward the ears
}

// ------------------------------------------------------------------ the whole face
void drawFace(Canvas& c, const Face& f, const FaceView& v) {
  const Glasses& g = v.glasses; 
  struct Side { const Eye* e; const Brow* b; int s; } sides[2] = {{&f.eyeL, &f.browL, -1}, {&f.eyeR, &f.browR, 1}};
  Lens lens[2]; double white[2]; const double eyeY = 14 + v.eyeY, glassY = eyeY - (1 - v.glassesAt) * 78 + v.lift;
  auto seen = [](vec3 p) { return p.z > 14; }; auto narrow = [](vec3 p, double x0) { return clamp(p.z / std::sqrt(106 * 106 - x0 * x0), 0.14, 1.0); };
  for (int i = 0; i < 2; i++) { vec3 p = onHead(sides[i].s * v.eyeX, glassY, v.yaw, v.pitch, 112); double wide = sides[i].e->kind == EyeKind::Ball ? clamp(sides[i].e->b.ring / 20) : 0; white[i] = wide * (1 - v.blink); lens[i] = {p.x, p.y, narrow(p, v.eyeX), g.r * (1 + 0.1 * wide), p.z > -4}; }   // the lens round a wide open eye pops bigger
  if (g.on) for (int i = 0; i < 2; i++) { drawTemple(c, lens[i], sides[i].s, v, lens[i].r, glassY); if (lens[i].seen) drawLensBack(c, lens[i], g, lens[i].r, v.glassesAt > 0.8 ? white[i] : 0); }
  const bool turned = std::fabs(v.yaw) > 0.5; auto onSkin = [&](const std::function<void()>& fn) { if (!turned) { fn(); return; } radial(c, [](double) { return 101; }, 72); clipped(c, fn); };   // turned away, nothing drawn on the skin may hang over the edge of the head
  const bool hidden = v.shadesHere && v.shades > 0.9; const double peek = hidden ? smoothstep(1.02, 1.13, v.shades) : 1;               // behind the dark lens there are no eyes; they come up over the rim as it slips
  if (peek > 0.02) onSkin([&] { for (auto& s : sides) { vec3 p = onHead(s.s * v.eyeX, eyeY, v.yaw, v.pitch); Eye e = *s.e; e.open *= peek; if (seen(p)) drawEye(c, e, {p.x, p.y - 14 * v.eyeS}, narrow(p, v.eyeX), s.s, v); } });
  if (v.shades > 0.02 && v.shadesHere) { const double drop = 1 - std::min(1.0, v.shades); at(c, {.x = 0, .y = -150 * drop}, [&] { drawShades(c, v.yaw, v.pitch, std::max(1.0, v.shades), v.glint, false); }); }
  if (g.on) {
    if (lens[0].seen && lens[1].seen) { double a = lens[0].x + lens[0].r * lens[0].k, b = lens[1].x - lens[1].r * lens[1].k, y = (lens[0].y + lens[1].y) / 2; if (b > a) line(c, {{a - 1, y - 1}, {(a + b) / 2, y - 5}, {b + 1, y - 1}}, Rgba(g.col), g.w); }
    for (auto& q : lens) if (q.seen) drawLensFront(c, q, g, q.r);
  }
  auto rimTop = [&](int i) { const Ball& b = sides[i].e->b; return g.on && v.glassesAt > 0.8 ? lens[i].y - lens[i].r - g.w / 2 : onHead(0, eyeY, v.yaw, v.pitch).y + v.eyeS * (b.y - 14 - std::max(b.ring + 3, b.lid > 0.5 ? b.y - b.lidY + b.lidW / 2 : b.ry)); };
  onSkin([&] {
  for (auto& s : sides) { double x0 = s.b->x + (v.eyeX - 28); vec3 p = onHead(s.s * x0, std::max(s.b->y + v.browY, v.browTop), v.yaw, v.pitch); p.y = lerp(p.y, rimTop(s.s > 0) - (s.b->w * 0.5 - 2) * v.bold, clamp(s.b->rest)); if (const double on = smoothstep(0.55, 0.92, v.shades); on > 0 && v.shades < 1.2) { double lon = std::asin(clamp(s.s * x0 / 106, -1, 1)) * 180 / PI, rim = shadesTop(lon, 1) - (s.b->w * 0.42 + std::fabs(std::sin(rad(s.b->rot))) * s.b->len * 0.36); p.y = lerp(p.y, std::min(p.y, onHead(s.s * x0, rim, v.yaw, v.pitch).y), on * (1 - smoothstep(1.05, 1.2, v.shades))); }   // brows lie on the rim of the sunglasses, never behind it
    if (seen(p)) drawBrow(c, *s.b, {p.x, p.y}, narrow(p, x0), s.s, Rgba(INK), v.bold); }
  vec3 m = onHead(f.mouth.l.x, f.mouth.l.y + mouthDrop(f, v), v.yaw, v.pitch); if (seen(m)) drawMouth(c, f.mouth, {m.x, m.y}, narrow(m, f.mouth.l.x), v.time, v.bold);
  });
  if (f.skin.crease > 0.05 || f.skin.dimple > 0.05 || v.slam > 0.05) onSkin([&] { drawSkin(c, f, v); });
  drawSweat(c, v.sweat, v);
}
}  // namespace rk::people
