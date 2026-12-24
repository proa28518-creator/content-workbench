#include "air.h"
#include <set>

namespace rk {
static std::string hexOf(color c) { auto f = [](double v) { v = clamp(v); return (int)std::lround(255 * (v <= 0.0031308 ? v * 12.92 : 1.055 * std::pow(v, 1 / 2.4) - 0.055)); }; char b[8]; snprintf(b, 8, "#%02x%02x%02x", f(c.r), f(c.g), f(c.b)); return b; }
static std::string blend(const std::string& a, const std::string& b, double k) { return hexOf(mix(hex(a), hex(b), k)); }

Air airFor(const AirOpt& o, const Look& l) {
  // 1. The place: what is always in the air there.
  struct Place { const char* name; const char* col; double haze, len, veil; const char* bits; double amount, wind; bool damp, indoors; };
  static const Place places[] = {
    {"city",        "#b2bdd6", 0.62,  75, 0.25, "",       0,   0.4, false, false},   // exhaust
    {"desert",      "#e6c79c", 0.62, 150, 0.45, "sand",   0.5, 1.6, false, false},
    {"river",       "#c3d2e0", 0.50, 160, 0.25, "",       0,   0.4, true,  false},
    {"field",       "#a9cdf0", 0.55, 260, 0.25, "pollen", 0.3, 0.6, true,  false},   // the long blue distance
    {"forest",      "#b9cfc0", 0.60,  60, 0.20, "pollen", 0.6, 0.2, true,  false},
    {"sea",         "#b8cfe6", 0.62, 220, 0.35, "",       0,   1.2, true,  false},
    {"mountains",   "#a9c1ea", 0.70, 420, 0.25, "",       0,   0.8, false, false},
    {"battlefield", "#c4b7ab", 0.62, 110, 0.40, "ash",    0.7, 0.7, false, false},
    {"mine",        "#3a200f", 0.60,  28, 0.00, "motes",  1.0, 0.05, false, true},
    {"room",        "#c4cbe2", 0.10,  60, 0.00, "motes",  0.4, 0.03, false, true},
    {"space",       "#0c1024", 0.00, 300, 0.00, "",       0,   0.0, false, true}};
  const Place* p = nullptr; for (auto& q : places) if (o.place == q.name) p = &q;
  if (!p) { fprintf(stderr, "no air for a place called %s. Have:", o.place.c_str()); for (auto& q : places) fprintf(stderr, " %s", q.name); fprintf(stderr, "\n"); exit(1); }
  Air a; a.col = p->col; a.haze = p->haze; a.len = p->len; a.veil = p->veil; a.bits = p->bits; a.amount = p->amount; a.wind = {p->wind, 0, p->wind * 0.3}; a.ground = o.ground;

  if (o.place == "city") a.from = 25, a.thin = 0.5;   // the first houses keep their full darks, the haze gathers down the avenue

  // 2. The time of day: it colours the air, and cool mornings pull fog out of damp ground.
  std::string time = o.time; if (time.empty()) { time = "day"; for (const char* n : {"dawn", "golden", "dusk", "night"}) if (l.name.find(n) == 0) time = n; if (l.name == "street" || l.name == "firelight" || l.name == "roomNight") time = "night"; }
  static const std::set<std::string> times{"day", "dawn", "morning", "golden", "dusk", "night"}, weathers{"clear", "hazy", "foggy", "rain", "snow", "windy"};
  if (!times.count(time) || !weathers.count(o.weather)) { fprintf(stderr, "air: no time '%s' or weather '%s'\n", time.c_str(), o.weather.c_str()); exit(1); }
  bool early = time == "dawn" || time == "morning", night = time == "night";
  if (!p->indoors) { double k = time == "day" ? 0.2 : early ? 0.5 : night ? 0.9 : 0.75; a.col = blend(a.col, l.fogCol, k); if (early) a.len *= 0.7; if (p->damp && early) { a.mist = 0.05; a.mistH = 1.1; } else if (p->damp && night) { a.mist = 0.015; a.mistH = 0.8; } if (night && a.bits == "pollen") a.amount = 0; }

  // 3. The weather goes over everything.
  if (p->indoors) {}
  else if (o.weather == "hazy") { a.haze = std::min(0.85, a.haze + 0.18); a.len *= 0.55; a.veil = std::max(a.veil, 0.5); a.sun = 0.85; a.fill = 1.08; }
  else if (o.weather == "foggy") { a.haze = 0.97; a.len = p->damp ? 34 : 38; a.veil = 0.96; if (p->damp) { a.mist = early ? 0.34 : 0.15; a.mistH = 0.75; } a.col = blend(a.col, night ? "#3a4360" : early ? "#dcd9da" : "#cdd3dc", 0.65); a.sun = 0.4; a.fill = 1.25; a.amount = 0; a.wind = a.wind * 0.5; }
  else if (o.weather == "rain") { a.haze = 0.86; a.len = 60; a.veil = 0.8; a.col = blend(a.col, night ? "#262d44" : "#8b95a6", 0.75); a.sun = 0.3; a.fill = 1.1; a.bits = "rain"; a.amount = 1; a.wind = {2.2, 0, 0.5}; if (p->damp) a.mist = 0.02; }
  else if (o.weather == "snow") { a.haze = 0.88; a.len = 55; a.veil = 0.85; a.col = blend(a.col, night ? "#39456a" : "#dfe5f0", 0.75); a.sun = 0.5; a.fill = 1.2; a.bits = "snow"; a.amount = 1; a.wind = {0.7, 0, 0.3}; }
  else if (o.weather == "windy") { a.wind = {7, 0, 1.5}; if (o.place == "desert") { a.haze = 0.97; a.len = 30; a.veil = 1; a.mist = 0.16; a.mistH = 0.9; a.bits = "sand"; a.amount = 3; a.col = "#d8a566"; a.sun = 0.55; a.fill = 1.15; } else if (o.place == "battlefield") { a.haze = 0.8; a.len = 60; a.amount = 1.4; } }

  if (o.weather == "foggy" || o.weather == "rain" || o.weather == "snow") a.from = 0, a.thin = 0;

  // 4. More or less of all of it.
  double k = std::max(0., o.strength); a.haze = std::min(0.985, a.haze * std::min(1.0, k)); a.len /= std::max(0.05, k); a.veil = std::min(1.0, a.veil * k); a.mist *= k; a.amount *= k; a.soft *= std::min(1.0, k); a.sun = lerp(1, a.sun, std::min(1.0, k)); a.fill = lerp(1, a.fill, std::min(1.0, k)); return a;
}

void breathe(World& w, const Air& a) {
  Look& L = w.look; L.fogCol = a.col; L.haze = std::max(0.001, a.haze); L.hazeLen = a.len; L.hazeFrom = a.from; L.hazeThin = a.thin; L.soft = a.soft; L.veil = a.veil; L.mist = a.mist; L.mistY = a.ground; L.mistH = a.mistH; L.sun.k *= a.sun; L.amb.k *= a.fill; L.side.k *= a.fill; w.wind = a.wind;
  if (a.sun < 0.7) L.clouds *= a.sun;
  if (a.bits.empty() || a.amount <= 0) return;
  // One cube full of bits, repeated 27 times round the camera. The cube moves with the wind and snaps along with the lens, so it never runs out and costs one draw call.
  struct Kind { const char* name; const char* col; double size, stretch, fall, cube, opacity, near; int n; bool lit; };
  static const Kind kinds[] = {
    {"dust",   "#e8dccb", 0.0045, 1,  0.03, 5, 0.45, 0.6, 130, false}, {"sand", "#efcf9c", 0.0034, 5, 0.05, 5, 0.70, 0.9, 260, false}, {"ash",  "#4a4350", 0.0075, 1, 0.22, 6, 0.75, 0.7, 110, false},
    {"pollen", "#fff3c4", 0.0060, 1,  0.02, 6, 0.75, 0.7,  60, false}, {"motes", "#ffdf9e", 0.0035, 1, 0.01, 4, 0.55, 0.4, 100, false}, {"rain", "#c9d6ec", 0.0032, 95, 9.0, 6, 0.40, 0.8, 420, false},
    {"snow",   "#ffffff", 0.0135, 1,  0.95, 6, 0.95, 1.2, 620, false}};
  const Kind* k = nullptr; for (auto& q : kinds) if (a.bits == q.name) k = &q; if (!k) { fprintf(stderr, "air: nothing called %s floats here\n", a.bits.c_str()); exit(1); }
  for (int layer = 0; layer < 2; layer++) {   // two sets at slightly different speeds: no marching in step
    vec3 v = a.wind * (layer ? 0.8 : 1.1) + vec3{0, -k->fall * (layer ? 0.85 : 1.1), 0}; vec3 along = k->stretch > 1 && length(v) > 1e-6 ? normalize(v) : vec3{0, 1, 0}; vec3 s1 = normalize(cross(along, std::fabs(along.y) > 0.9 ? vec3{1, 0, 0} : vec3{0, 1, 0})), s2 = cross(along, s1);
    auto g = geometry(); rng r(41 + layer * 7); const double C = k->cube; int n = (int)(k->n * std::min(3.0, a.amount) / 2);
    for (int i = 0; i < n; i++) {
      vec3 p{(r() - 0.5) * C, (r() - 0.5) * C, (r() - 0.5) * C}; double z = k->size * (0.55 + 0.9 * r() * r()), len = z * k->stretch * (k->stretch > 10 ? 0.6 + 0.8 * r() : 1); vec3 e[6] = {p + s1 * z, p - s1 * z, p + along * len, p - along * len, p + s2 * z, p - s2 * z};
      int b = (int)g->v.size(); for (auto& q : e) g->vert(q, normalize(q - p), {0, 0}); static const int f[8][3] = {{0, 2, 4}, {4, 2, 1}, {1, 2, 5}, {5, 2, 0}, {0, 4, 3}, {4, 1, 3}, {1, 5, 3}, {5, 0, 3}}; for (auto& t : f) g->tri(b + t[0], b + t[1], b + t[2]);
    }
    auto m = uniqueMat(k->col, {.pattern = Pat::None, .opacity = k->opacity, .blend = Blend::Alpha, .depthWrite = false, .unlit = true}); m->special = 3; m->glowAt[0] = k->near; m->glowAt[1] = C * 1.45; if (hex(a.col).g < 0.1 && a.bits != "motes") m->col = mix(m->col, hex(a.col) * 3.0, 0.6);
    auto cubes = mesh(g, m); cubes->cast = cubes->receive = false; cubes->order = 8; cubes->dynamic = true; for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) cubes->inst.push_back(mat4::translate({x * C, y * C, z * C})); w.add(cubes);
    Node* c = cubes.get(); double sway = a.bits == "snow" || k->stretch <= 1 ? 1 : 0;
    w.lateTick([=](double t, World& q) { auto snap = [&](double eye, double move) { return move + std::round((eye - move) / C) * C; }; vec3 d = v * t + vec3{std::sin(t * 1.1 + layer * 2), 0.4 * std::sin(t * 0.8 + layer), std::cos(t * 0.9 + layer)} * (0.12 * sway); c->pos = {snap(q.cam.pos.x, d.x), snap(q.cam.pos.y, d.y), snap(q.cam.pos.z, d.z)}; });
  }
}
Air breathe(World& w, const AirOpt& o) { Air a = airFor(o, w.look); breathe(w, a); return a; }
}  // namespace rk
