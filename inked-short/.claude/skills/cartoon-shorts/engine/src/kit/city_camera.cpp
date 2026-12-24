// The roadside speed camera: yellow box on a grey pole, big lens, flash window, chequered band, warning sign.
#include "city_parts.h"

namespace rk {
using namespace city;
namespace {
Tex chequer() {  // two rows of navy and white, printed as a band
  static Tex t = tex(512, 128, [](Canvas& c) { c.fillStyle("#f6f5f2"); c.fillRect(0, 0, 512, 128); c.fillStyle("#1b2140"); for (int i = 0; i < 8; i++) for (int j = 0; j < 2; j++) if ((i + j) % 2) c.fillRect(i * 64, j * 64, 64, 64); }, true);
  return t;
}
/** Round plate facing +z with a picture, grey back. */
N disc(Tex t, double r, vec3 at) { Geo b = cylinderGeo(r + 0.001, r + 0.001, 0.02, 48); b->rotateX(PI / 2); return group({mesh(b, metal("#8a8f9e"), at), mesh(circleGeo(r, 48), picture(t), at + vec3{0, 0, 0.0115})}); }
Tex lensPaint() {
  static Tex t = tex(512, 512, [](Canvas& c) {
    auto g = c.createRadialGradient(256, 256, 10, 256, 256, 256); const std::pair<double, const char*> rings[] = {{0, "#07080f"}, {0.34, "#0a0d1c"}, {0.36, "#26356e"}, {0.52, "#18224e"}, {0.545, "#3b2a66"}, {0.70, "#141a38"}, {0.72, "#2a4b86"}, {0.80, "#10152c"}, {1, "#0a0b14"}};
    for (auto& r : rings) g.addColorStop(r.first, r.second); c.fillStyle(g); c.fillRect(0, 0, 512, 512);
    c.fillStyle("rgba(214,232,255,.92)"); c.beginPath(); c.ellipse(172, 150, 62, 34, -0.72, 0, 7); c.fill(); c.beginPath(); c.arc(116, 232, 13, 0, 7); c.fill();  // reflected window
    c.strokeStyle("rgba(150,190,255,.55)"); c.lineWidth(15); c.lineCap("round"); c.beginPath(); c.arc(256, 256, 186, 0.35, 1.25); c.stroke(); c.strokeStyle("rgba(150,190,255,.30)"); c.lineWidth(9); c.beginPath(); c.arc(256, 256, 152, 0.45, 1.05); c.stroke();
  });
  return t;
}
Tex ribbedGlass() {
  static Tex t = tex(256, 384, [](Canvas& c) { c.fillStyle("#eef4ff"); c.fillRect(0, 0, 256, 384); for (int i = 0; i < 12; i++) { c.fillStyle("rgba(110,130,175,.55)"); c.fillRect(0, i * 32 + 22, 256, 7); c.fillStyle("rgba(110,130,175,.28)"); c.fillRect(i * 22 + 8, 0, 4, 384); } auto g = c.createRadialGradient(128, 192, 20, 128, 192, 230); g.addColorStop(0, "rgba(255,255,255,.85)"); g.addColorStop(1, "rgba(150,170,210,.35)"); c.fillStyle(g); c.fillRect(0, 0, 256, 384); });
  return t;
}
/** side: -1 = the light comes from the picture's left, +1 from its right. The dark rim is a crescent: heavy on the other side, a hair on the lit one. */
Tex warningPaint(int side) {
  static Tex T[2]; Tex& t = T[side > 0]; if (!t) t = tex(512, 512, [side](Canvas& c) {
    auto D = [&](double x, double y, double r, const char* f) { c.fillStyle(f); c.beginPath(); c.arc(x, y, r, 0, 7); c.fill(); }; const char* k = "#1c1b22"; const char* w = "#f8f6f2"; D(256, 256, 256, "#2a0f16"); D(256 + side * 4.5, 250, 247, w); D(256 + side * 4.5, 250, 239, "#d11f26"); D(256 + side * 2, 253, 187, "#6d1018"); D(256, 256, 184, w);
    c.fillStyle(k); c.beginPath(); c.roundRect(136, 200, 240, 150, 22); c.fill(); c.beginPath(); c.moveTo(188, 204); c.lineTo(210, 166); c.lineTo(302, 166); c.lineTo(324, 204); c.fill(); D(256, 274, 56, w); D(256, 274, 38, k); D(242, 260, 11, w); c.fillRect(330, 218, 28, 16);
  });
  return t;
}
}  // namespace

SpeedCamera speedCamera(double h, double turn) {
  SpeedCamera s; s.node = group(); s.head = group(); N g = group(), H = s.head; s.node->add(g); g->rot = euler(0, PI / 2, 0); s.node->rot = quat::axis({0, 1, 0}, turn);  // drawn facing +z, then turned to face +x
  const double BW = 0.56, BH = 0.80, BD = 0.50;  // the yellow box
  Mat pole = surf("#8f96a6", {.pattern = Pat::None, .rough = 0.45, .env = 0.12}), bolt = metal("#5e6472"), yellow = surf("#f7c400", {.pattern = Pat::None, .rough = 0.42, .env = 0.07}), deep = surf("#d29a00", {.pattern = Pat::None, .rough = 0.5}), ink = surf("#1c1b22", {.pattern = Pat::None, .rough = 0.5, .env = 0.05}), seam = flat("#6b4c06");
  // pole: base plate with four bolts, collar, straight tube, service door
  const double neck = h - BH / 2 - 0.10; Bag b; g->add(slab({-0.2, 0, -0.2}, {0.2, 0.03, 0.2}, bolt, {.r = 0.008}));
  for (int i = 0; i < 4; i++) { vec3 p{(i & 1 ? 1 : -1) * 0.145, 0.045, (i & 2 ? 1 : -1) * 0.145}; b.add(ink, cylinderGeo(0.024, 0.024, 0.035, 6), p); b.add(pole, cylinderGeo(0.012, 0.012, 0.03, 10), p + vec3{0, 0.03, 0}); }
  b.add(pole, latheGeo({{0.125, 0.03}, {0.125, 0.07}, {0.095, 0.11}, {0.075, 0.2}, {0.075, 0.205}}, 32)); b.add(pole, cylinderGeo(0.07, 0.075, neck - 0.2, 32), {0, 0.2 + (neck - 0.2) / 2, 0}); for (double y : {neck - 0.03, 0.98}) b.add(bolt, cylinderGeo(0.082, 0.082, 0.05, 32), {0, y, 0});
  g->add(slab({-0.045, 0.42, 0.06}, {0.045, 0.80, 0.083}, pole, {.r = 0.008})); b.add(ink, sphereGeo(0.009, 8, 6), {0.028, 0.61, 0.084});
  { Geometry& pen = b[inkOf(hex("#8f96a6"), 0.12, Side::Front)]; brush(pen, {{0.049, 0.80, 0.0835}, {0.050, 0.60, 0.0835}, {0.049, 0.41, 0.0835}, {0.02, 0.413, 0.0835}, {-0.03, 0.416, 0.0835}}, {0, 0, 1}, 0.007); }  // service door: the line sits on two sides only
  b.add(bolt, latheGeo({{0.075, neck - 0.01}, {0.13, neck + 0.05}, {0.15, neck + 0.06}, {0.15, neck + 0.10}, {0.0, neck + 0.10}}, 28)); g->add(b.node());  // cup under the box
  // box, built round its own middle so it can turn or nod
  H->pos = {0, h, 0}; H->dynamic = true; Bag q; H->add(mesh(roundBoxGeo(BW, BH, BD, 0.055, 5), yellow)); auto part = [&](vec3 a, vec3 c, Mat m, double r = 0) { H->add(slab(a, c, m, {.r = r})); };
  part({-BW / 2 - 0.022, BH / 2 - 0.045, -BD / 2 - 0.02}, {BW / 2 + 0.022, BH / 2 + 0.022, BD / 2 + 0.13}, deep, 0.022); part({-BW / 2 - 0.022, BH / 2 - 0.018, -BD / 2 - 0.02}, {BW / 2 + 0.022, BH / 2 + 0.030, BD / 2 + 0.13}, yellow, 0.022);  // lid that juts out over the lens like a cap peak
  // chequered band round the foot of the box
  const double y0 = -BH / 2 + 0.045, y1 = y0 + 0.105, e = 0.0015, X = BW / 2 - 0.055, Z = BD / 2 - 0.055, u = 1.0, v = 0.875; Geometry& c = q[surf("#ffffff", {.pattern = Pat::None, .rough = 0.6, .map = chequer(), .key = "chk"})];
  quadUV(c, {-X, y0, BD / 2 + e}, {X, y0, BD / 2 + e}, {X, y1, BD / 2 + e}, {-X, y1, BD / 2 + e}, {0, 0}, {u, 1}); quadUV(c, {X, y0, -BD / 2 - e}, {-X, y0, -BD / 2 - e}, {-X, y1, -BD / 2 - e}, {X, y1, -BD / 2 - e}, {0, 0}, {u, 1});
  quadUV(c, {BW / 2 + e, y0, Z}, {BW / 2 + e, y0, -Z}, {BW / 2 + e, y1, -Z}, {BW / 2 + e, y1, Z}, {0, 0}, {v, 1}); quadUV(c, {-BW / 2 - e, y0, -Z}, {-BW / 2 - e, y0, Z}, {-BW / 2 - e, y1, Z}, {-BW / 2 - e, y1, -Z}, {0, 0}, {v, 1});
  // face plate, then the big lens: barrel, steel ring, dark glass with a painted glint
  const double fz = BD / 2, lx = 0, ly = 0.145, R = 0.165; part({-0.235, -0.215, fz - 0.03}, {0.235, 0.345, fz + 0.018}, ink, 0.02); auto lathe = [&](Mat m, std::vector<vec2> p) { Geo l = latheGeo(p, 56); l->rotateX(PI / 2).translate(lx, ly, fz + 0.018); q.add(m, l); };
  lathe(ink, {{R, 0}, {R, 0.095}, {R - 0.007, 0.106}, {R - 0.018, 0.108}, {R - 0.026, 0.10}, {R - 0.030, 0.05}}); lathe(surf("#c9ced8", {.pattern = Pat::None, .rough = 0.3, .env = 0.35}), {{R + 0.001, 0.024}, {R + 0.009, 0.031}, {R + 0.009, 0.045}, {R + 0.001, 0.052}});
  const double GR = R - 0.028; Geo dome = gridGeo(48, 12, [&](double a, double t) { double r = t * GR, an = a * 2 * PI; return vec3{std::cos(an) * r, std::sin(an) * r, 0.03 * (1 - t * t)}; }); for (auto& p : dome->v) for (int i : {0, 1}) p.uv[i] = (float)(0.5 + p.p[i] / (2 * GR));
  dome->translate(lx, ly, fz + 0.018 + 0.055); H->add(mesh(dome, surf("#ffffff", {.pattern = Pat::None, .rough = 0.12, .emit = 0.25, .side = Side::Double, .map = lensPaint(), .local = true, .env = 0.12, .key = "lens"})));
  // flash window with ribbed glass under the lens, red lamp beside it
  s.flashGlass = uniqueMat("#ffffff", {.pattern = Pat::None, .rough = 0.3, .emit = 0.12, .emitCol = "#eaf2ff", .map = ribbedGlass(), .local = true, .env = 0.1}); const double wx = -0.045, wy = -0.125, ww = 0.145, wh = 0.062;
  part({wx - ww - 0.015, wy - wh - 0.015, fz}, {wx + ww + 0.015, wy + wh + 0.015, fz + 0.034}, metal("#8a909e"), 0.012); H->add(mesh(planeGeo(ww * 2, wh * 2), s.flashGlass, {wx, wy, fz + 0.0355}));
  const double rx = 0.177, ry = -0.105; q.add(metal("#8a909e"), torusGeo(0.027, 0.007, 10, 32), {rx, ry, fz + 0.019}); q.add(surf("#ff2a1c", {.pattern = Pat::None, .rough = 0.3, .emit = 1.6, .emitCol = "#ff1a10", .local = true}), sphereGeo(0.025, 16, 12), {rx, ry, fz + 0.018});
  static Tex tag = tex(256, 96, [](Canvas& c) { word(c, "SMILE", 128, 78, 88, 240, "#f3efe4", "BarlowCondensed-ExtraBold"); }); H->add(decal(tag, 0.075, 0.028, {rx, ry - 0.055, fz + 0.0195}, {.local = true}));
  // sides: louvres and screws; back: door with a lock
  for (int k : {-1, 1}) { double x = k * (BW / 2 + 0.001); for (int i = 0; i < 5; i++) brush(q[seam], {{x, 0.087 + i * 0.035, -0.13}, {x, 0.088 + i * 0.035, -0.03}, {x, 0.087 + i * 0.035, 0.07}}, {double(k), 0, 0}, 0.017 - 0.0015 * i); for (double z : {-0.17, 0.17}) for (double y : {-0.20, 0.31}) { Geo n = cylinderGeo(0.012, 0.012, 0.008, 10); n->rotateZ(PI / 2).translate(x, y, z); q.add(bolt, n); } }
  part({-0.21, -0.2, -BD / 2 - 0.012}, {0.21, 0.31, -BD / 2 + 0.01}, yellow, 0.008); q.add(ink, sphereGeo(0.018, 12, 8), {0.16, 0.05, -BD / 2 - 0.012});   { Geometry& pen = q[inkOf(hex("#d29a00"), 0.06, Side::Front)]; for (int k : {-1, 1}) { double x = k * (BW / 2 + 0.001); brush(pen, {{x, 0.30, BD / 2 - 0.075}, {x, 0.05, BD / 2 - 0.072}, {x, -0.23, BD / 2 - 0.075}}, {double(k), 0, 0}, 0.009); brush(pen, {{x, -0.235, 0.12}, {x, -0.238, -0.02}, {x, -0.235, -0.2}}, {double(k), 0, 0}, 0.007); } }  // joints of the cover
  H->add(q.node()); inked(H, turn + PI / 2, 0.020, 0.0015, 0.2); inked(g, turn + PI / 2, 0.016, 0.0015, 0.2); g->add(H);
  g->add(disc(warningPaint((quat::axis({0, 1, 0}, -turn - PI / 2) * SUN).x > 0 ? 1 : -1), 0.21, {0, neck - 0.36, 0.105})); for (double y : {neck - 0.27, neck - 0.45}) g->add(slab({-0.085, y - 0.015, -0.085}, {0.085, y + 0.015, 0.095}, bolt));
  s.lens = {fz + 0.10, h + ly, -lx}; return s;
}
void SpeedCamera::flash(double k) { flashGlass->s.emit = 0.12 + 14 * clamp(k); }
}  // namespace rk
