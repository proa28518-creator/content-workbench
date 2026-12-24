#include "blast.h"
#include <atomic>
#include <thread>

namespace rk {
namespace {
constexpr int AMONG = 4;  // draw order of the figures. Dust and air use the same, so they are sorted with the people by distance: in front of some, behind others
// ------------------------------------------------------------------ small helpers
/** Value noise with a fixed pattern: the same clouds on every machine. */
double hash(int x, int y, int s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xffffff) / 16777216.0; }
double noise(double x, double y, int s) {
  double fx = std::floor(x), fy = std::floor(y), u = x - fx, v = y - fy; int i = (int)fx, j = (int)fy; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
  return lerp(lerp(hash(i, j, s), hash(i + 1, j, s), u), lerp(hash(i, j + 1, s), hash(i + 1, j + 1, s), u), v);
}
double cloudy(double x, double y, int s) { return 0.52 * noise(x, y, s) + 0.27 * noise(x * 2.1, y * 2.1, s + 1) + 0.14 * noise(x * 4.3, y * 4.3, s + 2) + 0.07 * noise(x * 8.7, y * 8.7, s + 3); }
double cityGround(double, double z) { return std::fabs(z) > 5.5 ? 0.15 : 0; }  // road 0, pavements 0.15: cityStreet()

// ------------------------------------------------------------------ dust clouds
// Each cloud is a little film painted once: SHAPES different billows, STAGES pictures from a tight ball to torn wisps.
constexpr int SHAPES = 4, STAGES = 18, SIDE = 256;
/** One picture. Balls of dust roll round the middle; the light comes from the upper left; no outline: soft, frayed, greyer in the folds. */
void paintCloud(Canvas& c, int shape, double age) {
  struct Ball { double x, y, r, z; }; std::vector<Ball> balls; rng rnd(shape * 71 + 13);
  for (int k = 0; k < 13; k++) {
    double a = rnd() * 2 * PI + age * 1.1 * (k % 2 ? 1 : 0.6), d = 0.50 * std::sqrt(rnd()) * lerp(0.8, 1.08, age);
    balls.push_back({std::cos(a) * d, std::sin(a) * d * 0.82 + 0.02, lerp(0.17, 0.36, rnd()), 0.22 * rnd()});
  }
  const int W = c.w; std::vector<float> high(W * W), tear(W * W); double drift = age * 0.5;
  for (int j = 0; j < W; j++) for (int i = 0; i < W; i++) {
    double x = (i + 0.5) / W * 2 - 1, y = 1 - (j + 0.5) / W * 2; int s = shape * 17;
    double wx = x + 0.20 * (cloudy(x * 2.6 + drift, y * 2.6, s) - 0.5) + 0.05 * (noise(x * 11, y * 11 - drift, s + 5) - 0.5), wy = y + 0.20 * (cloudy(x * 2.6 + 9, y * 2.6 - drift, s + 7) - 0.5) + 0.05 * (noise(x * 11 + 4, y * 11, s + 6) - 0.5);
    double h = 0; for (auto& b : balls) { double d2 = (wx - b.x) * (wx - b.x) + (wy - b.y) * (wy - b.y), r2 = b.r * b.r * 1.5; if (d2 < r2) h = std::max(h, std::sqrt(r2 - d2) + b.z * (1 - d2 / r2)) + 0.05 * std::max(0., 1 - d2 / r2); }
    high[j * W + i] = (float)h; tear[j * W + i] = [&] {  // where it tears: half in lumps, half in strands that curl round the nearest ball, like combed wool
      const Ball* b = &balls[0]; double best = 1e9; for (auto& q : balls) { double d = std::hypot(wx - q.x, wy - q.y) / q.r; if (d < best) best = d, b = &q; }
      double a = std::atan2(wy - b->y, wx - b->x) + 1.6 * best, strands = noise(std::cos(a) * 1.6 + 5, std::sin(a) * 1.6 + best * 6.5, s + 21) * 0.6 + noise(std::cos(a) * 3 + 5, std::sin(a) * 3 + best * 14, s + 22) * 0.4;
      return (float)(0.5 * cloudy(wx * 3.4 + 3 + drift, wy * 3.4, s + 11) + 0.38 * strands + 0.12 * noise(x * 30, y * 30, s + 23)); }();
  }
  // Folds are softened, or the balls look like a bunch of grapes
  auto soften = [&](std::vector<float>& f, int n) { std::vector<float> g(f.size()); for (int pass = 0; pass < 2; pass++) { for (int j = 0; j < W; j++) for (int i = 0; i < W; i++) { float a = 0; for (int k = -n; k <= n; k++) a += f[j * W + std::clamp(i + k, 0, W - 1)]; g[j * W + i] = a / (2 * n + 1); } for (int j = 0; j < W; j++) for (int i = 0; i < W; i++) { float a = 0; for (int k = -n; k <= n; k++) a += g[std::clamp(j + k, 0, W - 1) * W + i]; f[j * W + i] = a / (2 * n + 1); } } };
  std::vector<float> smooth = high; soften(smooth, age < 0.3 ? 5 : 4);
  const Rgba lit("#f3eade"), mid("#e0d6cc"), fold("#b5adad");  //
  for (int j = 0; j < W; j++) for (int i = 0; i < W; i++) {
    auto at = [&](int a, int b) { return (double)smooth[std::clamp(b, 0, W - 1) * W + std::clamp(a, 0, W - 1)]; };
    vec3 n = normalize({(at(i - 2, j) - at(i + 2, j)) * W / 8, (at(i, j + 2) - at(i, j - 2)) * W / 8, 1.25}); double l = dot(n, normalize({-0.45, 0.72, 0.5})), h = smooth[j * W + i], t = tear[j * W + i];
    double x = (i + 0.5) / W * 2 - 1, y = 1 - (j + 0.5) / W * 2, frame = 1 - smoothstep(0.80, 0.99, std::sqrt(x * x + y * y));
    double gone = lerp(0.0, 0.62, age * age), a = smoothstep(gone + 0.06, gone + 0.25, h * (0.30 + 1.35 * t)) * frame;
    l += 0.42 * (t - 0.5); Rgba k = l < 0.5 ? mixHex(fold, mid, smoothstep(-0.25, 0.5, l)) : mixHex(mid, lit, smoothstep(0.5, 0.95, l));
    uint8_t* p = &c.px[(j * W + i) * 4]; p[0] = (uint8_t)(255 * k.r * a); p[1] = (uint8_t)(255 * k.g * a); p[2] = (uint8_t)(255 * k.b * a); p[3] = (uint8_t)(255 * a);
  }
}
/** The little films, painted once per program run, on all processor cores. */
const std::vector<Tex>& cloudFilm() {
  static const std::vector<Tex> film = [] {
    std::vector<Tex> f(SHAPES * STAGES); std::vector<std::thread> crew; std::atomic<int> next{0};
    for (unsigned w = 0; w < std::max(2u, std::thread::hardware_concurrency()); w++) crew.emplace_back([&] { for (int k; (k = next++) < (int)f.size();) { f[k] = std::make_shared<Texture>(SIDE, SIDE); paintCloud(f[k]->c, k / STAGES, (k % STAGES) / (STAGES - 1.0)); } });
    for (auto& w : crew) w.join(); return f;
  }();
  return film;
}
/** One cloud in the world: a picture that always faces the lens. */
struct Cloud {
  N node; Mat mat;
  Cloud() { mat = uniqueMat("#ffffff", {.pattern = Pat::None, .side = Side::Double, .map = cloudFilm()[0], .opacity = 0, .blend = Blend::Card, .depthWrite = false, .unlit = true, .fog = false}); static const Geo g = planeGeo(1, 1); node = mesh(g, mat); node->cast = node->receive = false; node->dynamic = true; node->order = AMONG; }
  void show(const World& w, vec3 at, double size, double opacity, double age, int shape, double turn, double squash = 1) {
    double d = length(at - w.cam.pos); opacity *= smoothstep(0.35, 1.6, d - size * 0.3); node->visible = opacity > 0.004 && size > 0.01; if (!node->visible) return;  // thins out in front of the lens instead of filling it
    vec3 right = w.cam.rot * vec3{1, 0, 0}; double lightFrom = dot(right, w.sunDir) > 0 ? -1 : 1;  // the painted light comes from the left: mirror the picture when the sun is on the right
    mat->s.map = cloudFilm()[shape * STAGES + (int)(clamp(age) * (STAGES - 1) + 0.5)]; mat->s.opacity = opacity; node->pos = at; node->rot = w.cam.rot * quat::axis({0, 0, 1}, turn); node->scl = {size * lightFrom, size * squash, 1};
  }
};
/** Long soft brush marks, thin at the front end: dust that shoots flat out from under a tyre. */
Tex jetPaint() {
  return tex(512, 128, [](Canvas& c) {
    for (int j = 0; j < c.h; j++) for (int i = 0; i < c.w; i++) {
      double u = (i + 0.5) / c.w, v = (j + 0.5) / c.h * 2 - 1, wide = lerp(0.95, 0.22, std::pow(u, 1.4)), lines = 0.55 * noise(u * 3, v * 7 / wide + 20, 3) + 0.45 * noise(u * 5, v * 19 / wide + 50, 4), a = (1 - smoothstep(0.35, 1, std::fabs(v) / wide)) * smoothstep(0, 0.45, u) * (1 - smoothstep(0.93, 1, u)) * (0.35 + 0.9 * lines);
      a = clamp(a); Rgba k = mixHex("#b5b1b5", "#e9e2dc", clamp(0.3 + lines * 0.8 - v * 0.25)); uint8_t* p = &c.px[(j * c.w + i) * 4]; p[0] = (uint8_t)(255 * k.r * a); p[1] = (uint8_t)(255 * k.g * a); p[2] = (uint8_t)(255 * k.b * a); p[3] = (uint8_t)(255 * a);
    }
  });
}
}  // namespace

