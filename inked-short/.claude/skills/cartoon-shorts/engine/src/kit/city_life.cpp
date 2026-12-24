// Small life for an empty pavement: pigeons.
#include "city_parts.h"

namespace rk {
using namespace city;
namespace {
/** One bird, facing local +x, feet at the origin. The parts that move are nodes of their own. */
struct Bird { N node = group(), body = group(), head = group(), folded = group(), legs = group(), wing[2] = {group(), group()}; vec3 foot; double turn = 0, phase = 0; };

Geo egg(double x, double y, double z, vec3 at) { Geo g = sphereGeo(1, 14, 10); g->scale(x, y, z).translate(at.x, at.y, at.z); return g; }

/** Flat blade in the ground plane from an outline (x forward, y out to the side s), drooping toward the tip, seen from both sides. */
void feather(Geometry& g, const std::vector<vec2>& outline, double s, double lift) {
  std::vector<vec2> p = outline; Geo f = shapeGeo(Shape(p)); uint32_t k = (uint32_t)g.v.size(); auto at = [&](const Vertex& v) { double out = v.p[1]; return vec3{v.p[0], lift - 0.55 * out * out, s * out}; };
  for (double up : {1., -1.}) for (auto& v : f->v) g.vert(at(v), normalize(vec3{0, up, up * s * 1.1 * v.p[1]}));
  uint32_t n = (uint32_t)f->v.size(); bool turn = s > 0; for (size_t i = 0; i + 2 < f->i.size(); i += 3) { uint32_t a = k + f->i[i], b = k + f->i[i + 1], c = k + f->i[i + 2]; if (turn) std::swap(b, c); g.tri(a, b, c); g.tri(a + n, c + n, b + n); }
}
Bird bird(vec3 foot, double turn, double phase, bool pale) {
  Bird q; q.foot = foot; q.turn = turn; q.phase = phase; Mat coat = flat(pale ? "#6a6c7a" : "#3b4258"), dark = flat("#1c1d2a"), neck = flat("#1f4a42"), beak = flat("#2a2630"), leg = flat("#c0492f"), white = flat("#d8d6d2"), black = flat("#0d0c12"), cover = pale ? flat("#565866") : flat("#4a536d");
  auto drawn = [&](const Bag& b) { return inked(b.node(), turn, 0.009, 0.0015, 0.05); };
  // body and tail turn round the hip (0, 0.12, 0); the head sits on its own neck joint
  Bag b; Geo trunk = egg(0.145, 0.082, 0.078, {0.01, 0.055, 0}); trunk->rotateZ(0.22); b.add(coat, trunk); Geo tail = roundBoxGeo(0.17, 0.022, 0.085, 0.01, 2); tail->rotateZ(0.16).translate(-0.18, 0.02, 0); b.add(dark, tail); q.body->add(drawn(b));
  Bag f; for (int k : {-1, 1}) { Geo w = egg(0.125, 0.052, 0.022, {-0.03, 0.06, k * 0.068}); w->rotateZ(0.16); f.add(cover, w); for (double x : {-0.10, -0.055}) slabInto(f[dark], {x, 0.02, k * 0.084 - 0.008}, {x + 0.020, 0.075, k * 0.084 + 0.008}); } q.folded->add(drawn(f)); q.body->add(q.folded);
  Bag h; h.add(neck, stick({-0.03, -0.05, 0}, {0.015, 0.075, 0}, 0.052, 0.036, 12)); h.add(coat, sphereGeo(0.045, 14, 10), {0.02, 0.095, 0}); Geo n = coneGeo(0.014, 0.05, 8); n->rotateZ(-PI / 2 - 0.15).translate(0.082, 0.088, 0); h.add(beak, n); for (int k : {-1, 1}) { h.add(white, sphereGeo(0.017, 10, 8), {0.032, 0.103, k * 0.034}); h.add(black, sphereGeo(0.008, 8, 6), {0.037, 0.104, k * 0.048}); }
  q.head->add(drawn(h)); q.head->pos = {0.105, 0.115, 0}; q.body->add(q.head);
  // open wing: narrow and curved, long dark fingers at the tip, a stepped row of feathers behind, paler covers on top
  static const std::vector<vec2> primaries{{0.075, 0}, {0.095, 0.08}, {0.085, 0.17}, {0.045, 0.27}, {-0.03, 0.36}, {-0.045, 0.335}, {-0.03, 0.30}, {-0.075, 0.315}, {-0.08, 0.285}, {-0.055, 0.255}, {-0.10, 0.255}, {-0.10, 0.22}, {-0.075, 0.20}, {-0.115, 0.19}, {-0.11, 0.15}, {-0.09, 0.135}, {-0.12, 0.12}, {-0.115, 0.075}, {-0.095, 0.065}, {-0.12, 0.045}, {-0.11, 0}};
  static const std::vector<vec2> covers{{0.07, 0}, {0.088, 0.08}, {0.078, 0.165}, {0.035, 0.235}, {0.02, 0.19}, {-0.015, 0.20}, {-0.02, 0.15}, {-0.05, 0.145}, {-0.045, 0.10}, {-0.075, 0.085}, {-0.065, 0.05}, {-0.085, 0}};
  for (int k = 0; k < 2; k++) { double s = k ? 1 : -1; Bag w; feather(w[dark], primaries, s, 0); feather(w[cover], covers, s, 0.004); for (auto& p : w.parts) if (p.first == cover) for (size_t i = p.second->v.size() / 2; i < p.second->v.size(); i++) p.second->v[i].p[1] -= 0.008f; q.wing[k]->add(w.node()); q.wing[k]->pos = {0.02, 0.09, s * 0.05}; q.body->add(q.wing[k]); }
  Bag l; for (int k : {-1, 1}) { l.add(leg, stick({0, 0.01, k * 0.028}, {0.01, -0.11, k * 0.032}, 0.007, 0.006, 6)); slabInto(l[leg], {-0.015, -0.12, k * 0.032 - 0.012}, {0.045, -0.112, k * 0.032 + 0.012}); } q.legs->add(l.node()); q.legs->pos = {0, 0.12, 0}; q.node->add(q.body, q.legs); q.body->pos = {0, 0.12, 0}; q.node->dynamic = true; return q;
}
}  // namespace

Pigeons pigeons(const std::vector<vec3>& feet, double seed) {
  auto flock = std::make_shared<std::vector<Bird>>(); N all = group(); all->dynamic = true; rng r(seed * 53 + 7); int i = 0;
  for (vec3 p : feet) { flock->push_back(bird(p, r() * 6.28, r() * 3, i++ % 3 == 1)); all->add(flock->back().node); }
  auto move = [flock](double t, double scareAt) {
    for (size_t k = 0; k < flock->size(); k++) {
      Bird& q = (*flock)[k]; double up = t - scareAt - 0.04 * k; bool startled = up > 0;
      if (!startled) {  // pecks twice, then looks round in quick jerks
        double s = std::floor(t * 15) / 15 + q.phase, c = std::fmod(s, 1.7), peck = c < 0.9 ? std::pow(std::abs(std::sin(c / 0.9 * 2 * PI)), 0.6) : 0, look = c < 0.9 ? 0 : 0.7 * std::sin(std::floor(s * 4) * 2.4);
        q.node->pos = q.foot; q.node->rot = euler(0, q.turn, 0); q.body->pos = {0, 0.12, 0}; q.body->rot = quat::axis({0, 0, 1}, -0.62 * peck); q.head->rot = quat::axis({0, 1, 0}, look) * quat::axis({0, 0, 1}, -0.95 * peck); q.legs->rot = {}; q.folded->visible = true; for (auto& w : q.wing) w->visible = false; continue;
      }
      // Startled: ducks for two frames while the wings unfold (four frames from closed to open), pushes off, tucks its legs, beats nine times a second. All fan out away from the road (-z).
      double air = std::max(0., up - 0.066), open = smoothstep(0, 0.135, up), duck = std::sin(PI * clamp(up / 0.1)), tuck = smoothstep(0.02, 0.17, air), a = PI / 2 + 0.7 * std::sin(k * 2.0 + 0.8), way = lerp(q.turn, q.turn + std::remainder(a - q.turn, 2 * PI), smoothstep(0, 0.2, up)), beat = std::cos(air * 2 * PI * 9);
      q.node->pos = q.foot + vec3{std::cos(a), 0, -std::sin(a)} * (1.2 * air + 2.2 * air * air) + vec3{0, 2.6 * air + 0.8 * air * air, 0}; q.node->rot = euler(0, way, 0);
      q.body->pos = {0, 0.12 - 0.035 * duck, 0}; q.body->rot = quat::axis({0, 0, 1}, 0.55 * smoothstep(0, 0.1, up) * std::exp(-2 * air)); q.head->rot = {}; q.legs->rot = quat::axis({0, 0, 1}, -1.75 * tuck); q.legs->pos = {-0.02 * tuck, 0.12 + 0.02 * tuck, 0}; q.folded->visible = open < 0.5;
      for (int s = 0; s < 2; s++) { double k2 = s ? 1 : -1; q.wing[s]->visible = open > 0.12; q.wing[s]->scl = {lerp(0.9, 1, open), 1, lerp(0.35, 1, open)}; q.wing[s]->rot = quat::axis({1, 0, 0}, -k2 * lerp(1.15, 0.2 + 0.85 * beat, open)) * quat::axis({0, 1, 0}, -k2 * 1.1 * (1 - open)); }  // swept back along the body at first, then out
    }
  };
  move(0, 1e9); return {all, move};
}
}  // namespace rk
