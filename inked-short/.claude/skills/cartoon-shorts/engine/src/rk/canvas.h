// A software 2D canvas with the HTML canvas vocabulary: paths, fills, strokes with round joins, clips, gradients, text.
// Every drawn character, sign, label and window grid goes through it. No system libraries: the same picture on every machine.
#pragma once
#include "math.h"
#include <map>

namespace rk {
/** Screen colour with alpha, 0..1, straight (not premultiplied). Reads "#rgb", "#rrggbb", "rgb(..)", "rgba(..)", "white", "transparent". */
struct Rgba {
  float r = 0, g = 0, b = 0, a = 1;
  Rgba() = default;
  Rgba(float r, float g, float b, float a = 1) : r(r), g(g), b(b), a(a) {}
  Rgba(const char* s);
  Rgba(const std::string& s) : Rgba(s.c_str()) {}
};
/** Mix two screen colours (in screen space, like the drawing style wants). */
Rgba mixHex(Rgba a, Rgba b, double t);
/** Same colour with another alpha. */
Rgba rgba(Rgba c, double a);

struct Gradient {
  bool radial = false; double x0, y0, r0, x1, y1, r1;
  std::vector<std::pair<double, Rgba>> stops;
  Gradient& addColorStop(double t, Rgba c) { stops.push_back({t, c}); return *this; }
};
struct Paint {
  Rgba c; std::shared_ptr<Gradient> g;
  Paint() = default;
  Paint(const char* s) : c(s) {}
  Paint(const std::string& s) : c(s) {}
  Paint(Rgba c) : c(c) {}
  Paint(const Gradient& g) : g(std::make_shared<Gradient>(g)) {}
};
struct Affine { double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0; };  // x' = a x + c y + e, y' = b x + d y + f

/** TrueType outlines. Loaded once per file from assets/fonts. */
struct Font {
  struct Glyph { std::vector<std::vector<std::array<double, 3>>> contours; double advance = 0; };  // points x, y (y up, em = 1), on-curve flag
  static const Font& get(const std::string& file);  // "BarlowCondensed-ExtraBold", "ArchivoBlack-Regular", "Arimo-Bold", "Anton-Regular", "ArchivoNarrow-Bold"
  const Glyph& glyph(uint32_t cp) const;
  double ascent = 0.8, descent = 0.2;
  struct Impl; std::shared_ptr<Impl> impl;
};

class Canvas {
 public:
  Canvas(int w, int h);
  int w, h;
  std::vector<uint8_t> px;  // RGBA, premultiplied, row 0 = top

  // state
  void save(); void restore();
  void translate(double x, double y); void rotate(double a); void scale(double x, double y);
  void transform(double a, double b, double c, double d, double e, double f); void setTransform(double a, double b, double c, double d, double e, double f);
  Affine getTransform() const { return S.m; }
  struct State {
    Affine m; Paint fill = "#000", stroke = "#000"; double lineWidth = 1, alpha = 1, miter = 10, letterSpacing = 0, dashOff = 0, shadowBlur = 0; Rgba shadowColor{0, 0, 0, 0};
    std::string cap = "butt", join = "miter", op = "source-over", align = "left", baseline = "alphabetic", font = "Arimo-Bold"; double fontSize = 16;
    std::vector<double> dash; std::shared_ptr<std::vector<uint8_t>> clip;
  } S;
  void fillStyle(Paint p) { S.fill = p; }  void strokeStyle(Paint p) { S.stroke = p; }
  void lineWidth(double w) { S.lineWidth = w; }  void lineCap(const std::string& c) { S.cap = c; }  void lineJoin(const std::string& c) { S.join = c; }
  void globalAlpha(double a) { S.alpha = a; }  double globalAlpha() const { return S.alpha; }
  /** source-over, source-atop, destination-over, destination-out, destination-in, lighter, multiply */
  void globalCompositeOperation(const std::string& o) { S.op = o; }
  void setLineDash(std::vector<double> d) { S.dash = d; }  void lineDashOffset(double d) { S.dashOff = d; }
  void shadow(Rgba c, double blur) { S.shadowColor = c; S.shadowBlur = blur; }  // glow / soft shadow behind what is drawn
  Gradient createLinearGradient(double x0, double y0, double x1, double y1) { Gradient g; g.x0 = x0; g.y0 = y0; g.x1 = x1; g.y1 = y1; g.r0 = g.r1 = 0; return g; }
  Gradient createRadialGradient(double x0, double y0, double r0, double x1, double y1, double r1) { Gradient g; g.radial = true; g.x0 = x0; g.y0 = y0; g.r0 = r0; g.x1 = x1; g.y1 = y1; g.r1 = r1; return g; }