// ================================================================== shockwave
struct Shockwave::Impl {
  static constexpr int PARTS = 30, SLIM = 40;       // 30 arcs, each fades on its own when it comes close to the lens. SLIM: the same arc with ever thinner bands, for a ring that grows without getting fatter
  static constexpr double FAT = 1.6, THINNER = 0.89;  // band width / radius of the first one, and from each to the next
  std::vector<Geo> ringGeo, frontGeo;
  static int slim(double ratio) { return (int)clamp(std::lround(std::log(ratio / FAT) / std::log(THINNER)), 0, SLIM - 1); }
  struct Arc { N ring, front; Mat ringMat, frontMat; }; std::vector<Arc> arcs; std::vector<Cloud> skirt; double k;
};
Shockwave::Shockwave(ShockOpt q) : node(group()), o(q), I(std::make_shared<Impl>()) {
  node->dynamic = true; I->k = o.speed / o.size;
  // across the ring: v = 0 inside .. 1 outside. A crisp bright line at the leading edge, a soft tail and two thin echoes behind it
  Tex ringTex = tex(8, 256, [](Canvas& c) { c.clear(); for (int j = 0; j < 256; j++) { double v = 1 - (j + 0.5) / 256, a = 0.16 * std::pow(clamp(v / 0.86), 4) * (v < 0.9) + smoothstep(0.82, 0.85, v) * (1 - smoothstep(0.95, 0.98, v)); for (double e : {0.66, 0.42}) a = std::max(a, 0.75 * e * (1 - smoothstep(0.010, 0.022, std::fabs(v - e)))); c.fillStyle(rgba("#ffffff", clamp(a))); c.fillRect(0, j, 8, 1); } });
  // up the front: v = 0 ground .. 1 lip. Clear in the middle, bright at the lip
  Tex frontTex = tex(8, 256, [](Canvas& c) { c.clear(); for (int j = 0; j < 256; j++) { double v = 1 - (j + 0.5) / 256, a = 0.10 * std::exp(-v * 6) + 0.10 * std::pow(v, 4) + 0.95 * smoothstep(0.925, 0.945, v) * (1 - smoothstep(0.98, 0.998, v)); c.fillStyle(rgba("#ffffff", clamp(a))); c.fillRect(0, j, 8, 1); } });
  for (int k = 0; k < Impl::SLIM; k++) {  // one arc of a circle with radius 1; show() scales it to the real radius
    double q = Impl::FAT * std::pow(Impl::THINNER, k), W = 2 * PI / Impl::PARTS; auto on = [=](double u, double r, double y) { double a = (u - 0.5) * W; return vec3{std::sin(a) * r, y, std::cos(a) * r}; };
    I->ringGeo.push_back(gridGeo(8, 1, [=](double u, double v) { return on(u, std::max(0.02, 1 - q * (1 - v)), 0); })); I->frontGeo.push_back(gridGeo(8, 14, [=](double u, double v) { double a = v * 1.9; return on(u, std::max(0.02, 1 + q * (0.55 * (1 - std::cos(a)) - 0.34)), 0.95 * std::sin(a * 0.86)); }));
  }
  for (int k = 0; k < Impl::PARTS; k++) {
    Impl::Arc a; auto air = [&](Tex t) { auto m = uniqueMat(o.col, {.pattern = Pat::None, .side = Side::Double, .map = t, .opacity = 0, .blend = Blend::Alpha, .depthWrite = false, .unlit = true, .fog = false}); m->col = m->col * 2.4; return m; };
    a.ring = mesh(I->ringGeo[0], a.ringMat = air(ringTex)); a.front = mesh(I->frontGeo[0], a.frontMat = air(frontTex)); for (auto& n : {a.ring, a.front}) { n->cast = n->receive = false; n->dynamic = true; n->order = AMONG; node->add(n); } I->arcs.push_back(a);
  }
  for (int k = 0; k < 40; k++) { I->skirt.emplace_back(); node->add(I->skirt.back().node); }
}
double Shockwave::radius(double t) const { double u = t - o.start; return u <= 0 ? 0 : o.size * (1 - std::exp(-I->k * u)); }
double Shockwave::reaches(vec3 p) const { double r = std::hypot(p.x - o.at.x, p.z - o.at.z); return r >= o.size * 0.985 ? 1e9 : o.start - std::log(1 - r / o.size) / I->k; }
vec3 Shockwave::away(vec3 p) const { vec3 d = p - o.at; d.y = 0; return length(d) < 1e-6 ? vec3{0, 0, 1} : normalize(d); }
double Shockwave::force(vec3 p) const { double r = std::hypot(p.x - o.at.x, p.z - o.at.z); return 1 / (1 + std::pow(r / (0.55 * o.size), 2)); }
void Shockwave::show(double t, const World& w) {
  double R = radius(t), far = R / o.size, alive = R <= 0 ? 0 : o.strength * (1 - smoothstep(0.62, 0.97, far)); node->visible = alive > 0.003; if (!node->visible) return;
  double h = o.height * smoothstep(0, 0.16, far) * (1 - 0.45 * far), band = lerp(0.35, 1.5, std::sqrt(far));
  for (int k = 0; k < Impl::PARTS; k++) {
    auto& a = I->arcs[k]; double mid = 2 * PI * (k + 0.5) / Impl::PARTS; vec3 m = o.at + vec3{std::sin(mid), 0, std::cos(mid)} * R; double d = std::hypot(m.x - w.cam.pos.x, m.z - w.cam.pos.z), open = smoothstep(1.2, 4.5, d);
    a.ringMat->s.opacity = std::min(1.0, alive * lerp(0.6, 1, open)); a.frontMat->s.opacity = alive * 0.9 * open; a.front->visible = open > 0.01;
    double y = 0; for (double e : {-0.5, 0., 0.5}) { double th = mid + e * 2 * PI / Impl::PARTS; y = std::max(y, cityGround(o.at.x + std::sin(th) * R, o.at.z + std::cos(th) * R)); }  // up the kerb with it
    a.ring->geo = I->ringGeo[Impl::slim(band / R)]; a.front->geo = I->frontGeo[Impl::slim(h / R)]; a.ring->rot = a.front->rot = quat::axis({0, 1, 0}, mid); a.ring->pos = o.at + vec3{0, y + 0.035, 0}; a.front->pos = o.at + vec3{0, y, 0}; a.ring->scl = {R, 1, R}; a.front->scl = {R, h, R};
  }
  rng r(5); for (size_t k = 0; k < I->skirt.size(); k++) {  // a low skirt of dust swept along by the front
    double th = 2 * PI * (k + r() * 0.8) / I->skirt.size(), lag = 0.25 + 0.5 * r(), z = lerp(0.5, 2.2, std::sqrt(far)) * lerp(0.6, 1.3, r()); vec3 p = o.at + vec3{std::sin(th), 0, std::cos(th)} * std::max(0., R - lag); I->skirt[k].show(w, {p.x, cityGround(p.x, p.z) + z * 0.15, p.z}, z, 0.6 * alive, 0.45 + 0.5 * far, (int)(k % SHAPES), 0.5 * (r() - 0.5), 0.45);
  }
}

