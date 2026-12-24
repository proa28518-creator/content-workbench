# Index of the engine

Made from the headers, so it matches the code. Structs are only named here: their fields, defaults and comments stand in the header itself, which is short. Read the header of a part before you use it for the first time.

## engine/src/rk/scene.h

Scene description: geometry, materials, nodes, lights, camera, world. Nothing here touches the GPU.

- `struct Vertex`: Units are metres, y up. Names follow three.js.
- `struct Geometry`
- `Geo geometry()`: empty
- `Geo boxGeo(double w, double h, double d)`
- `Geo roundBoxGeo(double w, double h, double d, double r, int seg = 3)`
- `Geo planeGeo(double w, double h, int sx = 1, int sy = 1)`: in XY, facing +z, uv (0,0) = bottom left
- `Geo circleGeo(double r, int seg = 32, double a0 = 0, double len = 2 * PI)`: in XY, facing +z
- `Geo ringGeo(double r0, double r1, int seg = 48)`
- `Geo cylinderGeo(double rTop, double rBottom, double h, int seg = 24, bool open = false, double a0 = 0, double len = 2 * PI)`: along y
- `Geo coneGeo(double r, double h, int seg = 24, bool open = false)`
- `Geo sphereGeo(double r, int ws = 24, int hs = 16, double phi0 = 0, double phiLen = 2 * PI, double th0 = 0, double thLen = PI)`
- `Geo icoGeo(double r, int detail = 2)`
- `Geo torusGeo(double R, double r, int rs = 12, int ts = 48, double arc = 2 * PI)`: ring in XY
- `Geo capsuleGeo(double r, double len, int seg = 16)`: along y
- `Geo latheGeo(const std::vector<vec2>& profile, int seg = 32, double a0 = 0, double len = 2 * PI)`: (radius, y) turned round y
- `Geo tubeGeo(const std::vector<vec3>& pts, double r, int seg = 10, int steps = 0, bool closed = false, bool caps = true)`: smooth Catmull-Rom sweep. steps 0 = automatic
- `Geo gridGeo(int nu, int nv, const std::function<vec3(double, double)>& f, bool flip = false)`: Smooth surface from f(u, v), u and v in 0..1. Normals from the surface itself. The tool for car bodies, hoods, fabric. uv = (u, v).
- `Geo loftGeo(const std::vector<std::vector<vec3>>& rings, bool closedRing, double creaseDeg = 40, bool flip = false)`: Loft: join closed or open rings of equal length into a skin.
- `std::vector<vec3> catmull(const std::vector<vec3>& pts, int steps, bool closed = false)`
- `struct Shape`: Flat outline with holes, for extrude and shapeGeo.
- `struct Extrude`: bevel = rounded edge radius; it grows inward, so the outline keeps its size
- `Geo extrudeGeo(const Shape& s, const Extrude& o)`: from z = 0 to z = depth
- `Geo shapeGeo(const Shape& s)`: flat, facing +z, uv = x, y
- `std::vector<uint32_t> triangulate(const std::vector<vec2>& outer, const std::vector<std::vector<vec2>>& holes)`: indices into outer followed by the holes
- `struct Texture`
- `Tex tex(int w, int h, const std::function<void(Canvas&)>& draw, bool repeat = false)`: tex(512, 256, [](Canvas& c) { ... })
- `enum class Pat : int`
- `enum class Side : int`
- `enum class Blend : int`: Card = drawn figure: covers and marks the picture so ink, AO and grading leave it alone
- `struct Surf`: Everything a surface can be. Fields left out keep these defaults. Patterns are drawn in world metres, so no uv work: w, h = size of a brick, slab, plank.
- `uint32_t materialCount = 0`
- `struct Material`
- `Mat surf(const std::string& col, const Surf& s = {})`: Paint, brick, glass, steel... Equal calls return the same material. surf("#12b394", {.pattern = Pat::Brick, .w = 0.6, .h = 0.2})
- `Mat uniqueMat(const std::string& col, const Surf& s = {})`: never shared: for colours that change over time
- `struct Node`
- `N mesh(Geo g, Mat m, vec3 p = {}, quat r = {})`
- `N group(std::vector<N> kids = {})`
- `struct BoxOpt`
- `N box(vec3 size, vec3 centre, Mat m, BoxOpt o = {})`
- `N slab(vec3 a, vec3 b, Mat m, BoxOpt o = {})`: box by two corners
- `N bar(vec3 a, vec3 b, double t, Mat m, bool round = false)`: beam or pole from a to b
- `N plane(double w, double h, Mat m, vec3 p = {}, vec3 rot = {})`: receives, does not cast
- `struct DecalOpt`
- `N decal(Tex t, double w, double h, vec3 p, DecalOpt o = {})`: picture stuck on a surface
- `struct Put`: Many copies of one shape in one draw call.
- `N many(Geo g, Mat m, const std::vector<Put>& list, bool cast = true)`
- `N bake(N root)`: Merge everything static below a node into one mesh per material. Call once after building a set: thousands of boxes become a handful of draw calls.
- `struct Tone`
- `struct FaceLight`
- `struct Look`: Light preset. sun, amb (sky from above), side (on walls), bounce (from the ground) multiply the paint colour in linear light, before the film curve.
- `Look look(const std::string& name)`: day country golden dusk dawn night firelight street storm mine roomNight ship office cityDay cityNoon avenueDay taxiDay
- `struct Camera`
- `struct Lamp`: small warm or cold light with a visible pool
- `struct ShadowBox`: Where the sun's shadow maps look. Two boxes: a crisp one around the action, a wide one for the street.
- `struct World`
- `struct Stop`: Camera path. Hold each stop, then one smooth move to the next: move = seconds taken to arrive at t.
- `std::function<void(double, Camera&)> cameraPath(std::vector<Stop> stops)`
- `struct Word`
- `struct Cut`: one shot's place in the finished film, seconds
- `struct Film`: pick: which world to show at time t (cuts); default: world. clock: film time -> that world's own time
- `struct Shot`: One shot of a film: its name, how long it runs on screen, and a function that builds its world. Every shot has its own clock, starting at 0.
- `Film joinShots(std::vector<Shot> shots, std::string timing = "", const char* source = __builtin_FILE())`: Joins shots into a film. Lengths and speeds can be changed without a rebuild in a text file next to the scene's source: scenes/launch.cpp reads scenes/launch_timing.txt, one line per shot: name seconds [speed]. A longer shot plays on past its last key, a shorter one loses its end; speed 0.5 = slow motion. Order of the lines = order of the shots; a shot without a line keeps its place and its own length; 0 seconds leaves it out. Worlds are built when they are first shown.

