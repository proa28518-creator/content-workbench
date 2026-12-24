// Street trees: crowns of many round, ragged clumps on a thin forked trunk. Only the tops catch the sun; more than half of a crown is dark.
#include "city_parts.h"

namespace rk {
using namespace city;
namespace {
// Four greens from the sky side of a clump to its underside. These are paint colours: the strong sun makes them much brighter in the picture (highlight about #b0c050, lit #7a9c42, shade #1a2c1c).
const Rgba LEAF_TOP("#6f9322"), LEAF_LIT("#547a18"), LEAF_MID("#345c22"), LEAF_DARK("#1f3526");
/** v = how far the spot turns away from the sky: 0 = top of the clump, 1 = underside. */
Rgba leafTone(double v) {
  if (v < 0.17) return mixHex(LEAF_TOP, LEAF_LIT, smoothstep(0.07, 0.17, v));
  if (v < 0.37) return mixHex(LEAF_LIT, LEAF_MID, smoothstep(0.27, 0.37, v));
  return mixHex(LEAF_MID, LEAF_DARK, smoothstep(0.42, 0.54, v));
}
/** Leaves painted on a disc: middle = top of a clump, rim = underside. The four greens meet in a border of whole leaves, not in a soft fade. */
Tex leafPaint() {
  static Tex t = tex(1024, 1024, [](Canvas& c) {
    auto under = c.createRadialGradient(512, 512, 0, 512, 512, 512); for (int i = 0; i <= 24; i++) under.addColorStop(i / 24.0, leafTone(std::min(1.0, i / 24.0 + 0.13))); c.fillStyle(under); c.fillRect(0, 0, 1024, 1024); rng r(5);
    auto leaf = [&](double x, double y, double a, double len, double w, Rgba col) { c.fillStyle(col); c.beginPath(); double cx = std::cos(a), sy = std::sin(a); c.moveTo(x - cx * len, y - sy * len); c.quadraticCurveTo(x - sy * w, y + cx * w, x + cx * len, y + sy * len); c.quadraticCurveTo(x + sy * w, y - cx * w, x - cx * len, y - sy * len); c.fill(); };
    for (int i = 0; i < 13000; i++) {
      double q = std::sqrt(r()) * 512, a = r() * 6.283, x = 512 + std::cos(a) * q, y = 512 + std::sin(a) * q, v = q / 512; bool big = i < 8000;
      leaf(x, y, a + (r() - 0.5) * 2.4, big ? 10 + r() * 7 : 6 + r() * 5, big ? 7 + r() * 4 : 3.5 + r() * 3, rgba(leafTone(clamp(v + (r() - 0.5) * 0.13)), big ? 1 : 0.8));
    }
    c.lineCap("round"); for (int i = 0; i < 26; i++) { double v = 0.50 + r() * 0.32, a = r() * 6.283, len = 0.25 + r() * 0.5; c.strokeStyle(rgba("#64755a", 0.35 + 0.4 * r())); c.lineWidth(1.6 + r() * 1.8); c.beginPath(); c.arc(512 + (r() - 0.5) * 40, 512 + (r() - 0.5) * 40, v * 512, a, a + len); c.stroke(); }  // thin pale edge lines on the shaded side
  });
  return t;
}
/** One clump: a ball swollen into round lobes, with loose leaves standing off its skin so the outline is ragged. height / width about 0.8. */
Geo clump(double seed, double detail) {
  int nu = std::max(10, (int)(24 * detail)), nv = std::max(7, (int)(16 * detail)); rng r(seed * 97 + 11);
  std::vector<vec3> lobe; std::vector<double> size;
  for (int i = 0; i < 13; i++) { double y = 1 - 1.75 * (i + 0.5) / 13, a = i * 2.39996 + r() * 0.9, q = std::sqrt(1 - y * y); lobe.push_back(normalize(vec3{std::cos(a) * q + (r() - 0.5) * 0.3, y + (r() - 0.5) * 0.3, std::sin(a) * q + (r() - 0.5) * 0.3})); size.push_back(0.52 + r() * 0.34); }
  double s1 = r() * 9, s2 = r() * 9;
  auto dirOf = [](double u, double v) { double th = v * PI, ph = u * 2 * PI; return vec3{std::sin(th) * std::cos(ph), std::cos(th), std::sin(th) * std::sin(ph)}; };
  auto swell = [&](vec3 d) { double best = 0; for (size_t i = 0; i < lobe.size(); i++) { double a = std::acos(clamp(dot(d, lobe[i]), -1, 1)) / size[i]; best = std::max(best, (1 - a * a) * size[i]); } return best; };
  auto shape = [&](double u, double v) {
    vec3 d = dirOf(u, v); double k = 0.78 + 0.40 * swell(d) + 0.035 * std::sin(d.x * 11 + s1) * std::sin(d.y * 12 + s2) * std::sin(d.z * 13 + s1 * 2);
    return vec3{d.x * k, d.y * k * (d.y > 0 ? 0.88 : 0.70), d.z * k};
  };
  // place in the picture: distance from the middle of the disc = how far the spot turns away from the sky; creases a step darker
  double spin = r() * 6.28; auto paintAt = [&](double u, double v, double more) { double cre = clamp(1 - swell(dirOf(u, v)) / 0.45), R = clamp(v * 0.95 + cre * 0.16 * std::sin(v * PI) + more, 0, 0.985) * 0.5, a = u * 2 * PI + spin; return vec2{0.5 + std::cos(a) * R, 0.5 + std::sin(a) * R}; };
  Geo g = gridGeo(nu, nv, shape); for (Vertex& p : g->v) { vec2 q = paintAt(p.uv[0], p.uv[1], 0); p.uv[0] = (float)q.x; p.uv[1] = (float)q.y; }
  // loose leaves: diamonds, both faces, lit like the clump under them. They lie flat on top and stand out at the sides, where they break the outline
  int n = (int)(70 * detail * detail); double big = 0.13 / std::sqrt(detail);
  for (int i = 0; i < n; i++) {
    double y = 1 - 1.8 * (i + r()) / n, v = std::acos(clamp(y, -1, 1)) / PI, u = r(); vec3 d = dirOf(u, v), p = shape(u, v) * (0.96 + 0.05 * r()), t = normalize(cross(d, vec3{r() - 0.5, r() - 0.5, r() - 0.5}));
    vec3 along = normalize(t + d * (lerp(0.12, 0.65, smoothstep(0.12, 0.35, v)) + r() * 0.2)), across = normalize(cross(along, d)); double L = big * (0.7 + r() * 0.6), W = L * 0.3; vec2 q = paintAt(u, v, -0.05 + r() * 0.05);
    vec3 at[4] = {p, p + along * (L * 0.5) + across * W, p + along * L, p + along * (L * 0.5) - across * W}; uint32_t k = (uint32_t)g->v.size(); for (vec3 e : at) g->vert(e, d, q); g->tri(k, k + 1, k + 2); g->tri(k, k + 2, k + 3); g->tri(k, k + 2, k + 1); g->tri(k, k + 3, k + 2);
  }
  return g;
}
/** The small own glow keeps the shaded undersides a deep green instead of black. */
Mat leafMat(const std::string& tint) { return surf(tint, {.pattern = Pat::None, .rough = 1, .emit = 0.40, .emitCol = "#ffffff", .map = leafPaint(), .key = "leaf"}); }
}  // namespace

N tree(vec3 at, TreeOpt o) {
  rng r(o.seed * 41 + 3); Bag b; double h = o.h; Mat bark = surf("#6a5a4e", {.pattern = Pat::None, .rough = 1, .bump = 0.2, .bumpScale = 22}), leaf = leafMat(o.col); int seg = o.detail > 0.7 ? 10 : 6;
  // trunk: slightly bent, forks at 0.4 h into a fan of thin straight limbs
  vec3 foot{0, 0, 0}, mid{(r() - 0.5) * 0.05 * h, 0.2 * h, (r() - 0.5) * 0.05 * h}, fork{(r() - 0.5) * 0.06 * h, 0.4 * h, (r() - 0.5) * 0.06 * h};
  b.add(bark, stick(foot, {0, 0.03 * h, 0}, 0.036 * h, 0.025 * h, seg)); b.add(bark, stick({0, 0.03 * h, 0}, mid, 0.025 * h, 0.021 * h, seg)); b.add(bark, stick(mid, fork, 0.021 * h, 0.021 * h, seg));
  auto limb = [&](vec3 to, double w) { vec3 m = fork + (to - fork) * 0.5 + vec3{(to.x - fork.x) * 0.10, 0.02 * h, (to.z - fork.z) * 0.10}; vec3 low = fork - vec3{0, 0.05 * h, 0}; b.add(bark, stick(low, m, w, w * 0.72, seg)); b.add(bark, stick(m, to, w * 0.72, w * 0.45, seg)); };
  // crown: a loose low ring, a fuller ring above it and a few heads on top. Sizes and heights vary, so sky shows between the clumps
  struct Head { vec3 p; double r; }; std::vector<Head> heads;
  auto ring = [&](int n, double turn, double out, double y, double size) { for (int i = 0; i < n; i++) { double a = turn + (i + (r() - 0.5) * 0.5) * 2 * PI / n, d = h * out * (0.88 + r() * 0.24); heads.push_back({{std::cos(a) * d, h * (y + (r() - 0.5) * 0.08), std::sin(a) * d}, h * size * (0.8 + r() * 0.4)}); } };
  ring(6, r() * 6, 0.29, 0.65, 0.098); ring(5, r() * 6, 0.225, 0.775, 0.116); ring(3, r() * 6, 0.10, 0.865, 0.112);
  int k = 0; for (auto& q : heads) {
    q.p = q.p + vec3{fork.x, 0, fork.z}; Geo g = clump(o.seed * 13 + k, o.detail); double s = q.r; g->apply(mat4::compose(q.p, quat::axis({0, 1, 0}, r() * 6.28), {s * (1.05 + r() * 0.25), s * 1.05, s * (1.05 + r() * 0.25)})); b.add(leaf, g);
    if (k < 12) limb(q.p - vec3{0, q.r * 0.25, 0}, (k < 6 ? 0.0095 : 0.0115) * h); k++;
  }
  return place(b.node(), at, o.seed * 1.7);
}

N planter(vec3 at, double w, double turn, double seed) {
  rng r(seed * 31 + 7); N g = group(); Mat stone = surf("#948d82", {.pattern = Pat::Paint, .bump = 0.12, .bumpScale = 24}), soil = flat("#3a2c26"); double d = 0.62, h = 0.52;
  g->add(slab({-w / 2, 0, -d / 2}, {w / 2, h, d / 2}, stone, {.r = 0.03})); g->add(slab({-w / 2 - 0.03, h - 0.09, -d / 2 - 0.03}, {w / 2 + 0.03, h, d / 2 + 0.03}, stone, {.r = 0.02})); g->add(slab({-w / 2 + 0.07, h - 0.02, -d / 2 + 0.07}, {w / 2 - 0.07, h + 0.012, d / 2 - 0.07}, soil));
  Bag b; int n = std::max(2, (int)std::round(w / 0.34)); Mat leaf = leafMat("#ffffff");
  const char* bloom[] = {"#e2483c", "#f2c02c", "#f3ece6", "#d8569a"}; Mat petal = flat(bloom[(int)(r() * 4)]);
  for (int i = 0; i < n; i++) {
    double x = -w / 2 + 0.2 + (w - 0.4) * (n > 1 ? i / (n - 1.0) : 0.5), s = 0.2 + r() * 0.05, z = (r() - 0.5) * 0.12; Geo q = clump(seed * 7 + i, 0.55); q->apply(mat4::compose({x, h + s * 0.45, z}, quat::axis({0, 1, 0}, r() * 6), {s * 1.1, s * 1.15, s * 1.15})); b.add(leaf, q);
    for (int f = 0; f < 5; f++) { double a = r() * 6.28, t = 0.2 + r() * 0.75; vec3 p{x + std::cos(a) * std::sin(t) * s, h + s * 0.45 + std::cos(t) * s * 0.9, z + std::sin(a) * std::sin(t) * s}; b.add(petal, sphereGeo(0.026 + r() * 0.012, 8, 6), p); }
  }
  g->add(b.node()); return place(g, at, turn);
}
}  // namespace rk