// ================================================================== dust trail
struct DustTrail::Impl {
  struct Puff { double born, life, size, turn, spin, up, out, along; int shape; vec3 at, dir; }; struct Jet { double born; vec3 at, dir; double len, high; };
  std::vector<Puff> puffs; std::vector<Cloud> clouds; std::vector<Jet> jets; std::vector<N> jetNodes; std::vector<Mat> jetMats;
};
DustTrail::DustTrail(DustOpt q) : node(group()), o(q), I(std::make_shared<Impl>()) {
  node->dynamic = true; double way = 0; const int M = 200; vec3 last = o.path(o.from); std::vector<double> run{0}; for (int k = 1; k <= M; k++) { vec3 p = o.path(lerp(o.from, o.to, (double)k / M)); way += length(p - last); run.push_back(way); last = p; }
  auto timeAt = [&](double s) { int k = 1; while (k < M && run[k] < s) k++; double a = run[k - 1], b = run[k]; return lerp(o.from, o.to, (k - 1 + (b > a ? clamp((s - a) / (b - a)) : 0)) / M); };
  rng r(o.seed * 97 + 5); int n = (int)clamp(o.amount * way / 0.30, 4, 140);
  for (int k = 0; k < n; k++) {
    double s = way * (k + r()) / n, t = timeAt(s); vec3 a = o.path(t - 0.01), b = o.path(t + 0.01), d = length(b - a) > 1e-6 ? normalize(b - a) : vec3{1, 0, 0}, side{-d.z, 0, d.x}; double lr = k % 2 ? 1 : -1;
    Impl::Puff p; bool big = k % 5 < 2; p.born = t; p.life = o.life * (big ? lerp(0.85, 1.2, r()) : lerp(0.5, 0.95, r())); p.size = o.size * (big ? lerp(2.4, 3.8, r()) : lerp(1.0, 2.1, r()));  // big slow billows that hug the road, small quick curls between them
    p.turn = (r() - 0.5) * (big ? 0.5 : 1.4); p.spin = lr * lerp(0.2, 0.7, r()); p.up = o.rise * (big ? lerp(0.0, 0.6, r()) : lerp(0.3, 1.9, r())); p.out = lr * lerp(0.1, 1.6, r()); p.along = lerp(1, 7, r()); p.shape = (int)(r() * SHAPES) % SHAPES; p.dir = d; p.at = o.path(t) + side * (lr * o.track / 2) + side * ((r() - 0.5) * 0.3);
    I->puffs.push_back(p); I->clouds.emplace_back(); node->add(I->clouds.back().node);
  }
  static const Tex jet = jetPaint(); Geo g = planeGeo(1, 1); int m = (int)clamp(way / 1.6, 2, 40);
  for (int k = 0; k < m; k++) for (int lr : {-1, 1}) {
    double t = timeAt(way * (k + 0.5) / m); vec3 a = o.path(t - 0.01), b = o.path(t + 0.01), d = normalize(b - a), side{-d.z, 0, d.x}; I->jets.push_back({t, o.path(t) + side * (lr * o.track / 2.0), d, lerp(3.2, 5.2, r()) * o.size, lerp(0.6, 1.1, r()) * o.size});
    auto mat = uniqueMat("#ffffff", {.pattern = Pat::None, .side = Side::Double, .map = jet, .opacity = 0, .blend = Blend::Card, .depthWrite = false, .unlit = true}); auto q = mesh(g, mat); q->cast = q->receive = false; q->dynamic = true; q->order = AMONG; node->add(q); I->jetNodes.push_back(q); I->jetMats.push_back(mat);
  }
}
void DustTrail::show(double t, const World& w) {
  color tint = hex(o.col); color cream = hex("#f4ead9"); tint = {tint.r / cream.r, tint.g / cream.g, tint.b / cream.b};
  double torn = std::max(0., t - o.blown);
  for (size_t k = 0; k < I->puffs.size(); k++) {
    auto& p = I->puffs[k]; double u = t - p.born, age = u / p.life + torn * lerp(0.45, 2.1, (k % 7) / 6.0); N& n = I->clouds[k].node; if (u <= 0 || age >= 1) { n->visible = false; continue; }
    double slow = (1 - std::exp(-3.2 * u)) / 3.2, z = p.size * (0.18 + 0.82 * (1 - std::exp(-4.5 * u))) * (1 + 0.25 * age); vec3 side{-p.dir.z, 0, p.dir.x}, at = p.at + p.dir * (p.along * slow) + side * (p.out * slow * 1.6) + w.wind * (0.6 * u) + side * ((p.out > 0 ? 1.4 : -1.4) * (1 - std::exp(-4 * torn)));
    at.y += z * lerp(0.36, 0.30, age) + p.up * slow * 1.7; I->clouds[k].mat->col = tint; I->clouds[k].show(w, at, z, o.opacity * smoothstep(0, 0.05, u) * (1 - smoothstep(0.55, 1, age)), age, p.shape, p.turn + p.spin * u, 0.88);
  }
  for (size_t k = 0; k < I->jets.size(); k++) {  // low brush marks along the road, gone after a third of a second
    auto& j = I->jets[k]; double u = t - j.born, a = u <= 0 ? 0 : (1 - smoothstep(0.08, 0.42, u)) * o.opacity; I->jetNodes[k]->visible = a > 0.004; if (a <= 0.004) continue;
    vec3 mid = j.at - j.dir * (j.len * 0.5 - 0.2), eye = normalize(w.cam.pos - mid), up = normalize(cross(eye, j.dir)); if (up.y < 0) up = -up; double high = j.high * (1 + 1.6 * u); I->jetMats[k]->s.opacity = a; I->jetMats[k]->col = tint;
    mat4 m; vec3 X = j.dir * j.len, Y = up * high, Z = cross(j.dir, up), P = mid + vec3{0, high * 0.32, 0}; double v[16] = {X.x, X.y, X.z, 0, Y.x, Y.y, Y.z, 0, Z.x, Z.y, Z.z, 0, P.x, P.y, P.z, 1}; std::copy(v, v + 16, m.m); I->jetNodes[k]->local = m;
  }
}