## engine/src/kit/air.h

The air of a scene. Say where it is, when it is and what the weather does; the engine picks haze, low fog, wind and what floats about.

- `struct AirOpt`: place:   city  desert  river  field  forest  sea  mountains  battlefield  mine  room  space time:    day  dawn  morning  golden  dusk  night    (empty: taken from the look) weather: clear  hazy  foggy  rain  snow  windy      (windy in a desert = sandstorm) strength: 1 = as in life, 0 = no air effect, 1.5 = heavy. ground = height of the ground or the water.
- `struct Air`: What the rules came up with. Change any of it and hand it to breathe().
- `Air airFor(const AirOpt& o, const Look& l)`
- `void breathe(World& w, const Air& a)`: Fills the world with this air. Call it after the look is set.
- `Air breathe(World& w, const AirOpt& o)`: breathe(*w, {.place = "river", .time = "morning", .weather = "foggy"});

## engine/src/kit/blast.h

Speed and pressure you can see: a shockwave over the road, dust from the wheels, things that whirl away, streaks past a window, a kicked camera.

- `struct ShockOpt`: Everything is a pure function of the time: any frame can be drawn on its own, in any order. auto wave = w->keep(std::make_shared<Shockwave>(ShockOpt{.at = {0, 0, -2}, .start = 0.55}));   w->add(wave->node); w->lateTick([=](double t, World& q) { wave->show(t, q); });      // lateTick: the camera is already placed The blast. It races out fast and slows down: `size` is the radius it would reach in the end, `speed` how fast it starts (metres a second).
- `struct Shockwave`
- `struct DustOpt`: Rolling dust behind wheels. `path` gives the place on the ground between the rear wheels at a time; dust is made while from <= t <= to.
- `struct DustTrail`
- `struct DebrisOpt`: Papers, leaves and cups lie about, hats sit on heads; when the front of `wave` gets to them they whirl away, tumble, float down and lie still again.
- `struct Debris`
- `struct SpeedLinesOpt`: The street outside a car that is far too fast: city colours stretched into streaks on both sides, over the road and behind the rear window. Car space: nose along +x.
- `struct SpeedLines`
- `struct Kick`: A blow to the camera at one moment and the shaking after it. Add kick(t) to the camera position and roll(t) to its roll.
- `vec3 rumble(double t, double k = 1)`: Steady shaking inside a racing car: k = 0 none .. 1 rough.

