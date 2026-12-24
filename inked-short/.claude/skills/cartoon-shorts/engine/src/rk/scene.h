// Scene description: geometry, materials, nodes, lights, camera, world. Nothing here touches the GPU.
// Units are metres, y up. Names follow three.js.
#pragma once
#include "canvas.h"
#include <map>
#include <optional>

namespace rk {
// ================================================================== geometry
struct Vertex { float p[3], n[3], uv[2]; };
struct Geometry {
  std::vector<Vertex> v; std::vector<uint32_t> i;
  uint32_t gpu = 0;  // renderer's handle
  void vert(vec3 p, vec3 n, vec2 uv = {}) { v.push_back({{(float)p.x, (float)p.y, (float)p.z}, {(float)n.x, (float)n.y, (float)n.z}, {(float)uv.x, (float)uv.y}}); }
  void tri(uint32_t a, uint32_t b, uint32_t c) { i.insert(i.end(), {a, b, c}); }
  void quad(vec3 a, vec3 b, vec3 c, vec3 d);  // counter-clockwise seen from outside, flat normal, uv 0..1
  Geometry& apply(const mat4& m);  Geometry& translate(double x, double y, double z) { return apply(mat4::translate({x, y, z})); }
  Geometry& rotateX(double a) { return apply(mat4::rotate(quat::axis({1, 0, 0}, a))); }  Geometry& rotateY(double a) { return apply(mat4::rotate(quat::axis({0, 1, 0}, a))); }  Geometry& rotateZ(double a) { return apply(mat4::rotate(quat::axis({0, 0, 1}, a))); }
  Geometry& scale(double x, double y, double z) { return apply(mat4::scale({x, y, z})); }
  Geometry& flip();  // turn inside out
  Geometry& computeNormals(double creaseDeg = 180);  // welds by position; faces meeting at more than creaseDeg keep a hard edge (0 = flat shading, 30 = car panels)
  Geometry& add(const Geometry& o);
};
using Geo = std::shared_ptr<Geometry>;
Geo geometry();  // empty
Geo boxGeo(double w, double h, double d);
Geo roundBoxGeo(double w, double h, double d, double r, int seg = 3);
Geo planeGeo(double w, double h, int sx = 1, int sy = 1);  // in XY, facing +z, uv (0,0) = bottom left
Geo circleGeo(double r, int seg = 32, double a0 = 0, double len = 2 * PI);  // in XY, facing +z
Geo ringGeo(double r0, double r1, int seg = 48);
Geo cylinderGeo(double rTop, double rBottom, double h, int seg = 24, bool open = false, double a0 = 0, double len = 2 * PI);  // along y
Geo coneGeo(double r, double h, int seg = 24, bool open = false);
Geo sphereGeo(double r, int ws = 24, int hs = 16, double phi0 = 0, double phiLen = 2 * PI, double th0 = 0, double thLen = PI);
Geo icoGeo(double r, int detail = 2);
Geo torusGeo(double R, double r, int rs = 12, int ts = 48, double arc = 2 * PI);  // ring in XY
Geo capsuleGeo(double r, double len, int seg = 16);  // along y
Geo latheGeo(const std::vector<vec2>& profile, int seg = 32, double a0 = 0, double len = 2 * PI);  // (radius, y) turned round y
Geo tubeGeo(const std::vector<vec3>& pts, double r, int seg = 10, int steps = 0, bool closed = false, bool caps = true);  // smooth Catmull-Rom sweep. steps 0 = automatic
/** Smooth surface from f(u, v), u and v in 0..1. Normals from the surface itself. The tool for car bodies, hoods, fabric. uv = (u, v). */
Geo gridGeo(int nu, int nv, const std::function<vec3(double, double)>& f, bool flip = false);
/** Loft: join closed or open rings of equal length into a skin. */
Geo loftGeo(const std::vector<std::vector<vec3>>& rings, bool closedRing, double creaseDeg = 40, bool flip = false);
std::vector<vec3> catmull(const std::vector<vec3>& pts, int steps, bool closed = false);

/** Flat outline with holes, for extrude and shapeGeo. */
struct Shape {
  std::vector<vec2> p; std::vector<std::vector<vec2>> holes;
  Shape() = default; Shape(std::vector<vec2> q) : p(std::move(q)) {}
  Shape& moveTo(double x, double y) { p.push_back({x, y}); return *this; }  Shape& lineTo(double x, double y) { p.push_back({x, y}); return *this; }
  Shape& bezierTo(double x1, double y1, double x2, double y2, double x, double y, int n = 12); Shape& quadTo(double x1, double y1, double x, double y, int n = 10); Shape& arc(double x, double y, double r, double a0, double a1, bool cw = false, int n = 24);
  static Shape rect(double x0, double y0, double x1, double y1) { return Shape({{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}); }
  static Shape roundRect(double x0, double y0, double x1, double y1, double r, int n = 6);
  Shape& hole(std::vector<vec2> h) { holes.push_back(std::move(h)); return *this; }
};
struct Extrude { double depth = 1, bevel = 0; int seg = 3; double crease = 35; };  // bevel = rounded edge radius; it grows inward, so the outline keeps its size
Geo extrudeGeo(const Shape& s, const Extrude& o);  // from z = 0 to z = depth
Geo shapeGeo(const Shape& s);                      // flat, facing +z, uv = x, y
std::vector<uint32_t> triangulate(const std::vector<vec2>& outer, const std::vector<std::vector<vec2>>& holes);  // indices into outer followed by the holes

// ================================================================== textures and materials
struct Texture { Canvas c; bool mips = true, repeat = false; uint32_t gpu = 0; bool dirty = true; Texture(int w, int h) : c(w, h) {} };
using Tex = std::shared_ptr<Texture>;
/** tex(512, 256, [](Canvas& c) { ... }) */
Tex tex(int w, int h, const std::function<void(Canvas&)>& draw, bool repeat = false);

enum class Pat : int { None, Paint, Block, Brick, Paving, Speckle, Siding, Blinds, Grate, Planks, Grass, Asphalt, Dirt, Rock, Metal, Chrome, Gravel, Leather, Perf };
enum class Side : int { Front, Back, Double };
enum class Blend : int { Opaque, Alpha, Add, Multiply, Card };  // Card = drawn figure: covers and marks the picture so ink, AO and grading leave it alone
/** Everything a surface can be. Fields left out keep these defaults. Patterns are drawn in world metres, so no uv work: w, h = size of a brick, slab, plank. */
struct Surf {
  Pat pattern = Pat::Paint; double w = 1.1, h = 0.5;
  double rough = 0.92, metal = 0;     // rough >= 0.7 has no gloss at all (matte paint), 0.4-0.7 a soft sheen, below 0.4 full gloss
  double ink = 0.72; std::string inkCol = "#141a26"; double joint = -1;  // seam strength, colour, width in metres (-1 = by pattern)
  double grime = 0;
  double emit = 0; std::string emitCol = "";  // own light: emit x emitCol (default: the colour); with a map, the map glows
  Side side = Side::Front;
  Tex map = nullptr; double alphaTest = 0;
  double bump = 0, bumpScale = 14;
  std::string sheen = "";              // sky glancing off at shallow angles
  double duo = 0; vec2 off = {};
  bool local = false;                  // pattern sticks to the part (use for everything that moves)
  double env = 0;                      // mirror-like reflection of sky and street: 0.1-0.25 car paint, 0.5-0.9 chrome and glass
  double opacity = 1; Blend blend = Blend::Opaque; bool depthWrite = true; bool unlit = false; bool fog = true; double offset = 0;  // offset: negative = pulled toward the camera (decals: -2)
  bool colorWrite = true;
  std::string key = "";                // makes two otherwise equal materials separate
};
inline uint32_t materialCount = 0;
struct Material {
  color col; Surf s; uint32_t id = materialCount++;  // order of creation: things are drawn in this order, so a frame comes out the same in every run
  // figures only
  color castCol{0.6, 0.6, 0.75}, mul{1, 1, 1}, glowCol{0, 0, 0}; double fogK = 0.6; double glowAt[4] = {0.5, 0.8, 0.4, 0};
  int special = 0;  // 0 none, 1 figure card, 3 floating bits in the air (glowAt = fade distance near, far), 2 capsule ground shadow (uses glowAt = cap centre x, width/360, height/360, foot)
};
using Mat = std::shared_ptr<Material>;
/** Paint, brick, glass, steel... Equal calls return the same material. surf("#12b394", {.pattern = Pat::Brick, .w = 0.6, .h = 0.2}) */
Mat surf(const std::string& col, const Surf& s = {});
Mat uniqueMat(const std::string& col, const Surf& s = {});  // never shared: for colours that change over time

// ================================================================== nodes
struct Node; using N = std::shared_ptr<Node>;
struct Node {
  std::string name; vec3 pos; quat rot; vec3 scl{1, 1, 1}; std::optional<mat4> local;  // local, when set, replaces pos / rot / scl
  bool visible = true, cast = true, receive = true, dynamic = false; int order = 0;  // order: higher draws later among see-through things. dynamic: bake() leaves this node and everything in it alone
  Geo geo; Mat mat; std::vector<mat4> inst; std::vector<color> instCol;  // many copies of one shape
  uint32_t gpuInst = 0; bool instDirty = true;
  std::vector<N> kids; mat4 world;
  Node* add(N n) { if (n) kids.push_back(n); return this; }
  template <class... A> Node* add(N a, N b, A... r) { add(a); return add(b, r...); }
  Node* add(const std::vector<N>& l) { for (auto& n : l) add(n); return this; }
  Node* at(double x, double y, double z) { pos = {x, y, z}; return this; }
  Node* turn(double x, double y, double z) { rot = euler(x, y, z); return this; }
  mat4 matrix() const { return local ? *local : mat4::compose(pos, rot, scl); }
  void updateWorld(const mat4& parent);
  N find(const std::string& name) const;
};
N mesh(Geo g, Mat m, vec3 p = {}, quat r = {});
N group(std::vector<N> kids = {});
struct BoxOpt { double r = 0; vec3 rot = {}; bool cast = true; };
N box(vec3 size, vec3 centre, Mat m, BoxOpt o = {});
N slab(vec3 a, vec3 b, Mat m, BoxOpt o = {});                       // box by two corners
N bar(vec3 a, vec3 b, double t, Mat m, bool round = false);         // beam or pole from a to b
N plane(double w, double h, Mat m, vec3 p = {}, vec3 rot = {});     // receives, does not cast
struct DecalOpt { vec3 rot = {}; double rough = 0.9, emit = 0, offset = -2; bool local = false; };
N decal(Tex t, double w, double h, vec3 p, DecalOpt o = {});        // picture stuck on a surface
/** Many copies of one shape in one draw call. */
struct Put { vec3 p; double s = 1, ry = 0, rx = 0; std::optional<color> col; };
N many(Geo g, Mat m, const std::vector<Put>& list, bool cast = true);
/** Merge everything static below a node into one mesh per material. Call once after building a set: thousands of boxes become a handful of draw calls. */
N bake(N root);

// ================================================================== light, camera, world
struct Tone { std::string col; double k; };
struct FaceLight { std::string key = "#fcf1de", shade = "#b4bfe6"; double amt = 0.8, body = 0.3; std::string bodyCol = "#4a5a8a", cast = "#8f8fc4"; };
/** Light preset. sun, amb (sky from above), side (on walls), bounce (from the ground) multiply the paint colour in linear light, before the film curve. */
struct Look {
  std::string name = "day"; Tone sun{"#ffcb9d", 3.75}; double el = 13.8, az = 45.6; Tone amb{"#94a1ff", 0.993}, side{"#d8c7ff", 0.375}, bounce{"#ffb27e", 0.62};
  std::array<std::string, 3> sky{"#4068c8", "#527cde", "#a9bdec"}; double clouds = 0.8, dark = 0, stars = 0, moon = 0; std::optional<std::array<double, 4>> bank;
  std::string fogCol = "#b9c6ea"; double fogNear = 70, fogFar = 420; double haze = 0, hazeLen = 75, hazeFrom = 0, hazeThin = 0, soft = 0;  /* haze > 0 replaces near/far: the most it hides (0.6 = 60 %) and the distance over which it builds up, starting hazeFrom metres away; hazeThin = how much of it is gone 50 m up; soft = how much far things lose their crisp edge, 0.3 = the house style */ double mist = 0, mistY = 0, mistH = 1.5, veil = 0;  /* low fog: strength per metre, ground height, how high it reaches; veil = how much of the sky the air covers */ double sat = 1.09, grey = 0, lamp = 1, expo = 1, bloom = 0.2, bloomAt = 2.2, vig = 0.1, ink = 0.75, lift = 0.045, ao = 1; bool interior = false;
  FaceLight face;
};
Look look(const std::string& name);  // day country golden dusk dawn night firelight street storm mine roomNight ship office cityDay cityNoon avenueDay taxiDay

struct Camera { vec3 pos{0, 1.6, 5}; quat rot; double fov = 75, near = 0.08, far = 900; void lookAt(vec3 target, double roll = 0); vec3 forward() const { return rot * vec3{0, 0, -1}; } mat4 view() const; mat4 proj(double aspect) const { return mat4::perspective(fov, aspect, near, far); } };
struct Lamp { vec3 at; color col; double k = 1, dist = 14; };  // small warm or cold light with a visible pool
/** Where the sun's shadow maps look. Two boxes: a crisp one around the action, a wide one for the street. */
struct ShadowBox { vec3 at; double size = 40, depth = 90, soft = 0.009; };

struct World {
  Look look; vec3 sunDir; N root = group(); Camera cam; double time = 0;
  ShadowBox nearShadow{{0, 0, 0}, 16, 90, 0.009}, farShadow{{0, 0, 0}, 120, 260, 0.009};
  std::vector<Lamp> lamps; std::vector<std::function<void(double, World&)>> ticks, late;  // ticks run before the frame; late ones after the camera is placed (figures turn to face it)
  std::function<void(double, Camera&)> camera;
  vec3 wind{0.3, 0, 0.1};                       // metres per second: low fog, dust, rain and snow drift with it
  struct { vec3 at{0, -1e4, 0}, half; } shelter;  // no rain or dust inside this box: the inside of a car, a tent. World axes
  double fade = 1, flash = 0;  // fade to black (0..1), flash to white (0..1)
  explicit World(Look l = rk::look("day"));
  World(const std::string& l) : World(rk::look(l)) {}
  Node* add(N n) { root->add(n); return n.get(); }
  void sun(vec3 dir) { sunDir = normalize(dir); }  // direction toward the sun
  void tick(std::function<void(double, World&)> f) { ticks.push_back(std::move(f)); }
  void lateTick(std::function<void(double, World&)> f) { late.push_back(std::move(f)); }
  /** Keep an Actor (or anything else a tick uses) alive as long as the world: auto max = w->keep(std::make_shared<Actor>(...)). */
  template <class T> std::shared_ptr<T> keep(std::shared_ptr<T> p) { kept.push_back(p); return p; }
  std::vector<std::shared_ptr<void>> kept;
  void update(double t);
};

/** Camera path. Hold each stop, then one smooth move to the next: move = seconds taken to arrive at t. */
struct Stop { double t; vec3 p; std::optional<vec3> look; double yaw = 0, pitch = 0, roll = 0, fov = 75, move = 0, creep = 0; std::string ease = "inOut"; std::optional<vec3> via; };
std::function<void(double, Camera&)> cameraPath(std::vector<Stop> stops);

// ================================================================== films
struct Word { std::string text; double from, to = 1e9; };
struct Cut { std::string name; double from = 0, to = 0, speed = 1; };  // one shot's place in the finished film, seconds
struct Film { double from = 0, to = 3; std::shared_ptr<World> world; std::vector<Word> captions; std::function<World*(double)> pick; std::string audio; std::function<double(double)> clock; std::vector<Cut> cuts; };  // pick: which world to show at time t (cuts); default: world. clock: film time -> that world's own time
/** One shot of a film: its name, how long it runs on screen, and a function that builds its world. Every shot has its own clock, starting at 0. */
struct Shot { std::string name; double length; std::function<std::shared_ptr<World>()> build; double speed = 1; };
/** Joins shots into a film. Lengths and speeds can be changed without a rebuild in a text file next to the scene's source: scenes/launch.cpp reads scenes/launch_timing.txt,
 *  one line per shot: name seconds [speed]. A longer shot plays on past its last key, a shorter one loses its end; speed 0.5 = slow motion. Order of the lines = order of the shots; a shot without a line keeps its place and its own length;
 *  0 seconds leaves it out. Worlds are built when they are first shown. */
Film joinShots(std::vector<Shot> shots, std::string timing = "", const char* source = __builtin_FILE());
using MakeFilm = std::function<Film()>;
struct RegisterScene { RegisterScene(const std::string& name, MakeFilm f); };
std::map<std::string, MakeFilm>& scenes();
#define RK_JOIN2(a, b) a##b
#define RK_JOIN(a, b) RK_JOIN2(a, b)
/** RK_SCENE(demo) { Film f; ...; return f; } */
#define RK_SCENE(NAME) static rk::Film RK_JOIN(film_, NAME)(); static rk::RegisterScene RK_JOIN(reg_, NAME)(#NAME, RK_JOIN(film_, NAME)); static rk::Film RK_JOIN(film_, NAME)()
}  // namespace rk