// ================================================================== debris
namespace {
struct Bits { Geo geo; std::vector<Mat> mats; double fall, drag, lift, wild; };  // falls at this speed in the end, how quickly the air stops it, how much the blast lifts it, how fast it tumbles
Geo sheet(double w, double h, double bend, double twist) { return gridGeo(8, 8, [=](double u, double v) { double x = (u - 0.5) * w, y = (v - 0.5) * h; return vec3{x, bend * (std::cos((v - 0.5) * 2.2) - 0.75) * h + twist * x * y / w, -y}; }); }
Tex paperPaint(int kind) {
  return tex(192, 256, [=](Canvas& c) {
    c.fillStyle(kind == 2 ? "#e9d9a8" : "#f1efe9"); c.fillRect(0, 0, 192, 256); rng r(kind * 9 + 2); c.fillStyle(kind == 1 ? "#2b3350" : "#4b4a56");
    if (kind == 1) { c.fillRect(16, 16, 160, 26); c.fillStyle("#9aa3b8"); c.fillRect(16, 56, 74, 84); c.fillStyle("#5c5b66"); for (int k = 0; k < 6; k++) c.fillRect(102, 58 + k * 14, 74 - 20 * r(), 5); for (int k = 0; k < 7; k++) c.fillRect(16, 154 + k * 14, 160 - 40 * r(), 5); }  // a newspaper page
    else { c.fillRect(20, 22, 80, 10); for (int k = 0; k < 13; k++) c.fillRect(20, 50 + k * 14, 152 - (k % 4 == 3 ? 80 : 18 * r()), 4); }
  });
}
N cup() {
  N g = group(); auto m = [](const char* c) { return surf(c, {.pattern = Pat::Paint, .local = true}); }; g->add(mesh(cylinderGeo(0.052, 0.038, 0.13, 20), m("#e9e4da"), {0, 0.065, 0})); g->add(mesh(cylinderGeo(0.0505, 0.0445, 0.06, 20, true), m("#8a5a34"), {0, 0.068, 0})); g->kids.back()->scl = {1.03, 1, 1.03};
  g->add(mesh(cylinderGeo(0.050, 0.056, 0.018, 20), m("#3a3440"), {0, 0.139, 0})); g->scl = {1.5, 1.5, 1.5}; return g;
}
/** Hats for heads with radius 1. The brim lies at y = 0, the crown stands on it. */
N hatShape(const std::string& kind, const std::string& col) {
  N g = group(); auto cloth = [](const std::string& c) { return surf(c, {.pattern = Pat::Paint, .side = Side::Double, .local = true}); }; Mat m = cloth(col), band = cloth(toHex(hex(col) * 0.28));
  if (kind == "cap") { g->add(mesh(sphereGeo(1.0, 28, 12, 0, 2 * PI, 0, PI / 2), m)); g->kids.back()->scl = {1, 0.82, 1}; g->add(mesh(gridGeo(14, 6, [](double u, double v) { double a = (u - 0.5) * 2.3, r = 0.98 + 0.72 * v * std::sqrt(std::max(0., std::cos(a * 0.98))); return vec3{std::sin(a) * std::min(r, 1.05 + 0.25 * v), 0.05 - 0.18 * v * v, std::cos(a) * r}; }), band)); g->add(mesh(sphereGeo(0.09, 12, 8), band, {0, 0.83, 0})); }
  else if (kind == "beanie") { g->add(mesh(sphereGeo(1.0, 28, 12, 0, 2 * PI, 0, PI / 2), m)); g->kids.back()->scl = {1, 0.95, 1}; g->add(mesh(torusGeo(0.98, 0.12, 10, 36), band, {0, 0.06, 0}, quat::axis({1, 0, 0}, PI / 2))); g->add(mesh(sphereGeo(0.22, 14, 10), cloth("#f0ebe0"), {0, 1.05, 0})); }
  else { bool straw = kind == "straw"; double brim = straw ? 1.75 : 1.48, top = straw ? 0.66 : 0.92; std::vector<vec2> p = straw ? std::vector<vec2>{{0, top}, {0.80, top}, {0.90, top - 0.06}, {0.94, 0.05}, {1.0, 0}, {brim, -0.05}, {brim, -0.09}, {0.98, -0.05}} : std::vector<vec2>{{0, top - 0.10}, {0.45, top}, {0.74, top - 0.04}, {0.86, top - 0.22}, {0.96, 0.06}, {1.02, 0}, {brim - 0.1, -0.02}, {brim, 0.08}, {brim, 0.03}, {brim - 0.1, -0.08}, {1.0, -0.06}}; std::reverse(p.begin(), p.end()); g->add(mesh(latheGeo(p, 40), m)); g->add(mesh(cylinderGeo(0.925, 0.985, 0.2, 40, true), straw ? cloth("#8a2f34") : band, {0, 0.13, 0})); }
  return g;
}
}  // namespace
struct Debris::Impl {
  struct Item { int kind = 0; vec3 at; quat lie; double hit = 1e9, drag = 2, land = 1e9, spin = 0, sway = 0, phase = 0, size = 1; vec3 v0, vt, axis, end; quat endLie; N node; int slot = 0; std::function<vec3(double)> head; double r = 0; };
  std::vector<Item> items; std::vector<N> pools; Shockwave wave; rng r; explicit Impl(const Shockwave& w, double seed) : wave(w), r(seed * 131 + 3) {}
  static constexpr double WALL = 9.35;  // the house fronts of cityStreet()
  /** Place after u seconds of flight, before it lands: pushed off at v0, the air slows it down to a steady fall vt. */
  static vec3 flight(const Item& q, double u) { double e = (1 - std::exp(-q.drag * u)) / q.drag; vec3 p = q.at + q.vt * u + (q.v0 - q.vt) * e, s{std::sin(q.phase + 5.1 * u), 0, std::cos(q.phase * 1.7 + 4.3 * u)}; p += (s - vec3{std::sin(q.phase), 0, std::cos(q.phase * 1.7)}) * (q.sway * smoothstep(0.1, 0.8, u)); if (std::fabs(q.at.z) < WALL) p.z = clamp(p.z, -WALL, WALL); return p; }
  void settle(Item& q, const std::function<double(double, double)>& ground, double above) {  // when does it touch the ground? Looked up once, so any frame can be drawn on its own
    double u = 0.15; for (; u < 8; u += 0.02) { vec3 p = flight(q, u); if (p.y <= ground(p.x, p.z) + above && q.v0.y + (q.vt.y - q.v0.y) * (1 - std::exp(-q.drag * u)) < 0) break; } q.land = u; q.end = flight(q, u); q.end.y = ground(q.end.x, q.end.z) + above; }
};
Debris::Debris(DebrisOpt q, const Shockwave& wave) : node(group()), o(q), I(std::make_shared<Impl>(wave, q.seed)) {
  node->dynamic = true; if (!o.ground) o.ground = cityGround; auto look = [](Tex t, const char* c = "#ffffff") { return surf(c, {.pattern = Pat::None, .side = Side::Double, .map = t, .local = true}); };
  // pools of equal things, drawn in one go: 0-2 papers, 3-4 leaves, 5-7 parts of the cup
  Geo page = sheet(0.24, 0.32, 0.16, 0.12), curled = sheet(0.24, 0.32, 0.34, -0.2); for (int k = 0; k < 3; k++) I->pools.push_back(mesh(k == 1 ? sheet(0.34, 0.44, 0.2, 0.3) : k ? curled : page, look(paperPaint(k))));
  Shape blade; blade.moveTo(0, -0.075).quadTo(0.055, -0.03, 0.036, 0.03).quadTo(0.02, 0.06, 0, 0.09).quadTo(-0.02, 0.06, -0.036, 0.03).quadTo(-0.055, -0.03, 0, -0.075); Geo leaf = shapeGeo(blade); for (auto& v : leaf->v) v.p[2] = 2.2f * v.p[0] * v.p[0] * 3 + 1.5f * v.p[1] * v.p[1]; leaf->rotateX(-PI / 2).computeNormals();
  for (auto c : {"#6f8f2e", "#b9822a"}) I->pools.push_back(mesh(leaf, surf(c, {.pattern = Pat::None, .side = Side::Double, .local = true})));
  N c = cup(); for (auto& k : c->kids) { Geometry g = *k->geo; g.apply(k->matrix()); g.scale(c->scl.x, c->scl.y, c->scl.z); g.translate(0, -0.11, 0); I->pools.push_back(mesh(std::make_shared<Geometry>(g), k->mat)); }
  for (auto& p : I->pools) { p->dynamic = true; node->add(p); }
  rng& r = I->r; auto scatter = [&](const char* kind, int n) { for (int k = 0, tries = 0; k < n && tries < n * 30; tries++) { double x = o.at.x + (r() * 2 - 1) * o.half.x, z = o.at.z + (r() * 2 - 1) * o.half.y; if (o.keepOff && o.keepOff(x, z)) continue; put(kind, {x, o.ground(x, z), z}); k++; } };
  scatter("paper", o.papers); scatter("leaf", o.leaves); scatter("cup", o.cups);
  if (o.lens) { int left = o.close; for (auto& i : I->items) { if (left <= 0) break; if (i.kind > 4 || i.hit > 1e8) continue; double u = lerp(0.35, 0.95, r()), e = (1 - std::exp(-i.drag * u)) / i.drag, s = left % 2 ? 1 : -1; vec3 to = *o.lens + vec3{s * lerp(0.28, 0.75, r()), lerp(-0.35, 0.65, r()), -0.9}; i.sway = 0; i.v0 = i.vt + (to - i.at - i.vt * u) / e; I->settle(i, o.ground, 0.02); left--; } }
}
Debris& Debris::put(const std::string& kind, vec3 at) {
  rng& r = I->r; Impl::Item q; bool paper = kind == "paper", leaf = kind == "leaf"; q.kind = paper ? (int)(r() * 3) % 3 : leaf ? 3 + (r() < 0.4) : 5; double above = paper ? 0.02 : leaf ? 0.012 : 0.115; q.at = at + vec3{0, above, 0};
  q.lie = euler(0, r() * 2 * PI, 0); q.endLie = kind == "cup" ? euler(0, r() * 6, 0) * quat::axis({0, 0, 1}, PI / 2) : euler(0, r() * 2 * PI, 0); q.size = leaf ? lerp(0.8, 1.5, r()) : 1; q.phase = r() * 6; q.spin = (paper ? 7 : leaf ? 12 : 14) * lerp(0.6, 1.4, r()); q.axis = normalize({r() - 0.5, (r() - 0.5) * 0.6, r() - 0.5});
  q.hit = I->wave.reaches(at) + 0.02 * r(); double f = o.power * I->wave.force(at); vec3 d = I->wave.away(at), s{-d.z, 0, d.x}; q.drag = paper ? 2.1 : leaf ? 1.9 : 0.7; q.sway = paper ? 0.16 : leaf ? 0.12 : 0;
  double push = paper ? 8 : leaf ? 9 : 6.5, lift = paper ? 11 : leaf ? 10 : 6; q.v0 = (d * (push * lerp(0.6, 1.25, r())) + s * ((r() - 0.5) * 6)) * f + vec3{0, lift * lerp(0.55, 1.25, r()) * (0.45 + 0.55 * f), 0}; q.vt = d * 0.5 + vec3{0, (paper ? -1.05 : leaf ? -1.2 : -9) * (kind == "cup" ? 1 : o.fall), 0};
  if (q.hit < 1e8) I->settle(q, o.ground, paper || leaf ? above : 0.075); I->items.push_back(q); return *this;
}
Debris& Debris::hat(vec3 h, const std::string& kind, const std::string& col, double r, double turn) { return hat([h](double) { return h; }, kind, col, r, turn); }
Debris& Debris::hat(std::function<vec3(double)> head, const std::string& kind, const std::string& col, double radius, double turn) {
  rng& r = I->r; Impl::Item q; q.kind = 9; q.head = head; q.r = radius; q.node = hatShape(kind, col); q.node->dynamic = true; node->add(q.node); double t = I->wave.o.start; for (int k = 0; k < 4; k++) t = std::min(1e6, I->wave.reaches(head(t))); q.hit = t < 1e5 ? t : 1e9; vec3 h = head(t < 1e5 ? t : 0);
  q.lie = euler(-0.1, turn, 0.06 * (r() - 0.5)); q.at = h + vec3{0, radius * 0.52, 0}; q.endLie = euler(r() < 0.5 ? PI : 0, r() * 6, 0); q.size = radius; vec3 d = I->wave.away(h), s{-d.z, 0, d.x}; double f = o.power * (0.5 + 0.5 * I->wave.force(h)); q.drag = 1.5; q.v0 = (d * lerp(4, 7, r()) + s * ((r() - 0.5) * 5)) * f + vec3{0, lerp(7, 9.5, r()) * f, 0}; q.vt = d * 0.4 + vec3{0, -3.2, 0}; q.spin = lerp(7, 11, r()); q.axis = normalize({r() - 0.5, 0.8, r() - 0.5}); q.phase = r() * 6; q.sway = 0.05;
  if (q.hit < 1e8) I->settle(q, o.ground, radius * 0.08); I->items.push_back(q); return *this;
}
void Debris::show(double t, const World&) {
  for (auto& p : I->pools) p->inst.clear();
  for (auto& q : I->items) {
    double u = t - q.hit; vec3 p; quat rot;
    if (u <= 0) { p = q.head ? q.head(t) + vec3{0, q.r * 0.52, 0} : q.at; rot = q.lie; }
    else if (u >= q.land) { double s = u - q.land, slide = (1 - std::exp(-5 * s)) / 5; p = q.end + vec3{q.vt.x, 0, q.vt.z} * slide; rot = q.endLie; }
    else { p = Impl::flight(q, u); double left = q.land - u, flat = 1 - smoothstep(0, 0.35, left), turned = q.spin * (u - 0.25 * u * u / (1 + 0.5 * u)); quat fly = quat::axis(q.axis, turned) * quat::axis({0, 1, 0}, 0.7 * turned) * q.lie, e = q.endLie; if (fly.x * e.x + fly.y * e.y + fly.z * e.z + fly.w * e.w < 0) e = {-e.x, -e.y, -e.z, -e.w}; quat m{lerp(fly.x, e.x, flat), lerp(fly.y, e.y, flat), lerp(fly.z, e.z, flat), lerp(fly.w, e.w, flat)}; double l = std::sqrt(m.x * m.x + m.y * m.y + m.z * m.z + m.w * m.w); rot = {m.x / l, m.y / l, m.z / l, m.w / l}; }
    if (q.node) { q.node->pos = p; q.node->rot = rot; q.node->scl = vec3{1, 1, 1} * q.size; continue; }
    mat4 m = mat4::compose(p, rot, vec3{1, 1, 1} * q.size); if (q.kind < 5) I->pools[q.kind]->inst.push_back(m); else for (size_t k = 5; k < I->pools.size(); k++) I->pools[k]->inst.push_back(m);
  }
  for (auto& p : I->pools) { p->visible = !p->inst.empty(); p->instDirty = true; }
}