## engine/src/kit/car.h

Cars: body, wheels, glass, lights, full cabin with a moving steering wheel, and the driver's seat position.

- `struct CarOpt`
- `struct Car`: Nose along local +x, origin on the ground at the middle of the wheelbase, driver on the car's left (local -z).
- `std::shared_ptr<Car> car(const CarOpt& o = {})`
- `struct Parked`: Cheap parked or passing traffic: several cars, few draw calls.
- `N parked(const std::vector<Parked>& list)`
- `N trafficCar(const std::string& type, const std::string& col)`: One cheap car that moves by itself.

## engine/src/kit/city.h

City kit: buildings, shop fronts, pavements, road markings, trees, lamps, signs, traffic lights, speed camera.

- `N wall(double x0, double x1, double y0, double y1, double z, const std::vector<std::array<double, 4>>& holes, double depth, Mat m)`: Wall in the XY plane, front face at z, with rectangular holes {x0, y0, x1, y1}.
- `struct TreeOpt`: col tints the painted leaves
- `N tree(vec3 at, TreeOpt o = {})`
- `struct SpeedCamera`: Roadside speed camera: grey pole, yellow box with a chequered band, lens, flash windows.
- `SpeedCamera speedCamera(double h = 2.45, double turn = 0)`: stands at the origin; lens, flash and red lamp look along local +x, turned by `turn` round the pole (node->rot). Give the turn here, then the heavy outline falls on the shade side. h = middle of the yellow box
- `N streetLamp(vec3 at, double heading, double h = 7)`
- `N trafficLight(vec3 at, double heading, const std::string& state = "green")`
- `N speedSign(vec3 at, double heading, int limit = 25)`
- `N hydrant(vec3 at, double turn = 0, const std::string& col = "#d8382a")`: The demo street: a straight sunny shopping street along world x. Road centre z = 0, lanes run along +x; pavements both sides. from..to = built length. Street furniture. All stand at `at` (foot), front along local +z, turned by `turn`.
- `N litterBin(vec3 at, double turn = 0)`
- `N bench(vec3 at, double turn = 0)`
- `N parkingMeter(vec3 at, double turn = 0)`
- `N letterBox(vec3 at, double turn = 0, const std::string& col = "#2c50b4")`
- `N newsBox(vec3 at, double turn = 0, const std::string& col = "#d8382a")`
- `N planter(vec3 at, double w = 1.6, double turn = 0, double seed = 1)`
- `N menuBoard(vec3 at, double turn = 0, const std::string& a = "SOUP", const std::string& b = "OF THE DAY")`
- `N bollard(vec3 at)`
- `N waterTower(vec3 at, double s = 1)`
- `struct Pigeons`: A few pigeons on the pavement: they peck, look round and fly off toward -z one after another once something scares them. Call put(t) every frame.
- `Pigeons pigeons(const std::vector<vec3>& feet, double seed = 1)`: feet: where each bird stands
- `struct AwningOpt`: Striped shop awning. Back edge on the wall z = 0, from x to x + w at height y.
- `N awning(const AwningOpt& o)`
- `struct Shop`: One shop unit of the ground floor. goods: 0 bakery, 1 books, 2 flowers, 3 clothes, 4 records, 5 tools. icon on the hanging sign: 0 none, 1 cup, 2 book, 3 flower, 4 button, 5 record, 6 spanner.
- `struct FrontOpt`: A brick front in the XY plane, facing +z, from (0, 0) to (w, height()). Shops along the ground floor when `shops` is not empty.
- `N front(const FrontOpt& o)`
- `struct BuildingOpt`: Whole building: fronts on the street side and, when asked, on the two ends; roof with clutter. Street side faces +z, corner at the origin, depth goes to -z.
- `N building(const BuildingOpt& o)`
- `N tower(vec3 at, double w, double d, double h, int kind = 0, int top = 0)`: Glass and stone tower for the skyline. kind: 0 blue glass, 1 dark mullions, 2 stone grid, 3 white floor bands.
- `constexpr double WALK_Y = 0.15`: The ground. The road surface is y = 0, pavement top y = 0.15.
- `N asphalt(double x0, double z0, double x1, double z1, double y = 0)`
- `N pavement(double x0, double z0, double x1, double z1, double corner = 2.5)`: Pavement block with rounded corners and a stone kerb all round.
- `N roadLine(vec2 a, vec2 b, double w = 0.13, const std::string& col = "#f2eee4", double len = 0, double gap = 0)`: Worn road paint: a line from a to b (x, z), or dashes of len with gaps.
- `N zebra(double x0, double x1, double z0, double z1)`: bars run along x
- `N manhole(double x, double z, double r = 0.4)`
- `constexpr double SPEED_CAMERA_X = 0, SPEED_CAMERA_Z = -6.15`: Where the demo's speed camera belongs on cityStreet(): foot on the -z pavement, kept free of other things.
- `struct StreetOpt`
- `N cityStreet(const StreetOpt& o = {})`