  // paths
  void beginPath(); void closePath(); void moveTo(double x, double y); void lineTo(double x, double y);
  void quadraticCurveTo(double x1, double y1, double x, double y); void bezierCurveTo(double x1, double y1, double x2, double y2, double x, double y);
  void arc(double x, double y, double r, double a0, double a1, bool ccw = false); void ellipse(double x, double y, double rx, double ry, double rot, double a0, double a1, bool ccw = false);
  void rect(double x, double y, double w, double h); void roundRect(double x, double y, double w, double h, double r);
  void fill(); void stroke(); void clip();
  void fillRect(double x, double y, double w, double h); void strokeRect(double x, double y, double w, double h); void clearRect(double x, double y, double w, double h);
  void clear();

  // text. font(file, pixels)
  void font(const std::string& file, double size) { S.font = file; S.fontSize = size; }
  void textAlign(const std::string& a) { S.align = a; }  /* left center right */  void textBaseline(const std::string& b) { S.baseline = b; }  /* alphabetic middle top bottom */
  void letterSpacing(double s) { S.letterSpacing = s; }
  double measureText(const std::string& s) const;
  void fillText(const std::string& s, double x, double y); void strokeText(const std::string& s, double x, double y);

  void drawImage(const Canvas& src, double x, double y, double w, double h);

 private:
  struct Sub { std::vector<vec2> p; bool closed = false; };
  std::vector<Sub> path; vec2 cur; bool has = false; std::vector<State> stack;
  vec2 map(double x, double y) const { return {S.m.a * x + S.m.c * y + S.m.e, S.m.b * x + S.m.d * y + S.m.f}; }
  void pushPoint(double x, double y);  // path points are stored in device space, as in HTML canvas
  std::vector<Sub> strokeOutline(const std::vector<Sub>& in) const;
  void raster(const std::vector<Sub>& polys, const std::function<void(int y, int x0, int x1, const float* cov)>& span) const;
  void paintPolys(const std::vector<Sub>& polys, const Paint& p);
  void textPath(const std::string& s, double x, double y);
};

// ------------------------------------------------------------------ drawing helpers used by every drawn part
struct P2 { double x, y; int corner = 0; };  // corner = 1 keeps a sharp corner there
using Pts = std::vector<P2>;
struct Ink { Paint fill; bool hasFill = false; Paint stroke; bool hasStroke = false; double w = 1; std::string cap = "round", join = "round"; };
inline Ink fillInk(Paint f) { Ink i; i.fill = f; i.hasFill = true; return i; }
inline Ink strokeInk(Paint s, double w) { Ink i; i.stroke = s; i.hasStroke = true; i.w = w; return i; }
inline Ink bothInk(Paint f, Paint s, double w) { Ink i = strokeInk(s, w); i.fill = f; i.hasFill = true; return i; }
/** Smooth path through points. */
void curve(Canvas& c, const Pts& p, bool closed = true, double k = 1.0 / 6);
void poly(Canvas& c, const Pts& p, bool closed = true);
void paint(Canvas& c, const Ink& i);
void line(Canvas& c, const Pts& p, Paint stroke, double w, bool smooth = true);
void ell(Canvas& c, double x, double y, double rx, double ry, double rot, const Ink& i);
struct At { double x = 0, y = 0, rot = 0 /* degrees */, s = 1, sx = 1, sy = 1; };
void at(Canvas& c, const At& a, const std::function<void()>& fn);
/** Clip to the current path while fn draws. */
void clipped(Canvas& c, const std::function<void()>& fn);
void radial(Canvas& c, const std::function<double(double)>& r, int n = 96);
/** Tapered stroke along a quadratic a-b-c: width goes w0 -> wm -> w1. */
void taper(Canvas& c, vec2 a, vec2 b, vec2 e, double w0, double wm, double w1, Paint fill, int n = 18);
bool savePNG(const std::string& path, int w, int h, const uint8_t* rgba, bool premultiplied, bool flip = false);
}  // namespace rk