// ================================================================== speed lines
struct SpeedLines::Impl { static constexpr double TILE = 18; std::vector<N> far, near; std::vector<Mat> farMat, nearMat; };
namespace {
/** Streaks that run on past the right edge come back in on the left, so the picture repeats without a seam. */
void streak(Canvas& c, double x, double y, double len, double w, Rgba col) { for (double off : {0., -(double)c.w}) taper(c, {x + off, y}, {x + off + len / 2, y}, {x + off + len, y}, w * 0.25, w, w * 0.25, col, 10); }
Tex smearedStreet(double seed) {
  return tex(1024, 512, [=](Canvas& c) {
    c.clear(); rng r(seed * 19 + 1); struct Band { double y0, y1; std::vector<const char*> cols; };  // from the roofs down to the kerb, as fast eyes see them
    static const std::vector<Band> bands{{60, 250, {"#a8553d", "#8c4434", "#c98a5a", "#d9c7a2", "#7a4a52", "#3f5f78", "#c9a070"}}, {230, 330, {"#d9c7a2", "#e9dcc0", "#2e4a5a", "#b03a34"}}, {320, 440, {"#17363f", "#c8302e", "#1e8f86", "#e8d9b0", "#20283c", "#d9902e", "#2b3a55"}}, {430, 512, {"#d8c8b6", "#c4b2a6", "#8f8490", "#b9a99c"}}};
    for (auto& b : bands) { c.fillStyle(rgba(b.cols[0], 0.96)); c.fillRect(0, b.y0 + (b.y0 < 100 ? 60 : 0), 1024, b.y1 - b.y0 - (b.y0 < 100 ? 60 : 0)); for (int k = 0; k < 90; k++) streak(c, r() * 1024, lerp(b.y0, b.y1, b.y0 < 100 ? std::sqrt(r()) : r()), lerp(180, 820, r()), lerp(4, 22, r() * r()), rgba(b.cols[(int)(r() * b.cols.size()) % b.cols.size()], lerp(0.6, 1, r()))); }
    for (int k = 0; k < 26; k++) streak(c, r() * 1024, lerp(140, 470, r()), lerp(220, 700, r()), lerp(2, 5, r()), rgba("#fff3d6", 0.8));  // sun on glass and chrome
  }, true);
}
Tex looseStreaks(double seed) {
  return tex(1024, 512, [=](Canvas& c) { c.clear(); rng r(seed * 29 + 4); const char* col[] = {"#fff6e0", "#f4cf5a", "#e8e2f0", "#d8402f", "#7fc3c9", "#fff6e0"}; for (int k = 0; k < 34; k++) streak(c, r() * 1024, lerp(20, 500, r()), lerp(260, 760, r()), lerp(3, 10, r() * r()), rgba(col[(int)(r() * 6) % 6], lerp(0.55, 0.95, r()))); }, true);
}
Tex smearedRoad() {
  return tex(1024, 256, [](Canvas& c) { rng r(8); c.fillStyle("#77717a"); c.fillRect(0, 0, 1024, 256); const char* col[] = {"#8b858c", "#67626e", "#938b8c", "#5d5966"}; for (int k = 0; k < 120; k++) streak(c, r() * 1024, r() * 256, lerp(250, 900, r()), lerp(2, 10, r()), rgba(col[(int)(r() * 4) % 4], 0.7)); for (double y : {92., 100.}) { c.fillStyle("#e3b73c"); c.fillRect(0, y, 1024, 3.5); } }, true);
}
}  // namespace
SpeedLines::SpeedLines(SpeedLinesOpt q) : node(group()), o(q), I(std::make_shared<Impl>()) {
  node->dynamic = true; const double L = o.back + o.front, T = Impl::TILE; auto wall = [&](double z, double y0, double y1, double tile) { auto g = geometry(); vec3 n{0, 0, z > 0 ? -1. : 1.}; double u = (L + 2 * T) / tile; g->vert({-o.back - T, y0, z}, n, {0, 0}); g->vert({o.front + T, y0, z}, n, {u, 0}); g->vert({o.front + T, y1, z}, n, {u, 1}); g->vert({-o.back - T, y1, z}, n, {0, 1}); g->tri(0, 1, 2); g->tri(0, 2, 3); return g; };
  auto add = [&](Geo g, Tex t, std::vector<N>& list, std::vector<Mat>& mats, int order) { auto m = uniqueMat("#ffffff", {.pattern = Pat::None, .side = Side::Double, .map = t, .opacity = 0, .blend = Blend::Card, .depthWrite = false, .unlit = true}); auto n = mesh(g, m); n->cast = n->receive = false; n->order = order; node->add(n); list.push_back(n); mats.push_back(m); };
  Tex loose = looseStreaks(o.seed); for (int s : {-1, 1}) { add(wall(s * o.side, o.low, o.high, T), smearedStreet(o.seed + s), I->far, I->farMat, -3); add(wall(s * (o.side - 0.55), o.low + 0.5, o.high * 0.5, T), loose, I->near, I->nearMat, -2); }
  auto g = geometry(); double u = (L + 2 * T) / T; for (auto& v : std::vector<std::array<double, 4>>{{-o.back - T, -o.side, 0, 0}, {o.front + T, -o.side, u, 0}, {o.front + T, o.side, u, 1}, {-o.back - T, o.side, 0, 1}}) g->vert({v[0], 0.02, v[1]}, {0, 1, 0}, {v[2], v[3]}); g->tri(0, 2, 1); g->tri(0, 3, 2); add(g, smearedRoad(), I->far, I->farMat, -4);
}
void SpeedLines::show(double k, double metres) {
  node->visible = k > 0.004; if (!node->visible) return; const double T = Impl::TILE; auto wrap = [&](double x) { return -(x - std::floor(x / T) * T); };
  for (size_t j = 0; j < I->far.size(); j++) { I->far[j]->pos.x = wrap(metres); I->farMat[j]->s.opacity = clamp(k * 1.05); } for (size_t j = 0; j < I->near.size(); j++) { I->near[j]->pos.x = wrap(metres * 1.35 + j * 7); I->nearMat[j]->s.opacity = clamp(k * k); }
}

// ================================================================== camera
vec3 Kick::operator()(double t) const {
  double u = t - at; if (u <= 0) return {}; double e = std::exp(-fade * u), hit = smoothstep(0, 0.035, u); vec3 d = normalize(push);  // the shove lands within one frame, swings back past the middle, then trembles
  return d * (power * hit * e * std::cos(u * 21)) + vec3{std::sin(u * 47 + 1), std::sin(u * 39 + 2.4), std::sin(u * 31)} * (0.3 * power * hit * e);
}
double Kick::roll(double t) const { double u = t - at; return u <= 0 ? 0 : 0.22 * power * std::exp(-fade * u) * std::sin(u * 26); }
vec3 rumble(double t, double k) { return vec3{0.5 * std::sin(t * 61) + 0.5 * std::sin(t * 97 + 1), 0.7 * std::sin(t * 73 + 2) + 0.5 * std::sin(t * 113), 0.5 * std::sin(t * 53 + 4) + 0.4 * std::sin(t * 89 + 3)} * (0.009 * k); }
}  // namespace rk
