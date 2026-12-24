// Props, sets and cartoon FX for "The Exploding Trousers".
#include "pants_props.hpp"
#include <cstdio>

namespace pants {

// ================================================================ helpers
std::shared_ptr<Actor> addActor(World& w, const std::string& who, vec3 at, double base, double turn) {
  auto a = w.keep(std::make_shared<Actor>(who, ActorOpt{.at = at, .base = base, .turn = turn}));
  w.add(a->node);
  return a;
}

N signPost(const std::string& text, double w, double h, vec3 at, double yaw, const std::string& bg, const std::string& fg, double fontPx) {
  Tex t = tex(512, 256, [=](Canvas& c) {
    c.fillStyle(bg); c.fillRect(0, 0, 512, 256);
    c.strokeStyle("#2a2018"); c.lineWidth(14); c.strokeRect(7, 7, 498, 242);
    c.fillStyle(fg); c.textAlign("center"); c.textBaseline("middle");
    double px = fontPx * 256;
    c.font("Anton-Regular", px);
    while (px > 18 && c.measureText(text) > 460) { px *= 0.92; c.font("Anton-Regular", px); }
    c.fillText(text, 256, 134);
  });
  auto g = group();
  g->add(box({w + 0.08, h + 0.08, 0.05}, {0, 0, 0}, surf("#3a2c1e", {.rough = 0.9})));
  g->add(decal(t, w, h, {0, 0, 0.032}));
  g->pos = at; g->rot = euler(0, yaw, 0);
  return g;
}

N woodCrate(vec3 centre, vec3 size, const std::string& col) {
  auto g = group();
  Mat m = surf(col, {.pattern = Pat::Planks, .w = 0.28, .h = 0.09});
  g->add(box(size, centre, m, {.r = 0.015}));
  Mat dark = surf("#6a4c2c", {.pattern = Pat::Planks, .w = 0.28, .h = 0.09});
  for (double dx : {-0.42, 0.42}) g->add(box({0.07 * size.x, size.y + 0.02, size.z + 0.02}, {centre.x + dx * size.x, centre.y, centre.z}, dark));
  return g;
}

// ================================================================ trousers
Tex trousersTex(bool torn, bool singed, bool sulphur) {
  const std::string cloth = sulphur ? "#cdb54c" : "#6f8096", band = sulphur ? "#9c8a32" : "#52637a";
  const std::string patch1 = sulphur ? "#b09a3e" : "#936c46", patch2 = sulphur ? "#a89544" : "#4f6076";
  return tex(320, 480, [=](Canvas& c) {
    c.clear();
    c.lineJoin("round"); c.lineCap("round");
    // outline path, waist at the top
    std::vector<vec2> p = {{78, 36}, {242, 36}, {252, 86}, {238, 232}, {252, 448}, {186, 456}, {160, 250}, {136, 456}, {68, 448}, {82, 232}, {68, 86}};
    if (torn) {
      // ragged hems and a bite out of the right leg
      p = {{78, 36}, {242, 36}, {252, 86}, {236, 220}, {250, 300}, {226, 330}, {244, 372}, {228, 420}, {250, 446}, {212, 432}, {190, 458}, {172, 424}, {160, 250}, {140, 448}, {116, 426}, {94, 456}, {76, 420}, {66, 446}, {86, 360}, {70, 320}, {84, 250}, {80, 232}, {68, 86}};
    }
    c.beginPath(); c.moveTo(p[0].x, p[0].y); for (size_t i = 1; i < p.size(); i++) c.lineTo(p[i].x, p[i].y); c.closePath();
    c.fillStyle(cloth); c.fill();
    c.strokeStyle("#151b28"); c.lineWidth(14); c.stroke();
    c.save(); c.beginPath(); c.moveTo(p[0].x, p[0].y); for (size_t i = 1; i < p.size(); i++) c.lineTo(p[i].x, p[i].y); c.closePath(); c.clip();
    // waistband
    c.fillStyle(band); c.fillRect(56, 30, 208, 46);
    c.strokeStyle("#151b28"); c.lineWidth(6); c.beginPath(); c.moveTo(56, 76); c.lineTo(264, 76); c.stroke();
    for (double x : {92.0, 160.0, 228.0}) { c.fillStyle(cloth); c.fillRect(x - 6, 34, 12, 46); c.strokeStyle("#151b28"); c.lineWidth(4); c.strokeRect(x - 6, 34, 12, 46); }
    // fly and pockets
    c.strokeStyle("#2c3648"); c.lineWidth(5);
    c.beginPath(); c.moveTo(160, 76); c.lineTo(160, 158); c.stroke();
    c.beginPath(); c.moveTo(84, 120); c.quadraticCurveTo(112, 142, 140, 118); c.stroke();
    c.beginPath(); c.moveTo(236, 120); c.quadraticCurveTo(208, 142, 180, 118); c.stroke();
    // seams
    c.beginPath(); c.moveTo(86, 100); c.lineTo(94, 430); c.moveTo(234, 100); c.lineTo(224, 430); c.stroke();
    c.beginPath(); c.moveTo(160, 158); c.lineTo(160, 248); c.stroke();
    // patches
    c.fillStyle(patch1); c.fillRect(92, 282, 52, 54);
    c.strokeStyle("#3a2716"); c.lineWidth(3); c.setLineDash({6, 5}); c.strokeRect(96, 286, 44, 46); c.setLineDash({});
    c.fillStyle(patch2); c.fillRect(196, 168, 42, 50);
    c.strokeStyle("#222c3e"); c.setLineDash({5, 4}); c.strokeRect(200, 172, 34, 42); c.setLineDash({});
    c.restore();
    if (singed) {
      auto scorch = [&](double x, double y, double r) {
        c.fillStyle("#43342a"); c.globalAlpha(0.85); c.beginPath();
        for (int i = 0; i < 12; i++) { double a = i * PI / 6, rr = r * (i % 2 ? 0.65 : 1.0); if (i == 0) c.moveTo(x + rr * std::cos(a), y + rr * std::sin(a)); else c.lineTo(x + rr * std::cos(a), y + rr * std::sin(a)); }
        c.closePath(); c.fill(); c.globalAlpha(1);
        c.fillStyle("#c86a20"); c.beginPath(); c.arc(x, y, r * 0.32, 0, 2 * PI); c.fill();
      };
      scorch(122, 392, 34); scorch(214, 350, 28); scorch(150, 214, 20);
    }
  });
}

Mat trousersMat(bool torn, bool singed, double emit, bool sulphur) {
  return surf("#ffffff", {.pattern = Pat::None, .rough = 1.0, .emit = emit, .side = Side::Double, .map = trousersTex(torn, singed, sulphur), .alphaTest = 0.45});
}

N trousersNode(double w, double h, bool torn, bool singed, double emit, bool sulphur) {
  auto n = plane(w, h, trousersMat(torn, singed, emit, sulphur), {}, {});
  return n;
}

// ================================================================ bottles, churns, sprayer, flowers
N bottleNode(double h, const std::string& label) {
  auto g = group();
  Mat glass = surf("#d9a426", {.rough = 0.35, .env = 0.15});
  Mat dark = surf("#3a2c18", {.rough = 0.8});
  g->add(mesh(cylinderGeo(0.075, 0.08, 0.21, 18), glass, {0, 0.105, 0}));
  g->add(mesh(cylinderGeo(0.035, 0.072, 0.06, 18), glass, {0, 0.24, 0}));
  g->add(mesh(cylinderGeo(0.036, 0.036, 0.055, 16), glass, {0, 0.295, 0}));
  g->add(mesh(cylinderGeo(0.042, 0.042, 0.035, 16), dark, {0, 0.335, 0}));
  Tex t = tex(256, 160, [=](Canvas& c) {
    c.fillStyle("#f4ecd4"); c.fillRect(0, 0, 256, 160);
    c.fillStyle("#c8342a"); c.fillRect(0, 0, 256, 34);
    c.fillStyle("#fff4d0"); c.textAlign("center"); c.textBaseline("middle"); c.font("Anton-Regular", 26); c.fillText("GOVT. SPRAY", 128, 18);
    c.fillStyle("#231a12"); c.font("Anton-Regular", 46); c.fillText(label, 128, 78);
    c.font("ArchivoNarrow-Bold", 24); c.fillStyle("#7a241c"); c.fillText("SODIUM CHLORATE", 128, 126);
  });
  g->add(decal(t, 0.135, 0.10, {0, 0.125, 0.083}));
  g->scl = vec3{h / 0.36, h / 0.36, h / 0.36};
  return g;
}
N yellowBottle(double h) { return bottleNode(h, "WEEDKILLER"); }

N churnNode(double h) {
  auto g = group();
  Mat steel = surf("#b9c2ca", {.rough = 0.42, .metal = 0.45, .env = 0.12});
  Mat band = surf("#8a949e", {.rough = 0.5, .metal = 0.3, .env = 0.08});
  Mat lid = surf("#6f7a84", {.rough = 0.5, .metal = 0.3});
  g->add(mesh(cylinderGeo(0.19, 0.20, 0.50, 22), steel, {0, 0.25, 0}));
  g->add(mesh(cylinderGeo(0.125, 0.19, 0.11, 22), steel, {0, 0.55, 0}));
  g->add(mesh(cylinderGeo(0.135, 0.135, 0.055, 22), band, {0, 0.63, 0}));
  g->add(mesh(cylinderGeo(0.105, 0.125, 0.06, 22), lid, {0, 0.685, 0}));
  g->add(mesh(torusGeo(0.195, 0.018, 8, 26), band, {0, 0.10, 0}));
  g->add(mesh(torusGeo(0.185, 0.015, 8, 26), band, {0, 0.42, 0}));
  // side handles
  g->add(bar({-0.20, 0.44, 0}, {-0.29, 0.57, 0}, 0.03, lid, true));
  g->add(bar({0.20, 0.44, 0}, {0.29, 0.57, 0}, 0.03, lid, true));
  g->scl = vec3{h / 0.72, h / 0.72, h / 0.72};
  return g;
}

N sprayerTankNode() {
  auto g = group();
  Mat tank = surf("#e8e2d2", {.rough = 0.4, .env = 0.1});
  Mat red = surf("#b63a2e", {.rough = 0.5});
  Mat steel = surf("#9aa2aa", {.rough = 0.45, .metal = 0.4});
  Mat hose = surf("#3a3630", {.rough = 0.9});
  g->add(mesh(cylinderGeo(0.17, 0.17, 0.46, 20), tank, {0, 0.30, 0}));
  g->add(mesh(cylinderGeo(0.17, 0.17, 0.05, 20), red, {0, 0.535, 0}));
  g->add(mesh(cylinderGeo(0.06, 0.06, 0.12, 16), steel, {0, 0.60, 0}));
  g->add(mesh(cylinderGeo(0.09, 0.09, 0.04, 16), red, {0, 0.67, 0}));
  // pump handle
  g->add(bar({0, 0.68, 0}, {0, 0.84, 0}, 0.028, steel, true));
  g->add(bar({-0.14, 0.84, 0}, {0.14, 0.84, 0}, 0.036, red, true));
  // lance leaning beside the tank
  g->add(bar({0.26, 0.03, 0.02}, {0.46, 1.08, 0.05}, 0.028, steel, true));
  g->add(mesh(coneGeo(0.055, 0.12, 14, true), red, {0.47, 1.12, 0.055}, euler(0, 0, -0.2)));
  // hose
  g->add(mesh(tubeGeo({{0.10, 0.18, 0.05}, {0.26, 0.10, 0.08}, {0.30, 0.30, 0.05}, {0.26, 0.55, 0.03}}, 0.018, 8), hose));
  return g;
}

N flowerNode(vec3 at, double s) {
  Mat stem = surf("#4f7a2a", {.rough = 0.95});
  Mat leaf = surf("#5f8f30", {.rough = 0.95});
  Mat gold = surf("#f6c21c", {.rough = 0.75, .emit = 0.10});
  Mat centre = surf("#d99412", {.rough = 0.75, .emit = 0.08});
  auto g = group();
  g->add(mesh(cylinderGeo(0.012, 0.018, 0.52, 8), stem, {0, 0.26, 0}));
  { auto n = mesh(sphereGeo(1, 8, 6), leaf, {-0.09, 0.24, 0.0}, euler(0, 0, 0.5)); n->scl = {0.11, 0.028, 0.055}; g->add(n); }
  { auto n = mesh(sphereGeo(1, 8, 6), leaf, {0.08, 0.15, 0.02}, euler(0, 0, -0.55)); n->scl = {0.10, 0.026, 0.05}; g->add(n); }
  // a flat-topped cluster of small round blooms: ragwort
  for (double dx : {-0.055, 0.055, 0.0}) for (double dz : {-0.04, 0.045}) {
    double hh = 0.52 + (dx * 0.3);
    auto n = mesh(sphereGeo(0.058, 10, 7), gold, {dx, hh, dz}); n->scl = {1.0, 0.72, 1.0}; g->add(n);
    g->add(mesh(sphereGeo(0.026, 8, 5), centre, {dx, hh + 0.034, dz}));
  }
  g->pos = at; g->scl = {s, s, s};
  return g;
}

// ================================================================ droplets and steam
void Droplets::init(World& w, int n, vec3 lo, vec3 hi, double speed_, double size_, const std::string& col_, double opacity, bool rise_, double seed, bool grow_) {
  speed = speed_; rise = rise_; grow = grow_; col = col_; top = hi.y; bottom = lo.y; swirl = (hi.x - lo.x) * 0.02 + 0.03;
  Mat mat = surf(col_, {.rough = 0.3, .opacity = opacity, .blend = Blend::Alpha, .depthWrite = false, .unlit = true, .fog = true});
  Geo g = rise_ ? sphereGeo(1.0, 10, 7) : cylinderGeo(0.5, 0.5, 1.0, 6);
  rng r(seed);
  for (int i = 0; i < n; i++) {
    auto node = mesh(g, mat);
    w.add(node); nodes.push_back(node);
    vec3 p{lerp(lo.x, hi.x, r()), 0, lerp(lo.z, hi.z, r())};
    base.push_back(p); phase.push_back(r()); size.push_back(size_ * (0.65 + 0.7 * r()));
  }
}
void Droplets::show(double t) const {
  for (size_t i = 0; i < nodes.size(); i++) {
    double u = std::fmod(phase[i] + speed * t / std::max(0.2, top - bottom), 1.0);
    if (u < 0) u += 1.0;
    double y = rise ? bottom + (top - bottom) * u : top - (top - bottom) * u;
    double x = base[i].x + swirl * std::sin(6.3 * u + phase[i] * 37.0), z = base[i].z + swirl * std::cos(5.1 * u + phase[i] * 23.0);
    nodes[i]->pos = {x, y, z};
    double s = size[i] * (grow ? (0.45 + 1.3 * u) : 1.0);
    nodes[i]->scl = rise ? vec3{s, s, s} : vec3{s, s * 5.0, s};
  }
}

// ================================================================ fireball
void Fireball::init(World& w, vec3 at_, double seed) {
  at = at_;
  rng r(seed);
  Mat fireA = surf("#ff8a1e", {.rough = 1.0, .emit = 3.0});
  Mat fireB = surf("#ffd24a", {.rough = 1.0, .emit = 3.4});
  Mat smokeM = surf("#7d7670", {.rough = 1.0, .opacity = 0.55, .blend = Blend::Alpha, .depthWrite = false, .unlit = true});
  Geo sph = sphereGeo(1.0, 12, 9);
  for (int i = 0; i < 12; i++) {
    auto n = mesh(sph, i % 2 ? fireA : fireB); w.add(n); fire.push_back(n);
    double a = r() * 6.283, b = (r() - 0.35) * 1.7, sp = 0.35 + 0.65 * r();
    dir.push_back(normalize(vec3{std::cos(a) * sp, 0.45 + 0.85 * std::fabs(b) + 0.25 * r(), std::sin(a) * sp}));
    r0.push_back(0.34 + 0.42 * r()); delay.push_back(0.08 * r());
  }
  for (int i = 0; i < 12; i++) {
    auto n = mesh(sph, smokeM); w.add(n); smoke.push_back(n);
    double a = r() * 6.283, sp = 0.25 + 0.55 * r();
    dir.push_back(normalize(vec3{std::cos(a) * sp, 0.55 + 0.55 * r(), std::sin(a) * sp}));
    r0.push_back(0.42 + 0.45 * r()); delay.push_back(0.04 + 0.12 * r());
  }
}
void Fireball::show(double t, double hit) const {
  for (size_t i = 0; i < fire.size(); i++) {
    double dt = t - hit - delay[i]; double k = dt / 0.32; bool on = dt >= 0 && k < 1.0;
    fire[i]->visible = on;
    if (!on) { fire[i]->scl = {0.001, 0.001, 0.001}; }
    else { double s = r0[i] * (0.35 + 1.05 * std::sin(PI * std::pow(k, 0.6))); fire[i]->scl = {s, s, s}; fire[i]->pos = at + dir[i] * (r0[i] * 1.15 * k) + vec3{0, 0.45 * k, 0}; }
  }
  for (size_t i = 0; i < smoke.size(); i++) {
    double dt = t - hit - delay[i]; double k = clamp(dt / 0.9); bool on = dt >= 0;
    smoke[i]->visible = on;
    if (!on) { smoke[i]->scl = {0.001, 0.001, 0.001}; }
    else { double s = r0[i] * (0.55 + 1.75 * std::pow(k, 0.7)) * (1.0 - 0.35 * k * k); smoke[i]->scl = {s, s * 0.9, s}; smoke[i]->pos = at + dir[i] * (0.3 + 1.3 * k) + vec3{0, 0.2 + 0.7 * k, 0}; }
  }
}

// ================================================================ parlour
std::shared_ptr<World> parlour() {
  auto w = std::make_shared<World>("office");
  Look& L = w->look; L.expo = 1.04; L.bloom = 0.45; L.vig = 0.16; L.face.cast = "#fff0dc";
  w->sun({0.35, 0.75, -0.55});
  breathe(*w, {.place = "room"});
  Mat floor = surf("#7b5636", {.pattern = Pat::Planks, .w = 1.8, .h = 0.17});
  Mat wallLower = surf("#8a6a48", {.pattern = Pat::Planks, .w = 1.2, .h = 0.18});
  Mat wallUpper = surf("#d9c29a", {.pattern = Pat::Paint});
  Mat trim = surf("#efe4cc", {.rough = 0.85});
  Mat darkWood = surf("#5c3f28", {.pattern = Pat::Planks, .w = 0.9, .h = 0.14});
  Mat iron = surf("#2d2d34", {.rough = 0.55, .metal = 0.3});
  N set = group();
  set->add(slab({-3.6, -0.12, -2.6}, {3.8, 0.0, 6.0}, floor));
  set->add(slab({-3.6, 3.15, -2.6}, {3.8, 3.3, 6.0}, surf("#c9b590")));
  set->add(wall(-3.6, 3.8, 0.0, 3.15, -2.5, {{0.95, 1.15, 2.35, 2.35}}, 0.22, wallUpper));
  set->add(slab({-3.55, 0.0, -2.49}, {3.75, 1.0, -2.46}, wallLower));
  set->add(slab({-3.55, 0.98, -2.49}, {3.75, 1.06, -2.43}, trim));
  set->add(slab({-3.55, 0.0, -2.49}, {3.75, 0.14, -2.43}, trim));
  set->add(slab({-3.62, 0, -2.5}, {-3.5, 3.15, 4.5}, wallUpper));
  set->add(slab({-3.58, 0, -2.46}, {-3.54, 1.0, 4.5}, wallLower));
  set->add(slab({3.5, 0, -2.5}, {3.62, 3.15, 4.5}, wallUpper));
  set->add(slab({3.54, 0, -2.46}, {3.58, 1.0, 4.5}, wallLower));
  Tex view = tex(256, 256, [](Canvas& c) {
    auto g = c.createLinearGradient(0, 0, 0, 256); g.addColorStop(0, "#4f8fe0"); g.addColorStop(0.65, "#a8d4f4"); g.addColorStop(1, "#e8f2d8"); c.fillStyle(Paint(g)); c.fillRect(0, 0, 256, 256);
    c.fillStyle("#fff0a8"); c.beginPath(); c.arc(198, 46, 26, 0, 2 * PI); c.fill();
    c.fillStyle("#6f9a4a"); c.beginPath(); c.ellipse(70, 250, 180, 86, 0, 0, 2 * PI); c.fill();
    c.fillStyle("#557d38"); c.beginPath(); c.ellipse(210, 258, 140, 70, 0, 0, 2 * PI); c.fill();
    c.fillStyle("#8a5a3a"); c.fillRect(100, 190, 46, 36); c.fillStyle("#a83c2e"); c.beginPath(); c.moveTo(92, 192); c.lineTo(123, 164); c.lineTo(154, 192); c.closePath(); c.fill();
    c.fillStyle("#f4f4f0"); c.beginPath(); c.arc(38, 70, 20, 0, 2 * PI); c.arc(66, 64, 26, 0, 2 * PI); c.arc(96, 72, 18, 0, 2 * PI); c.fill();
  });
  set->add(plane(1.42, 1.22, surf("#ffffff", {.map = view, .unlit = true}), {1.65, 1.75, -2.38}));
  set->add(box({1.52, 0.09, 0.10}, {1.65, 2.39, -2.46}, trim));
  set->add(box({1.52, 0.09, 0.10}, {1.65, 1.11, -2.46}, trim));
  set->add(box({0.09, 1.34, 0.10}, {0.91, 1.75, -2.46}, trim));
  set->add(box({0.09, 1.34, 0.10}, {2.39, 1.75, -2.46}, trim));
  set->add(box({0.06, 1.25, 0.06}, {1.65, 1.75, -2.42}, trim));
  set->add(box({1.42, 0.06, 0.06}, {1.65, 1.75, -2.42}, trim));
  set->add(box({1.74, 0.07, 0.22}, {1.65, 1.05, -2.36}, trim));
  Mat curtain = surf("#a8443a", {.pattern = Pat::Siding, .w = 0.11, .h = 0.7, .rough = 1.0});
  set->add(box({0.28, 1.5, 0.12}, {0.82, 1.74, -2.33}, curtain));
  set->add(box({0.28, 1.5, 0.12}, {2.48, 1.74, -2.33}, curtain));
  set->add(bar({0.62, 2.5, -2.33}, {2.68, 2.5, -2.33}, 0.045, darkWood, true));
  Tex cowArt = tex(256, 256, [](Canvas& c) {
    c.fillStyle("#e8d8b0"); c.fillRect(0, 0, 256, 256);
    c.fillStyle("#6f9a4a"); c.fillRect(0, 190, 256, 66);
    c.fillStyle("#f2f0ea"); c.beginPath(); c.ellipse(128, 150, 82, 52, 0, 0, 2 * PI); c.fill();
    c.fillStyle("#2e2b2a"); c.beginPath(); c.ellipse(92, 128, 26, 20, 0.4, 0, 2 * PI); c.fill(); c.beginPath(); c.ellipse(172, 152, 22, 16, -0.3, 0, 2 * PI); c.fill();
    c.fillStyle("#f2f0ea"); c.beginPath(); c.ellipse(176, 100, 34, 30, 0, 0, 2 * PI); c.fill();
    c.fillStyle("#e79a9a"); c.beginPath(); c.ellipse(196, 108, 16, 12, 0, 0, 2 * PI); c.fill();
    c.fillStyle("#2a2422"); c.beginPath(); c.arc(172, 94, 4, 0, 2 * PI); c.fill();
    c.fillStyle("#d8a13a"); c.beginPath(); c.arc(128, 44, 20, 0, 2 * PI); c.fill();
  });
  set->add(box({1.06, 1.06, 0.06}, {-1.35, 1.95, -2.44}, darkWood));
  set->add(decal(cowArt, 0.90, 0.90, {-1.35, 1.95, -2.40}));
  set->add(box({0.95, 2.0, 0.34}, {3.0, 1.0, -2.28}, darkWood));
  for (double yy : {0.85, 1.35, 1.85}) set->add(box({0.85, 0.045, 0.3}, {3.0, yy, -2.10}, trim));
  for (double xx : {2.72, 3.0, 3.28}) set->add(mesh(cylinderGeo(0.14, 0.14, 0.03, 18), surf("#e8e0cc"), {xx, 0.98, -2.06}, euler(PI / 2 + 0.25, 0, 0)));
  Mat rugM = surf("#9c3f33", {.rough = 1.0});
  set->add(box({2.9, 0.025, 2.0}, {0.1, 0.012, 0.05}, rugM));
  set->add(box({2.55, 0.03, 1.65}, {0.1, 0.014, 0.05}, surf("#c69a56", {.rough = 1.0})));
  set->add(box({2.25, 0.034, 1.35}, {0.1, 0.016, 0.05}, rugM));
  // table on the right
  set->add(box({1.15, 0.07, 0.72}, {1.78, 0.80, -0.55}, darkWood, {.r = 0.02}));
  for (double dx : {-0.48, 0.48}) for (double dz : {-0.27, 0.27}) set->add(box({0.07, 0.78, 0.07}, {1.78 + dx, 0.39, -0.55 + dz}, darkWood));
  // chair centre-right where the trousers sit
  {
    N ch = group();
    ch->add(box({0.52, 0.06, 0.50}, {0, 0.50, 0}, darkWood, {.r = 0.015}));
    ch->add(box({0.52, 0.72, 0.06}, {0, 0.86, -0.22}, darkWood, {.r = 0.015}));
    ch->add(box({0.40, 0.34, 0.03}, {0, 0.86, -0.185}, surf("#8a5a3a", {.pattern = Pat::Planks, .w = 0.4, .h = 0.12})));
    for (double dx : {-0.22, 0.22}) for (double dz : {-0.20, 0.20}) ch->add(box({0.055, 0.50, 0.055}, {dx, 0.25, dz}, darkWood));
    ch->pos = {0.72, 0, -0.45}; ch->rot = euler(0, 0.28, 0); set->add(ch);
  }
  // stove on the left
  {
    vec3 s{-2.45, 0, -1.55};
    set->add(box({0.86, 0.74, 0.72}, {s.x, 0.42, s.z}, iron, {.r = 0.05}));
    set->add(box({0.98, 0.07, 0.84}, {s.x, 0.82, s.z}, iron, {.r = 0.02}));
    for (double dx : {-0.36, 0.36}) for (double dz : {-0.28, 0.28}) set->add(box({0.08, 0.10, 0.08}, {s.x + dx, 0.05, s.z + dz}, iron));
    Mat glow = surf("#ffb43a", {.rough = 0.8, .emit = 2.4, .emitCol = "#ff8a20"});
    set->add(box({0.44, 0.36, 0.04}, {s.x, 0.40, s.z + 0.37}, glow));
    set->add(box({0.54, 0.06, 0.06}, {s.x, 0.64, s.z + 0.375}, iron));
    set->add(box({0.54, 0.06, 0.06}, {s.x, 0.16, s.z + 0.375}, iron));
    for (double dx : {-0.24, 0.24}) set->add(box({0.06, 0.44, 0.06}, {s.x + dx, 0.40, s.z + 0.375}, iron));
    set->add(bar({s.x + 0.18, 0.86, s.z - 0.22}, {s.x + 0.18, 3.2, s.z - 0.22}, 0.13, iron, true));
    set->add(mesh(sphereGeo(0.16, 14, 10), surf("#c85a30", {.rough = 0.5, .metal = 0.2}), {s.x - 0.2, 0.97, s.z}));
    set->add(bar({s.x - 0.2, 1.10, s.z}, {s.x - 0.04, 0.98, s.z + 0.04}, 0.035, surf("#c85a30", {.rough = 0.5}), true));
    Mat logM = surf("#7a5632", {.pattern = Pat::Planks, .w = 0.4, .h = 0.1});
    for (int i = 0; i < 3; i++) for (int j = 0; j < 2; j++) set->add(mesh(cylinderGeo(0.07, 0.07, 0.52, 10), logM, {s.x + 0.78 + j * 0.15, 0.08 + i * 0.14, s.z + 0.05}, euler(PI / 2, 0, 0.1)));
  }
  set->add(box({1.0, 0.07, 0.2}, {-1.3, 1.25, -2.35}, darkWood));
  w->add(bake(set));
  w->lamps = {{{-1.4, 2.1, 0.6}, hex("#ffc47a"), 1.5, 7.5}, {{1.65, 1.75, -1.9}, hex("#ffe2b8"), 1.1, 5.5}};
  w->nearShadow = {{0, 0.5, -0.4}, 12};
  return w;
}

// ================================================================ field
std::shared_ptr<World> field(const std::string& mode, double density) {
  std::string lookName = mode == "dusk" ? "dusk" : mode == "golden" ? "golden" : "country";
  auto w = std::make_shared<World>(lookName);
  if (mode == "day") w->sun({0.35, 0.8, -0.5});
  else if (mode == "golden") w->sun({0.55, 0.3, -0.55});
  else w->sun({0.5, 0.14, -0.6});
  AirOpt ao; ao.place = "field"; ao.time = mode == "dusk" ? "dusk" : mode == "golden" ? "golden" : "day";
  breathe(*w, ao);
  Look& L = w->look; L.vig = 0.12; L.sat = std::max(L.sat, 1.0);
  Mat grass = surf("#77953a", {.pattern = Pat::Grass});
  Mat earth = surf("#b28a55", {.pattern = Pat::Dirt, .w = 1.5, .h = 1.5});
  Mat wood = surf("#8a6844", {.pattern = Pat::Planks, .w = 0.5, .h = 0.12});
  Mat roof = surf("#963c2c", {.rough = 0.95});
  N set = group();
  set->add(box({700, 0.4, 700}, {0, -0.2, 0}, grass));
  set->add(box({1.7, 0.4, 130}, {0, -0.197, -45}, earth));
  // fence line across the middle distance with a gap for the path
  for (int i = -10; i <= 10; i++) {
    double x = i * 2.6 + 0.2;
    if (std::fabs(x) < 1.6) continue;
    set->add(box({0.14, 1.1, 0.14}, {x, 0.55, -4.0}, wood));
  }
  for (double z : {-4.0}) {
    set->add(box({12.4, 0.10, 0.07}, {-8.3, 0.38, z}, wood));
    set->add(box({12.4, 0.10, 0.07}, {-8.3, 0.82, z}, wood));
    set->add(box({12.4, 0.10, 0.07}, {8.6, 0.38, z}, wood));
    set->add(box({12.4, 0.10, 0.07}, {8.6, 0.82, z}, wood));
  }
  // farmhouse, barn, silo in the distance
  set->add(box({8, 3.6, 5.5}, {-14, 1.8, -30}, surf("#e6d6b4", {.rough = 0.95})));
  { auto r = box({4.6, 0.22, 6.3}, {-16.2, 4.75, -30}, roof); r->rot = euler(0, 0, 0.6); set->add(r); }
  { auto r = box({4.6, 0.22, 6.3}, {-11.8, 4.75, -30}, roof); r->rot = euler(0, 0, -0.6); set->add(r); }
  set->add(box({0.6, 1.7, 0.6}, {-16.6, 5.6, -30.6}, surf("#9a8a7a", {.rough = 0.95})));
  for (double wx : {-16.4, -11.6}) set->add(box({0.9, 0.9, 0.06}, {wx, 2.3, -27.22}, surf("#3a4a5c", {.rough = 0.4})));
  set->add(box({0.9, 1.9, 0.06}, {-14, 0.95, -27.22}, surf("#6a4630", {.rough = 0.9})));
  set->add(box({9, 4.2, 6}, {11, 2.1, -36}, surf("#9a3e30", {.rough = 0.95})));
  { auto r = box({5.2, 0.24, 6.8}, {8.8, 5.15, -36}, surf("#4a4448", {.rough = 0.95})); r->rot = euler(0, 0, 0.55); set->add(r); }
  { auto r = box({5.2, 0.24, 6.8}, {13.2, 5.15, -36}, surf("#4a4448", {.rough = 0.95})); r->rot = euler(0, 0, -0.55); set->add(r); }
  set->add(box({1.6, 2.6, 0.08}, {11, 1.3, -32.95}, surf("#e8e0d0", {.rough = 0.9})));
  set->add(mesh(cylinderGeo(1.5, 1.6, 7.5, 16), surf("#b8bcc0", {.rough = 0.7}), {18, 3.75, -39}));
  set->add(mesh(coneGeo(1.8, 1.8, 16), surf("#7a8088", {.rough = 0.8}), {18, 8.4, -39}));
  // distant hills
  auto hill = [&](vec3 p, vec3 s, const std::string& col) { auto h = mesh(sphereGeo(1, 24, 12), surf(col, {.rough = 1.0}), p); h->scl = s; set->add(h); };
  hill({-58, -10, -112}, {72, 32, 36}, "#6f9046");
  hill({48, -9, -122}, {78, 28, 40}, "#789650");
  hill({0, -13, -168}, {118, 44, 50}, "#86a07c");
  hill({120, -10, -150}, {80, 30, 40}, "#8ba2a0");
  // ragwort clumps: two instanced meshes only
  Geo stemGeo = geometry(), headGeo = geometry();
  auto addPart = [](Geo acc, Geo part, const mat4& m) { auto c = std::make_shared<Geometry>(*part); c->apply(m); acc->add(*c); };
  Geo stemPart = cylinderGeo(0.010, 0.016, 1.0, 6);
  Geo leafPart = sphereGeo(1.0, 6, 4);
  Geo bloomPart = sphereGeo(0.062, 8, 6);
  Geo petalPart = sphereGeo(0.040, 7, 5);
  rng r(7);
  for (int k = 0; k < 6; k++) {
    double a = k * 1.047 + 0.3, rr = 0.05 + 0.15 * r();
    double fx = std::cos(a) * rr, fz = std::sin(a) * rr, hh = 0.44 + 0.20 * r();
    addPart(stemGeo, stemPart, mat4::compose({fx, hh * 0.5, fz}, euler(0.06 * (r() - 0.5), 0, 0.12 * (r() - 0.5)), {1, hh, 1}));
    addPart(stemGeo, leafPart, mat4::compose({fx - 0.06, hh * 0.38, fz + 0.01}, euler(0, 0.5 * k, 0.5), {0.085, 0.018, 0.038}));
    double hy = hh + 0.035;
    addPart(headGeo, bloomPart, mat4::compose({fx, hy, fz}, euler(0, 0.4 * k, 0), {1, 0.72, 1}));
    for (int p = 0; p < 4; p++) {
      double pa = p * 1.5708 + 0.4 * k;
      addPart(headGeo, petalPart, mat4::compose({fx + 0.062 * std::cos(pa), hy - 0.018, fz + 0.062 * std::sin(pa)}, euler(0, 0, 0), {1, 0.75, 1}));
    }
  }
  std::vector<Put> puts; rng rp(19);
  int count = (int)(170 * density);
  for (int i = 0; i < count; i++) {
    double x = -17 + 34 * rp(), z = 2.2 - 28.0 * rp();
    if (std::fabs(x) > 13 || z < -23) continue;
    puts.push_back({vec3{x, 0.0, z}, 0.78 + 0.62 * rp(), rp() * 6.283});
  }
  Mat green = surf("#4f7a2a", {.rough = 0.95});
  Mat gold = surf("#f7c31c", {.rough = 0.75, .emit = 0.10});
  set->add(many(stemGeo, green, puts, true));
  set->add(many(headGeo, gold, puts, true));
  w->add(bake(set));
  w->add(tree({-24, 0, -17}, {.h = 7.0, .seed = 3, .detail = 0.8}));
  w->add(tree({22, 0, -20}, {.h = 6.2, .seed = 5, .detail = 0.8}));
  w->add(tree({-20, 0, -40}, {.h = 6.0, .seed = 8, .detail = 0.45}));
  w->add(tree({25, 0, -44}, {.h = 6.8, .seed = 9, .detail = 0.45}));
  w->add(tree({4, 0, -48}, {.h = 5.6, .seed = 12, .detail = 0.4}));
  if (mode != "day") {
    vec3 sd = normalize(mode == "golden" ? vec3{0.55, 0.30, -0.55} : vec3{0.5, 0.14, -0.6});
    Mat sunM = surf(mode == "golden" ? "#fff3d0" : "#ffd8a2", {.rough = 1.0, .emit = 4.0, .unlit = true, .fog = false});
    auto s = mesh(sphereGeo(mode == "golden" ? 5.2 : 6.4, 24, 14), sunM, sd * 135.0); w->add(s);
  }
  w->nearShadow = {{0, 0.5, -0.6}, 12};
  w->farShadow = {{0, 0, -18}, 80, 260};
  return w;
}

// ================================================================ cow
N cowNode(bool sick) {
  auto g = group();
  Mat hide = surf("#f2efe6", {.rough = 0.95});
  Mat spot = surf("#2c2a2a", {.rough = 0.95});
  Mat pink = surf("#e79a9a", {.rough = 0.9});
  Mat horn = surf("#d8c8a2", {.rough = 0.9});
  Mat dark = surf("#221e1e", {.rough = 0.8});
  g->add(box({1.35, 0.76, 0.72}, {0, 0.42, 0}, hide, {.r = 0.26}));
  auto patch = [&](vec3 p, vec3 s) { auto n = mesh(sphereGeo(1, 12, 8), spot, p); n->scl = s; g->add(n); };
  patch({0.34, 0.58, 0.31}, {0.30, 0.22, 0.16}); patch({-0.30, 0.36, 0.34}, {0.26, 0.20, 0.12});
  patch({0.05, 0.80, 0.06}, {0.34, 0.10, 0.26}); patch({0.50, 0.36, -0.28}, {0.26, 0.20, 0.14});
  // folded legs
  for (double x : {-0.34, 0.36}) g->add(box({0.56, 0.20, 0.24}, {x, 0.10, 0.28}, hide, {.r = 0.08}));
  g->add(box({0.24, 0.14, 0.30}, {-0.40, 0.07, 0.40}, dark, {.r = 0.05}));
  g->add(box({0.24, 0.14, 0.30}, {0.38, 0.07, 0.40}, dark, {.r = 0.05}));
  // head (turned toward camera, a little left)
  vec3 hc{-0.52, 0.78, 0.36};
  g->add(box({0.46, 0.44, 0.44}, hc, hide, {.r = 0.14}));
  patch({hc.x + 0.02, hc.y + 0.20, hc.z + 0.05}, {0.16, 0.09, 0.16});
  g->add(box({0.30, 0.24, 0.18}, {hc.x, hc.y - 0.16, hc.z + 0.27}, pink, {.r = 0.08}));
  for (double dx : {-0.07, 0.07}) g->add(mesh(sphereGeo(0.028, 8, 6), dark, {hc.x + dx, hc.y - 0.14, hc.z + 0.365}));
  // ears, horns
  for (double sgn : {-1.0, 1.0}) {
    auto ear = mesh(sphereGeo(1, 8, 6), hide, {hc.x + sgn * 0.28, hc.y + 0.12, hc.z - 0.02}, euler(0, 0, sgn * 0.35)); ear->scl = {0.13, 0.06, 0.06}; g->add(ear);
    auto hn = mesh(coneGeo(0.045, 0.20, 10), horn, {hc.x + sgn * 0.18, hc.y + 0.32, hc.z - 0.02}, euler(0, 0, -sgn * 0.45)); g->add(hn);
  }
  // eyes
  for (double sgn : {-1.0, 1.0}) {
    vec3 ep{hc.x + sgn * 0.12, hc.y + 0.05, hc.z + 0.225};
    if (sick) {
      g->add(mesh(torusGeo(0.055, 0.014, 6, 18), dark, ep));
      g->add(mesh(torusGeo(0.028, 0.012, 6, 14), dark, ep + vec3{0, 0, 0.006}));
    } else {
      g->add(mesh(sphereGeo(0.042, 10, 7), dark, ep));
    }
  }
  // udder and teats
  { auto u = mesh(sphereGeo(1, 12, 8), pink, {0.12, 0.18, 0.34}); u->scl = {0.22, 0.16, 0.18}; g->add(u); }
  for (double dx : {-0.06, 0.06}) g->add(mesh(cylinderGeo(0.022, 0.018, 0.09, 8), pink, {0.12 + dx, 0.06, 0.38}));
  // tail on the ground
  g->add(bar({0.62, 0.28, -0.1}, {0.95, 0.08, 0.1}, 0.055, hide, true));
  { auto tuft = mesh(sphereGeo(1, 8, 6), dark, {0.98, 0.07, 0.12}); tuft->scl = {0.10, 0.07, 0.07}; g->add(tuft); }
  return g;
}

// ================================================================ yard
std::shared_ptr<World> yard() {
  auto w = std::make_shared<World>("country");
  w->sun({0.5, 0.75, 0.55});
  breathe(*w, {.place = "field", .time = "day"});
  Look& L = w->look; L.vig = 0.12;
  Mat grass = surf("#77953a", {.pattern = Pat::Grass});
  Mat earth = surf("#b28a55", {.pattern = Pat::Dirt, .w = 1.4, .h = 1.4});
  Mat wood = surf("#8a6844", {.pattern = Pat::Planks, .w = 0.5, .h = 0.12});
  Mat darkWood = surf("#5c3f28", {.pattern = Pat::Planks, .w = 0.8, .h = 0.14});
  Mat white = surf("#efe8d8", {.rough = 0.95});
  Mat steel = surf("#b9c2ca", {.rough = 0.42, .metal = 0.45, .env = 0.12});
  N set = group();
  set->add(box({700, 0.4, 700}, {0, -0.2, 0}, grass));
  set->add(box({6.2, 0.4, 6.6}, {-0.25, -0.196, 0.3}, earth));
  // farmhouse on the left
  set->add(box({4.6, 3.3, 6.0}, {-4.6, 1.65, -3.2}, white, {.r = 0.02}));
  { auto r = box({2.9, 0.20, 6.4}, {-6.35, 3.98, -3.2}, surf("#963c2c", {.rough = 0.95})); r->rot = euler(0, 0, 0.55); set->add(r); }
  { auto r = box({2.9, 0.20, 6.4}, {-2.85, 3.98, -3.2}, surf("#963c2c", {.rough = 0.95})); r->rot = euler(0, 0, -0.55); set->add(r); }
  set->add(box({0.55, 1.4, 0.55}, {-5.6, 4.85, -3.8}, surf("#9a8a7a", {.rough = 0.95})));
  set->add(box({0.95, 1.9, 0.08}, {-3.6, 0.95, -0.17}, surf("#6a4630", {.rough = 0.9})));
  set->add(box({1.05, 0.95, 0.08}, {-5.2, 1.95, -0.17}, surf("#3a4a5c", {.rough = 0.4})));
  set->add(box({1.2, 0.08, 0.12}, {-5.2, 1.45, -0.14}, white));
  set->add(box({0.08, 1.02, 0.12}, {-5.2, 1.95, -0.14}, white));
  // clothesline: two posts, crossbars and rope
  for (double x : {-1.85, 2.0}) {
    set->add(box({0.11, 2.25, 0.11}, {x, 1.125, -1.0}, darkWood));
    set->add(box({0.70, 0.08, 0.10}, {x, 2.17, -1.0}, darkWood));
  }
  Mat rope = surf("#d8ccb2", {.rough = 1.0});
  set->add(bar({-1.85, 2.18, -0.80}, {2.0, 2.18, -0.80}, 0.022, rope, true));
  set->add(bar({-1.85, 2.18, -1.20}, {2.0, 2.18, -1.20}, 0.022, rope, true));
  // a sheet hanging on the back line (static cloth)
  { auto s = box({0.95, 0.95, 0.035}, {1.28, 1.66, -1.20}, surf("#f2ead8", {.pattern = Pat::Paint, .rough = 1.0})); s->rot = euler(0, 0.04, 0.02); set->add(s); }
  { auto s = box({0.52, 0.62, 0.035}, {-1.05, 1.82, -1.20}, surf("#c8543c", {.rough = 1.0})); s->rot = euler(0, -0.04, -0.02); set->add(s); }
  for (double x : {-1.85, -1.42, -1.30, -0.88, 0.82, 1.28, 1.74, 2.0}) set->add(box({0.035, 0.13, 0.045}, {x, 2.15, -0.80}, wood));
  for (double x : {-1.85, -1.05, -0.58, 0.82, 1.28, 1.74, 2.0}) set->add(box({0.035, 0.13, 0.045}, {x, 2.15, -1.20}, wood));
  // washing tub, washboard, basket
  set->add(mesh(cylinderGeo(0.46, 0.40, 0.34, 22), steel, {-1.6, 0.17, 0.7}));
  set->add(mesh(cylinderGeo(0.41, 0.41, 0.03, 22), surf("#6fa8c8", {.rough = 0.25, .env = 0.2}), {-1.6, 0.33, 0.7}));
  { auto wb = box({0.42, 0.64, 0.045}, {-1.02, 0.42, -0.05}, wood); wb->rot = euler(-0.28, 0.15, 0.05); set->add(wb); }
  for (int i = 0; i < 7; i++) { auto wb = box({0.36, 0.025, 0.02}, {-1.02, 0.18 + i * 0.075, -0.005 + i * 0.0}, surf("#b09468", {.rough = 1.0})); wb->rot = euler(-0.28, 0.15, 0.05); set->add(wb); }
  set->add(mesh(cylinderGeo(0.34, 0.27, 0.28, 18), surf("#c49a5a", {.pattern = Pat::Grass, .w = 0.4, .h = 0.4, .rough = 1.0}), {0.95, 0.14, -0.05}));
  { auto c = mesh(sphereGeo(1, 10, 7), surf("#efe8d8", {.rough = 1.0}), {0.95, 0.30, -0.05}); c->scl = {0.30, 0.11, 0.27}; set->add(c); }
  // bucket by the house door
  set->add(mesh(cylinderGeo(0.17, 0.14, 0.30, 16), steel, {-2.95, 0.15, 0.15}));
  // background fence and hills
  for (int i = -12; i <= 12; i++) { double x = i * 2.2; if (std::fabs(x) < 2.5) continue; set->add(box({0.12, 1.0, 0.12}, {x - 4.5, 0.5, -7.5}, wood)); }
  for (double x0 : {-28.0, 2.2}) { set->add(box({13.0, 0.09, 0.07}, {x0 + 6.5, 0.36, -7.5}, wood)); set->add(box({13.0, 0.09, 0.07}, {x0 + 6.5, 0.76, -7.5}, wood)); }
  auto hill = [&](vec3 p, vec3 s, const std::string& col) { auto h = mesh(sphereGeo(1, 24, 12), surf(col, {.rough = 1.0}), p); h->scl = s; set->add(h); };
  hill({-52, -9, -100}, {66, 28, 34}, "#6f9046");
  hill({44, -9, -110}, {72, 26, 38}, "#789650");
  hill({0, -12, -150}, {105, 40, 46}, "#86a07c");
  // some ragwort in the distance and at the edges
  for (int i = 0; i < 22; i++) {
    rng rr(i + 3);
    double x = (i % 2 ? -1 : 1) * (4.2 + 9 * rr()), z = -3.2 - 13 * rr();
    if (i < 8) { set->add(flowerNode({x, 0, z}, 1.3 + rr() * 0.5)); }
  }
  w->add(bake(set));
  w->add(tree({-22, 0, -14}, {.h = 7.0, .seed = 4, .detail = 0.8}));
  w->add(tree({21, 0, -16}, {.h = 6.4, .seed = 6, .detail = 0.8}));
  w->add(tree({-18, 0, -34}, {.h = 6.2, .seed = 10, .detail = 0.45}));
  w->add(tree({24, 0, -38}, {.h = 6.8, .seed = 11, .detail = 0.45}));
  w->nearShadow = {{0, 0.5, -0.9}, 12};
  w->farShadow = {{0, 0, -10}, 70, 240};
  return w;
}

// ================================================================ dairy
std::shared_ptr<World> dairy() {
  auto w = std::make_shared<World>("office");
  Look& L = w->look; L.expo = 1.02; L.bloom = 0.5; L.vig = 0.16; L.face.cast = "#fff0dc";
  w->sun({0.35, 0.75, -0.55});
  breathe(*w, {.place = "room"});
  Mat floor = surf("#a98a56", {.pattern = Pat::Dirt, .w = 1.2, .h = 1.2});
  Mat planks = surf("#8a5f3a", {.pattern = Pat::Planks, .w = 1.2, .h = 0.22});
  Mat beams = surf("#5c3f28", {.rough = 0.9});
  Mat straw = surf("#d4b45a", {.pattern = Pat::Grass, .w = 0.5, .h = 0.4, .rough = 1.0});
  N set = group();
  set->add(slab({-4.2, -0.12, -3.4}, {4.4, 0.0, 6.0}, floor));
  set->add(slab({-4.2, 3.2, -3.4}, {4.4, 3.4, 6.0}, beams));
  // back wall with a big doorway x 0.55..2.25, y 0.0..2.6
  set->add(wall(-4.2, 4.4, 0.0, 3.2, -3.4, {{0.55, 0.0, 2.25, 2.6}}, 0.24, planks));
  set->add(slab({-4.3, 0, -3.42}, {-4.14, 3.2, 5.0}, planks));
  set->add(slab({4.34, 0, -3.42}, {4.5, 3.2, 5.0}, planks));
  // door frame
  for (double x : {0.49, 2.31}) set->add(box({0.16, 2.74, 0.32}, {x, 1.37, -3.38}, beams));
  set->add(box({2.0, 0.16, 0.32}, {1.4, 2.66, -3.38}, beams));
  // painted outdoors in the doorway
  Tex outView = tex(256, 320, [](Canvas& c) {
    auto g = c.createLinearGradient(0, 0, 0, 320); g.addColorStop(0, "#5a96e2"); g.addColorStop(0.62, "#b0d8f2"); g.addColorStop(1, "#8fb254"); c.fillStyle(Paint(g)); c.fillRect(0, 0, 256, 320);
    c.fillStyle("#6f9a4a"); c.beginPath(); c.ellipse(60, 330, 160, 110, 0, 0, 2 * PI); c.fill();
    c.fillStyle("#84ac58"); c.beginPath(); c.ellipse(220, 340, 150, 100, 0, 0, 2 * PI); c.fill();
    c.fillStyle("#f6c81c"); for (int i = 0; i < 26; i++) { c.beginPath(); c.arc(18 + (i * 53) % 230, 248 + (i * 29) % 62, 7, 0, 2 * PI); c.fill(); }
    c.fillStyle("#fff4bc"); c.beginPath(); c.arc(206, 44, 22, 0, 2 * PI); c.fill();
  });
  set->add(plane(1.72, 2.6, surf("#ffffff", {.map = outView, .unlit = true}), {1.4, 1.3, -3.54}));
  // straw bed for the cow
  set->add(box({2.3, 0.14, 1.7}, {-1.05, 0.05, -1.9}, straw, {.r = 0.05}));
  // wooden pallet with the milk churns
  set->add(box({1.9, 0.10, 1.05}, {1.45, 0.07, -2.15}, beams));
  for (int i = 0; i < 5; i++) {
    auto c = churnNode(0.74); c->pos = {0.70 + i * 0.38, 0.12, -2.2 - (i % 2) * 0.12}; c->rot = euler(0, i * 0.7, 0); set->add(c);
  }
  // hay bales at right foreground
  for (int i = 0; i < 3; i++) {
    auto b = box({0.95, 0.62, 0.72}, {2.05, 0.31 + (i == 2 ? 0.62 : 0), 0.4 + (i % 2) * 0.1 - (i == 2 ? 0.25 : 0)}, straw, {.r = 0.04});
    b->rot = euler(0, 0.12 * i, 0); set->add(b);
  }
  // hanging lantern
  set->add(bar({0, 2.6, -0.9}, {0, 3.25, -0.9}, 0.025, beams, true));
  set->add(mesh(coneGeo(0.22, 0.14, 16), surf("#2d2d34", {.rough = 0.5, .metal = 0.3}), {0, 2.56, -0.9}));
  set->add(mesh(sphereGeo(0.12, 12, 8), surf("#ffd27a", {.rough = 0.8, .emit = 2.2}), {0, 2.42, -0.9}));
  // pitchfork leaning by the wall
  set->add(bar({3.0, 0.03, -3.05}, {2.86, 1.75, -3.12}, 0.035, beams, true));
  for (double dx : {-0.10, 0.0, 0.10}) set->add(bar({2.86 + dx, 1.75, -3.12}, {2.83 + dx * 1.4, 2.05, -3.12}, 0.026, surf("#9aa2aa", {.rough = 0.4, .metal = 0.4}), true));
  w->add(bake(set));
  // the cow (static in the set)
  auto cow = cowNode(true); cow->pos = {-1.05, 0.1, -1.95}; cow->rot = euler(0, 0.30, 0); w->add(cow);
  // a wilted ragwort by her muzzle and one in a pail
  w->add(flowerNode({-1.25, 0.1, -1.35}, 0.8));
  w->lamps = {{{0, 2.2, -0.7}, hex("#ffc47a"), 1.8, 8}, {{1.4, 1.5, -2.6}, hex("#fff0d0"), 1.2, 6}};
  w->nearShadow = {{-0.3, 0.5, -1.2}, 12};
  return w;
}

// ================================================================ office
std::shared_ptr<World> office(bool emptyShelf) {
  auto w = std::make_shared<World>("office");
  Look& L = w->look; L.expo = 1.03; L.bloom = 0.42; L.vig = 0.16; L.face.cast = "#fff0dc";
  w->sun({0.35, 0.75, -0.55});
  breathe(*w, {.place = "room"});
  Mat floor = surf("#5f7a52", {.rough = 1.0});
  Mat panel = surf("#7a5a3e", {.pattern = Pat::Planks, .w = 1.4, .h = 0.2});
  Mat wallUp = surf("#d8cbaa", {.pattern = Pat::Paint});
  Mat trim = surf("#efe4cc", {.rough = 0.85});
  Mat darkWood = surf("#543a24", {.pattern = Pat::Planks, .w = 0.9, .h = 0.14});
  Mat green = surf("#2f4a3a", {.rough = 0.8});
  Mat paper = surf("#f4efe0", {.rough = 1.0});
  N set = group();
  set->add(slab({-3.8, -0.12, -3.0}, {3.8, 0.0, 6.0}, floor));
  set->add(slab({-3.8, 3.2, -3.0}, {3.8, 3.35, 6.0}, surf("#c9b590")));
  set->add(wall(-3.8, 3.8, 0.0, 3.2, -3.0, {}, 0.22, wallUp));
  set->add(slab({-3.75, 0.0, -2.99}, {3.75, 1.15, -2.96}, panel));
  set->add(slab({-3.75, 1.13, -2.99}, {3.75, 1.21, -2.93}, trim));
  set->add(slab({-3.75, 0.0, -2.99}, {3.75, 0.15, -2.93}, trim));
  set->add(slab({-3.82, 0, -3.0}, {-3.7, 3.2, 4.5}, wallUp));
  set->add(slab({-3.78, 0, -2.96}, {-3.74, 1.15, 4.5}, panel));
  set->add(slab({3.7, 0, -3.0}, {3.82, 3.2, 4.5}, wallUp));
  set->add(slab({3.74, 0, -2.96}, {3.78, 1.15, 4.5}, panel));
  // big wooden sign on the back wall
  Tex signT = tex(640, 140, [](Canvas& c) {
    c.fillStyle("#2f4a3a"); c.fillRect(0, 0, 640, 140);
    c.strokeStyle("#d8b45a"); c.lineWidth(6); c.strokeRect(8, 8, 624, 124);
    c.fillStyle("#f0d27a"); c.textAlign("center"); c.textBaseline("middle"); c.font("Anton-Regular", 66); c.fillText("DEPT. OF AGRICULTURE", 320, 74);
  });
  set->add(box({2.9, 0.62, 0.07}, {-0.3, 2.72, -2.93}, green));
  set->add(decal(signT, 2.74, 0.56, {-0.3, 2.72, -2.88}));
  // window on the right of the back wall (painted view)
  Tex view = tex(256, 256, [](Canvas& c) {
    auto g = c.createLinearGradient(0, 0, 0, 256); g.addColorStop(0, "#4f8fe0"); g.addColorStop(0.65, "#a8d4f4"); g.addColorStop(1, "#e8f2d8"); c.fillStyle(Paint(g)); c.fillRect(0, 0, 256, 256);
    c.fillStyle("#6f9a4a"); c.beginPath(); c.ellipse(70, 250, 180, 86, 0, 0, 2 * PI); c.fill();
    c.fillStyle("#557d38"); c.beginPath(); c.ellipse(210, 258, 140, 70, 0, 0, 2 * PI); c.fill();
    c.fillStyle("#f6c81c"); for (int i = 0; i < 18; i++) c.fillRect(20 + (i * 47) % 220, 196 + (i * 23) % 40, 7, 7);
  });
  set->add(plane(1.5, 1.5, surf("#ffffff", {.map = view, .unlit = true}), {1.9, 2.0, -2.9}));
  for (double x : {1.15, 1.9, 2.65}) set->add(box({0.09, 1.62, 0.10}, {x, 2.0, -2.92}, trim));
  for (double y : {1.19, 2.0, 2.81}) set->add(box({1.62, 0.09, 0.10}, {1.9, y, -2.92}, trim));
  set->add(box({1.86, 0.08, 0.22}, {1.9, 1.14, -2.84}, trim));
  // shelving on the left with bottles (or empty)
  {
    double x0 = -3.3, x1 = -1.55, z = -2.72;
    set->add(box({x1 - x0 + 0.1, 2.5, 0.06}, {(x0 + x1) / 2, 1.55, z - 0.20}, darkWood));
    for (double x : {x0, x1}) set->add(box({0.09, 2.55, 0.42}, {x, 1.55, z}, darkWood));
    for (double y : {0.42, 1.02, 1.62, 2.22, 2.80}) set->add(box({x1 - x0 + 0.12, 0.07, 0.44}, {(x0 + x1) / 2, y, z}, darkWood));
    if (!emptyShelf) {
      for (double y : {1.055, 1.655, 2.255}) {
        for (int i = 0; i < 4; i++) {
          auto b = bottleNode(0.36); b->pos = {x0 + 0.10 + i * 0.24, y, z + 0.02}; b->rot = euler(0, 0.2 * i, 0); set->add(b);
        }
      }
      auto b = bottleNode(0.36); b->pos = {x1 - 0.12, 0.455, z + 0.03}; b->rot = euler(0, -0.3, 0); set->add(b);
    } else {
      // dust outlines where the bottles stood
      for (double y : {1.055, 1.655, 2.255}) for (int i = 0; i < 4; i++) {
        set->add(mesh(cylinderGeo(0.075, 0.075, 0.012, 14), surf("#b8a888", {.rough = 1.0}), {x0 + 0.10 + i * 0.24, y + 0.005, z + 0.02}));
      }
    }
  }
  // desk
  set->add(box({2.35, 0.09, 0.90}, {0, 1.0, -1.35}, darkWood, {.r = 0.02}));
  set->add(box({2.2, 0.88, 0.07}, {0, 0.52, -0.93}, darkWood));
  for (double x : {-1.08, 1.08}) set->add(box({0.10, 0.95, 0.78}, {x, 0.52, -1.33}, darkWood));
  set->add(box({2.42, 0.05, 0.96}, {0, 1.07, -1.35}, surf("#b8874e", {.rough = 0.7})));
  // desk things
  set->add(signPost("RAGWORT CONTROL", 0.62, 0.16, {-0.72, 1.16, -1.12}, 0.05, "#e8d8b0", "#2a2018", 0.46));
  for (int i = 0; i < 4; i++) { auto p = box({0.32, 0.026, 0.24}, {-0.05 + i * 0.012, 1.115 + i * 0.026, -1.32 + (i % 2) * 0.02}, paper); p->rot = euler(0, 0.18 * (i - 1.5), 0); set->add(p); }
  set->add(mesh(cylinderGeo(0.045, 0.05, 0.10, 14), darkWood, {0.42, 1.16, -1.28}));
  set->add(mesh(sphereGeo(0.035, 10, 7), surf("#b63a2e", {.rough = 0.6}), {0.42, 1.22, -1.28}));
  if (!emptyShelf) { auto b = bottleNode(0.40); b->pos = {0.86, 1.10, -1.30}; b->rot = euler(0, -0.25, 0); set->add(b); }
  // clerk chair behind the desk
  set->add(box({0.62, 0.08, 0.58}, {0, 0.62, -2.35}, darkWood, {.r = 0.02}));
  set->add(box({0.62, 0.85, 0.08}, {0, 1.05, -2.63}, darkWood, {.r = 0.03}));
  for (double dx : {-0.26, 0.26}) for (double dz : {-0.23, 0.23}) set->add(box({0.06, 0.60, 0.06}, {dx, 0.30, -2.35 + dz}, darkWood));
  // a potted plant in the right corner for colour
  set->add(mesh(cylinderGeo(0.22, 0.17, 0.36, 16), surf("#a85a3a", {.rough = 0.8}), {2.85, 0.18, -2.45}));
  for (int i = 0; i < 6; i++) { double a = i * 1.05; auto l = mesh(sphereGeo(1, 8, 6), surf("#4f7a2a", {.rough = 0.95}), {2.85 + 0.22 * std::cos(a), 0.62 + 0.12 * (i % 3), -2.45 + 0.22 * std::sin(a)}, euler(0, a, 0.5)); l->scl = {0.26, 0.035, 0.11}; set->add(l); }
  w->add(bake(set));
  w->lamps = {{{-0.4, 2.5, 0.4}, hex("#ffd9a0"), 1.5, 8}, {{1.9, 1.9, -2.5}, hex("#fff0cc"), 1.0, 6}};
  w->nearShadow = {{0, 0.5, -1.0}, 12};
  return w;
}

}  // namespace pants
