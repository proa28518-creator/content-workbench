#include "scene.h"
#include <cstring>
#include <fstream>
#include <mutex>
#include <set>
#include <sstream>
#include <stdexcept>

namespace rk {
// ------------------------------------------------------------------ materials and textures
Tex tex(int w, int h, const std::function<void(Canvas&)>& draw, bool repeat) { auto t = std::make_shared<Texture>(w, h); t->repeat = repeat; draw(t->c); return t; }
Mat uniqueMat(const std::string& col, const Surf& s) { auto m = std::make_shared<Material>(); m->col = hex(col); m->s = s; if (m->s.joint < 0) m->s.joint = s.pattern == Pat::Paving ? 0.016 : 0.009; return m; }
Mat surf(const std::string& col, const Surf& s) {
  static std::map<std::string, Mat> cache; static std::mutex mu; std::lock_guard<std::mutex> lk(mu); char b[600];
  snprintf(b, sizeof b, "%s|%d|%g|%g|%g|%g|%g|%s|%g|%g|%g|%s|%d|%p|%g|%g|%g|%s|%g|%g,%g|%d|%g|%g|%d|%d|%d|%d|%g|%d|%s", col.c_str(), (int)s.pattern, s.w, s.h, s.rough, s.metal, s.ink, s.inkCol.c_str(), s.joint, s.grime, s.emit, s.emitCol.c_str(), (int)s.side, (void*)s.map.get(), s.alphaTest, s.bump, s.bumpScale, s.sheen.c_str(), s.duo, s.off.x, s.off.y, s.local, s.env, s.opacity, (int)s.blend, s.depthWrite, s.unlit, s.fog, s.offset, s.colorWrite, s.key.c_str());
  auto& m = cache[b]; if (!m) m = uniqueMat(col, s); return m;
}

// ------------------------------------------------------------------ nodes
void Node::updateWorld(const mat4& parent) { world = parent * matrix(); for (auto& k : kids) k->updateWorld(world); }
N Node::find(const std::string& n) const { for (auto& k : kids) { if (k->name == n) return k; if (auto r = k->find(n)) return r; } return nullptr; }
N mesh(Geo g, Mat m, vec3 p, quat r) { auto n = std::make_shared<Node>(); n->geo = g; n->mat = m; n->pos = p; n->rot = r; if (m && m->s.blend != Blend::Opaque) n->cast = false; return n; }
N group(std::vector<N> k) { auto n = std::make_shared<Node>(); for (auto& q : k) if (q) n->kids.push_back(q); return n; }
N box(vec3 s, vec3 c, Mat m, BoxOpt o) { auto n = mesh(o.r > 0 ? roundBoxGeo(s.x, s.y, s.z, o.r) : boxGeo(s.x, s.y, s.z), m, c, euler(o.rot.x, o.rot.y, o.rot.z)); n->cast = n->cast && o.cast; return n; }
N slab(vec3 a, vec3 b, Mat m, BoxOpt o) { return box({std::fabs(b.x - a.x), std::fabs(b.y - a.y), std::fabs(b.z - a.z)}, (a + b) * 0.5, m, o); }
N bar(vec3 a, vec3 b, double t, Mat m, bool round) { double L = length(b - a); return mesh(round ? cylinderGeo(t / 2, t / 2, L, 14) : boxGeo(t, L, t), m, (a + b) * 0.5, quat::between({0, 1, 0}, normalize(b - a))); }
N plane(double w, double h, Mat m, vec3 p, vec3 r) { auto n = mesh(planeGeo(w, h), m, p, euler(r.x, r.y, r.z)); n->cast = false; return n; }
N decal(Tex t, double w, double h, vec3 p, DecalOpt o) { auto n = plane(w, h, surf("#ffffff", {.pattern = Pat::None, .rough = o.rough, .emit = o.emit, .map = t, .local = o.local, .blend = Blend::Alpha, .depthWrite = false, .offset = o.offset}), p, o.rot); n->order = 1; return n; }
N many(Geo g, Mat m, const std::vector<Put>& l, bool cast) { auto n = mesh(g, m); n->cast = cast; bool col = false; for (auto& q : l) col |= q.col.has_value(); for (auto& q : l) { n->inst.push_back(mat4::compose(q.p, euler(q.rx, q.ry, 0), {q.s, q.s, q.s})); if (col) n->instCol.push_back(q.col.value_or(color{1, 1, 1})); } return n; }
N bake(N root) {
  using K = std::tuple<Material*, bool, bool, int>; std::map<K, N> out; std::vector<K> seq; std::function<bool(const N&, const mat4&, bool)> walk = [&](const N& n, const mat4& parent, bool top) -> bool {  // true = node can be dropped
    if (!top && (n->dynamic || !n->visible)) return false; mat4 m = top ? mat4{} : parent * n->matrix();
    if (n->geo && !top) { if (n->inst.empty()) { K k{n->mat.get(), n->cast, n->receive, n->order}; auto& o = out[k]; if (!o) { o = mesh(geometry(), n->mat); o->cast = n->cast; o->receive = n->receive; o->order = n->order; seq.push_back(k); } Geometry g = *n->geo; g.apply(m); o->geo->add(g); }
      else { auto c = std::make_shared<Node>(*n); c->kids.clear(); c->local = m; c->dynamic = true; out[K{nullptr, true, true, (int)seq.size() + 100000}] = c; seq.push_back(K{nullptr, true, true, (int)seq.size() + 100000}); } }
    std::vector<N> keep; for (auto& k : n->kids) if (!walk(k, m, false)) keep.push_back(k); if (top) { n->kids = keep; return false; }
    if (keep.empty()) return true; auto h = group(keep); h->local = m; h->dynamic = true; h->name = n->name; out[K{nullptr, false, false, (int)seq.size() + 100000}] = h; seq.push_back(K{nullptr, false, false, (int)seq.size() + 100000}); return true; };
  walk(root, {}, true); for (auto& k : seq) root->kids.push_back(out[k]); return root;
}

// ------------------------------------------------------------------ light presets
static Look mk(const char* n, Tone sun, double el, double az, Tone amb, Tone side, Tone bounce, std::array<std::string, 3> sky, double clouds, const char* fog, double f0, double f1, double sat, double grey, double lamp, double bloom, double vig, FaceLight f) {
  Look l; l.name = n; l.sun = sun; l.el = el; l.az = az; l.amb = amb; l.side = side; l.bounce = bounce; l.sky = sky; l.clouds = clouds; l.fogCol = fog; l.fogNear = f0; l.fogFar = f1; l.sat = sat; l.grey = grey; l.lamp = lamp; l.bloom = bloom; l.vig = vig; l.face = f; return l;
}
Look look(const std::string& n) {
  static const std::map<std::string, Look> L = [] { std::map<std::string, Look> m; auto put = [&](Look l) { m[l.name] = l; };
    { Look l; l.bloomAt = 2.9; put(l); }
    put(mk("country", {"#ffe6c0", 2.88}, 40, 35, {"#7fa6ff", 0.997}, {"#bccaff", 0.441}, {"#a8c070", 0.525}, {"#0f55c4", "#1f86ea", "#a8d0f2"}, 0.7, "#a9cdf0", 90, 600, 1.02, 0.10, 1.00, 0.5, 0.1, {"#fdf9f3", "#b9b7d8", 0.8, 0.28, "#475a86", "#8d93c0"}));
    put(mk("golden", {"#ffb068", 9.46}, 14, 52, {"#8f86d8", 0.608}, {"#c79ab8", 0.398}, {"#d0783c", 0.608}, {"#6a80cf", "#b9b0dd", "#fbdcc0"}, 0.8, "#f3cba6", 60, 380, 0.9, 0.10, 1.00, 0.8, 0.2, {"#fff8ec", "#c49a8c", 0.8, 0.34, "#7a3f3a", "#9a7488"}));
    put(mk("dusk", {"#ff8fae", 5.95}, 10, 60, {"#5a3ce0", 0.739}, {"#8a5ad8", 0.429}, {"#7a3090", 0.358}, {"#4f45c8", "#a07be0", "#f0bfe0"}, 0.7, "#b78ade", 50, 320, 1.00, 0.21, 1.58, 0.9, 0.25, {"#fbe9ee", "#a48fd6", 0.85, 0.4, "#3a2470", "#7a62b8"}));
    put(mk("dawn", {"#ffb9a0", 2.00}, 9, -50, {"#8a8ac8", 0.756}, {"#b39ab8", 0.538}, {"#9a7060", 0.504}, {"#c9b6cc", "#e6c9c4", "#fbe6d2"}, 0.5, "#dcc2be", 35, 240, 0.8, 0.12, 1.00, 0.7, 0.18, {"#fcf4e8", "#bfa6a4", 0.8, 0.34, "#5a4a62", "#94809a"}));
    { Look l = mk("night", {"#9fbcff", 0.91}, 48, -35, {"#2a45d0", 1.788}, {"#3350c0", 0.963}, {"#30407a", 0.516}, {"#0c1846", "#17296a", "#2f55a8"}, 0.35, "#1f3478", 40, 260, 0.95, 0.02, 1.04, 1.0, 0.3, {"#f9e8e4", "#a9a6cc", 0.85, 0.45, "#1f2560", "#8580b0"}); l.stars = l.moon = 1; put(l); }
    { Look l = mk("firelight", {"#8fa8f0", 1.94}, 50, -35, {"#2a3a78", 0.740}, {"#3a3f68", 0.407}, {"#c05a18", 0.647}, {"#1a2238", "#2a3656", "#5a5068"}, 0.5, "#2a3350", 25, 180, 0.92, 0.02, 1.70, 1.1, 0.32, {"#fceee0", "#cfa79a", 0.8, 0.42, "#4a2438", "#a08088"}); l.stars = l.moon = 1; put(l); }
    { Look l = mk("street", {"#8090e8", 0.84}, 50, -30, {"#3a3a90", 1.052}, {"#45407a", 0.673}, {"#5a4060", 0.421}, {"#14143a", "#232052", "#3a3a78"}, 0.3, "#26265a", 30, 200, 0.8, 0.12, 5.03, 1.2, 0.32, {"#fbe3c2", "#8f8bbb", 0.95, 0.5, "#20205a", "#7a76a8"}); l.stars = 0.4; put(l); }
    { Look l = mk("storm", {"#c4ccd8", 0.92}, 60, 20, {"#6f86a8", 1.407}, {"#6a7890", 0.844}, {"#4a5048", 0.469}, {"#30364a", "#454c62", "#7d8898"}, 1, "#5a6478", 18, 160, 0.78, 0.06, 1.00, 0.8, 0.3, {"#eae9df", "#a3a6b4", 0.7, 0.4, "#2a3040", "#8a8c9c"}); l.dark = 1; put(l); }
    { Look l = mk("mine", {"#ffb45e", 0.00}, 60, 20, {"#8a6034", 0.311}, {"#b98448", 0.347}, {"#b07038", 0.311}, {"#1a0e08", "#1a0e08", "#1a0e08"}, 0, "#3a200f", 8, 60, 0.98, 0.12, 2.11, 1.0, 0.35, {"#fceedc", "#d3b0a0", 0.8, 0.38, "#5a2c1c", "#a88478"}); l.interior = true; put(l); }
    { Look l = mk("roomNight", {"#7f96ff", 0.58}, 35, -40, {"#2430b0", 1.801}, {"#2c38b8", 1.247}, {"#602040", 1.039}, {"#0c1238", "#141c52", "#26327a"}, 0, "#161c58", 20, 120, 0.92, 0.00, 5.21, 1.0, 0.32, {"#fcf2ea", "#b4a8d2", 0.8, 0.45, "#1c1f66", "#8c82b8"}); l.stars = 1; l.interior = true; put(l); }
    { Look l = mk("ship", {"#ffffff", 0.90}, 55, 25, {"#5a60a8", 0.399}, {"#4a5090", 0.260}, {"#303a70", 0.217}, {"#04050e", "#070a1c", "#0c1230"}, 0, "#0c1024", 40, 300, 0.9, 0.13, 2.67, 0.9, 0.3, {"#fdfcfc", "#bdb9d6", 0.75, 0.36, "#2a2f5c", "#908cb0"}); l.stars = 1; l.interior = true; put(l); }
    { Look l = mk("office", {"#ffe2bc", 2.74}, 28, 50, {"#b0b0d8", 0.576}, {"#c8c4dc", 0.465}, {"#b89a88", 0.418}, {"#4f78d8", "#7fa2ea", "#c0d2f2"}, 0, "#c4cbe2", 60, 300, 0.85, 0.11, 0.94, 0.55, 0.2, {"#f9f3e8", "#b0aec6", 0.8, 0.32, "#4a4a70", "#9290b4"}); l.interior = true; put(l); }
    Look c = m["day"]; c.name = "cityDay"; c.el = 41; c.sun = {"#ffd6c6", 5.0}; c.amb = {"#94a1ff", 0.92}; c.side = {"#d0c8ff", 0.42}; c.fogCol = "#a9bedf"; c.fogNear = 110; c.fogFar = 620; c.vig = 0.05; c.clouds = 0.45; c.sat = 1.04; put(c);
    c.name = "cityNoon"; c.el = 68; c.sun = {"#ffd6c6", 4.0}; put(c);
    c = m["day"]; c.name = "avenueDay"; c.el = 59; c.az = 76; c.sun = {"#ffe0cc", 3.4}; c.amb = {"#94a1ff", 0.9}; c.side = {"#d0c8ff", 0.5}; c.fogCol = "#b9c4d2"; c.fogNear = 40; c.fogFar = 230; c.vig = 0.05; c.clouds = 0.4; c.sat = 1.04; put(c);
    c = m["day"]; c.name = "taxiDay"; c.el = 18.8; c.az = 2; c.sun = {"#ffd2b0", 4.6}; c.amb = {"#a09cff", 0.8}; c.side = {"#d8c4f0", 1.0}; c.vig = 0.05; c.clouds = 0.45; put(c); return m; }();
  auto it = L.find(n); if (it == L.end()) { fprintf(stderr, "no look called %s. Have:", n.c_str()); for (auto& q : L) fprintf(stderr, " %s", q.first.c_str()); fprintf(stderr, "\n"); exit(1); } return it->second;
}

// ------------------------------------------------------------------ camera and world
void Camera::lookAt(vec3 t, double roll) { vec3 d = t - pos; rot = eulerYXZ(std::atan2(d.y, std::hypot(d.x, d.z)), std::atan2(-d.x, -d.z), roll); }
mat4 Camera::view() const { return mat4::rotate(conj(rot)) * mat4::translate(-pos); }
World::World(Look l) : look(std::move(l)) { double e = rad(look.el), a = rad(look.az); sunDir = {std::sin(a) * std::cos(e), std::sin(e), std::cos(a) * std::cos(e)}; }
void World::update(double t) { time = t; for (auto& f : ticks) f(t, *this); if (camera) camera(t, cam); root->updateWorld({}); for (auto& f : late) f(t, *this); if (!late.empty()) root->updateWorld({}); }
std::function<void(double, Camera&)> cameraPath(std::vector<Stop> S) {
  for (auto& s : S) if (s.look) { vec3 d = *s.look - s.p; s.yaw = std::atan2(-d.x, -d.z); s.pitch = std::atan2(d.y, std::hypot(d.x, d.z)); }
  std::vector<vec3> leave; for (size_t k = 0; k < S.size(); k++) { vec3 p = S[k].p; if (S[k].creep && k + 1 < S.size()) p += eulerYXZ(S[k].pitch, S[k].yaw, S[k].roll) * vec3{0, 0, -1} * (std::max(0., S[k + 1].t - S[k + 1].move - S[k].t) * S[k].creep); leave.push_back(p); }  // the next move leaves from where the creep ended
  return [S, leave](double t, Camera& c) { size_t i = 0; while (i + 1 < S.size() && t >= S[i + 1].t - S[i + 1].move) i++; size_t j = i ? i - 1 : 0; const Stop &a = S[j], &b = S[i]; double u = b.move > 0 ? ease((t - (b.t - b.move)) / b.move, b.ease) : 1, dy = std::remainder(b.yaw - a.yaw, 2 * PI); vec3 A = i ? leave[j] : b.p;
    c.pos = b.via ? A * ((1 - u) * (1 - u)) + *b.via * (2 * u * (1 - u)) + b.p * (u * u) : mix(A, b.p, u); c.rot = eulerYXZ(lerp(a.pitch, b.pitch, u), a.yaw + dy * u, lerp(a.roll, b.roll, u)); c.fov = lerp(a.fov, b.fov, u); if (b.creep && t > b.t) c.pos += c.forward() * ((t - b.t) * b.creep); };
}
/** Reads "name seconds [speed]" lines; # starts a remark. */
static std::vector<Shot> timed(std::vector<Shot> shots, const std::string& path) {
  std::ifstream in(path); if (!in) return shots;
  std::vector<Shot> out; std::vector<bool> used(shots.size()); std::string line;
  while (std::getline(in, line)) {
    std::stringstream ss(line.substr(0, line.find('#'))); std::string name; double len, speed; if (!(ss >> name)) continue;
    size_t k = 0; while (k < shots.size() && shots[k].name != name) k++;
    if (k == shots.size()) throw std::runtime_error(path + ": there is no shot called \"" + name + "\"");
    if (!(ss >> len) || len < 0) throw std::runtime_error(path + ": \"" + name + "\" needs a length in seconds");
    Shot s = shots[k]; s.length = len; if (ss >> speed && speed > 0) s.speed = speed; used[k] = true; out.push_back(s);
  }
  for (size_t k = 0; k < shots.size(); k++) if (!used[k]) out.insert(out.begin() + std::min(k, out.size()), shots[k]);
  return out;
}
Film joinShots(std::vector<Shot> shots, std::string timing, const char* source) {
  if (timing.empty()) { std::string f = source; timing = f.substr(0, f.rfind('.')) + "_timing.txt"; }
  if (const char* e = std::getenv("RK_TIMING")) timing = e;   // another timing file for one run
  shots = timed(std::move(shots), timing); Film f; f.to = 0;
  std::vector<Shot> kept; for (auto& s : shots) if (s.length > 0) { f.cuts.push_back({s.name, f.to, f.to + s.length, s.speed}); f.to += s.length; kept.push_back(s); }
  if (kept.empty()) throw std::runtime_error("a film needs at least one shot");
  auto at = [cuts = f.cuts](double t) { size_t k = 0; while (k + 1 < cuts.size() && t >= cuts[k].to - 1e-6) k++; return k; };
  auto worlds = std::make_shared<std::vector<std::shared_ptr<World>>>(kept.size());
  f.pick = [=](double t) { size_t k = at(t); auto& w = (*worlds)[k]; if (!w) w = kept[k].build(); return w.get(); };
  f.clock = [=, cuts = f.cuts](double t) { size_t k = at(t); return (t - cuts[k].from) * cuts[k].speed; };
  return f;
}
std::map<std::string, MakeFilm>& scenes() { static std::map<std::string, MakeFilm> s; return s; }
RegisterScene::RegisterScene(const std::string& n, MakeFilm f) { scenes()[n] = std::move(f); }
}  // namespace rk