## engine/src/kit/fx.h

Small light effects that sit in the 3D world: a star of light, always facing the lens.

- `struct Star`: A star burst: camera flash (halo) or sun glint (no halo). Add `node` to the world, then every frame: star.show(k, place, size, w).

## engine/src/kit/people.h

People: flat ink-outlined figures standing (or sitting) in the 3D world. Two layers:

- `constexpr double UNIT = 0.0028`: Person / Pose / FaceSpec  - what somebody looks like and does, plain data Actor                     - a node in the world that acts over time, redrawn every frame at the size it has on screen metres per figure unit: head radius = 100 units
- `struct Key`: One change in the acting. From time t, over dur seconds. Fields left empty carry on.
- `struct ActorOpt`
- `struct Actor`
- `void seatDriver(Actor& a, const Car& c)`: Puts somebody behind the wheel: hip on the seat, sized so the head sits at the car's driverHead, both hands on the rim. Call after the keys are set and before live().
- `struct GetIn`: Struts to the car and gets in. Add the actor's node to the car's node: every position is in car space (nose +x, the driver's side is -z, the road is y = 0). auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.armsFront = 0.12})); truck->node->add(leo->node); getIn(*leo, *truck, {.from = {2.6, 0, -2.4}, .beside = {0.1, 0, -1.5}, .start = 0, .arrive = 1.4, .sit = 1.75}); leo->live(*w); More keys (faces, looks) can be added before or after. He is in the seat, hands on the wheel, at sit + dur.
- `void getIn(Actor& a, const Car& c, GetIn o)`
- `struct Press`: Only an arm and its hand, big in the picture: for a camera that looks over his arm onto a panel. Points in the space of `parent` (the car's node). The arm comes from `elbow` and presses one point after the other; the last one is held until the end. pressArm(*w, truck->node, {{0.25, b[0]}, {0.7, b[1]}, {1.15, b[2], 9}}, {.elbow = {0.1, 0.75, -0.2}}); t: the fingertip touches; hold: seconds it stays down
- `struct PressArmOpt`: normal: out of the panel, toward the hand. enter: when the arm starts to come in
- `std::shared_ptr<void> pressArm(World& w, N parent, std::vector<Press> list, PressArmOpt o = {})`
- `struct BlownOpt`: Hit by a shockwave at tHit: walks or stands, is thrown along dir (world, on the ground), tumbles, lands, looks up and moves on. Everybody lands well. how: "roll" (head over heels once, comes down sitting, dazed), "cartwheel" (arms and legs out like a star, once round, lands on his feet, staggers), "slide" (sits down and slides away on the bottom, legs up), "cling" (grabs the post at `post` and stands out from it like a flag, to the side of the picture that dir points to; sags, feet down, staggers, keeps holding on), "hat" (leans into it, slides back on his heels, the hat flies off, runs after it) He sees it coming 4 frames before tHit, leans back with his arms up, then flies ONE ...
- `std::shared_ptr<Actor> blown(World& w, const std::string& person, vec3 at, double tHit, vec3 dir, double power = 1, BlownOpt o = {})`
- `struct WalkOpt`: Somebody walking from a to b at a speed (metres a second), in one line: walker(*w, "ivy", {-9, .15, 7}, {6, .15, 7}, 1.2). start: when he is at a. underway: already walking when the scene begins; false = stands at a until start
- `std::shared_ptr<Actor> walker(World& w, const std::string& person, vec3 a, vec3 b, double speed = 1.2, WalkOpt o = {})`
- `void drawPerson(Canvas& c, const std::string& person, const Key& state, double x, double y, double scale, bool seated, const FaceLight& light, double lightAngle = 140)`: Draw one figure flat onto a canvas (character sheets, tests). origin = neck for seated, ground between the feet for standing.
- `vec2 headPlace(const std::string& person, const Key& state, bool seated)`
- `std::vector<std::string> peopleNames()`
- `std::vector<std::string> faceNames()`
- `std::vector<std::string> poseNames()`

## engine/src/kit/truck.h

The pickup of the launch sequence: a wedge of folded steel with one light bar, a door that slides open by itself and a black glass panel with a LAUNCH button.

- `struct TruckOpt`
- `struct Truck : Car`: A Car like any other: nose along local +x, origin on the ground in the middle of the wheelbase, driver on the car's left (local -z). Everything of Car works: put, roll, steer, seat, spinBlur, brakelights, seatDriver(actor, *truck). Things that sit in the truck (the driver) belong on `sprung`, not on `node`: then they rock with the body when it pitches.
- `std::shared_ptr<Truck> truck(const TruckOpt& o = {})`

## engine/src/rk/math.h

Vectors, matrices, colours, seeded random. Column-major matrices, right-handed, y up, camera looks down -z.

- `constexpr double PI = 3.14159265358979323846`
- `double lerp(double a, double b, double t)`
- `double clamp(double v, double a = 0, double b = 1)`
- `double rad(double d)`
- `double smoothstep(double a, double b, double x)`
- `struct vec2`
- `double length(vec2 a)`
- `struct vec3`
- `double dot(vec3 a, vec3 b)`
- `vec3 cross(vec3 a, vec3 b)`
- `double length(vec3 a)`
- `vec3 normalize(vec3 a)`
- `vec3 mix(vec3 a, vec3 b, double t)`
- `struct quat`: Unit quaternion.
- `quat conj(quat q)`
- `quat euler(double x, double y, double z)`: Euler angles, order "XYZ" (the default of a node, same as three.js) or "YXZ" (cameras: yaw, then pitch, then roll).
- `quat eulerYXZ(double x, double y, double z)`
- `struct mat4`
- `mat4 inverse(const mat4& a)`
- `vec3 normalDir(const mat4& a, vec3 n)`: Transforms a normal (inverse transpose of the 3x3 part), normalised.
- `struct color`: Linear-light colour. Build from a screen colour with hex("#rrggbb").
- `double toLinear(double c)`
- `double toSRGB(double c)`
- `color hex(const std::string& s)`
- `color mix(color a, color b, double t)`
- `std::string toHex(color c)`
- `struct rng`: Seeded random: the same seed always gives the same sequence.
- `double ease(double u, const std::string& kind = "inOut")`: Movement curves. "inOut" leaves a little early, "soft" starts and stops evenly.

## engine/src/rk/canvas.h

A software 2D canvas with the HTML canvas vocabulary: paths, fills, strokes with round joins, clips, gradients, text.

- `struct Rgba`: Every drawn character, sign, label and window grid goes through it. No system libraries: the same picture on every machine. Screen colour with alpha, 0..1, straight (not premultiplied). Reads "#rgb", "#rrggbb", "rgb(..)", "rgba(..)", "white", "transparent".
- `Rgba mixHex(Rgba a, Rgba b, double t)`: Mix two screen colours (in screen space, like the drawing style wants).
- `Rgba rgba(Rgba c, double a)`: Same colour with another alpha.
- `struct Gradient`
- `struct Paint`
- `struct Affine`: x' = a x + c y + e, y' = b x + d y + f
- `struct Font`: TrueType outlines. Loaded once per file from assets/fonts.
- `class Canvas`
- `struct P2`: corner = 1 keeps a sharp corner there
- `struct Ink`
- `Ink fillInk(Paint f)`
- `Ink strokeInk(Paint s, double w)`
- `Ink bothInk(Paint f, Paint s, double w)`
- `void curve(Canvas& c, const Pts& p, bool closed = true, double k = 1.0 / 6)`: Smooth path through points.
- `void poly(Canvas& c, const Pts& p, bool closed = true)`
- `void paint(Canvas& c, const Ink& i)`
- `void line(Canvas& c, const Pts& p, Paint stroke, double w, bool smooth = true)`
- `void ell(Canvas& c, double x, double y, double rx, double ry, double rot, const Ink& i)`
- `struct At`
- `void at(Canvas& c, const At& a, const std::function<void()>& fn)`
- `void clipped(Canvas& c, const std::function<void()>& fn)`: Clip to the current path while fn draws.
- `void radial(Canvas& c, const std::function<double(double)>& r, int n = 96)`
- `void taper(Canvas& c, vec2 a, vec2 b, vec2 e, double w0, double wm, double w1, Paint fill, int n = 18)`: Tapered stroke along a quadratic a-b-c: width goes w0 -> wm -> w1.
- `bool savePNG(const std::string& path, int w, int h, const uint8_t* rgba, bool premultiplied, bool flip = false)`
