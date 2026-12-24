// Vectors, matrices, colours, seeded random. Column-major matrices, right-handed, y up, camera looks down -z.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace rk {
constexpr double PI = 3.14159265358979323846;
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
inline double clamp(double v, double a = 0, double b = 1) { return v < a ? a : v > b ? b : v; }
inline double rad(double d) { return d * PI / 180; }
inline double smoothstep(double a, double b, double x) { double t = clamp((x - a) / (b - a)); return t * t * (3 - 2 * t); }

struct vec2 { double x = 0, y = 0; };
inline vec2 operator+(vec2 a, vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline vec2 operator-(vec2 a, vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline vec2 operator*(vec2 a, double k) { return {a.x * k, a.y * k}; }
inline double length(vec2 a) { return std::hypot(a.x, a.y); }

struct vec3 {
  double x = 0, y = 0, z = 0;
  double& operator[](int i) { return (&x)[i]; }
  double operator[](int i) const { return (&x)[i]; }
};
inline vec3 operator+(vec3 a, vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline vec3 operator-(vec3 a, vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline vec3 operator-(vec3 a) { return {-a.x, -a.y, -a.z}; }
inline vec3 operator*(vec3 a, double k) { return {a.x * k, a.y * k, a.z * k}; }
inline vec3 operator*(double k, vec3 a) { return a * k; }
inline vec3 operator*(vec3 a, vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline vec3 operator/(vec3 a, double k) { return a * (1 / k); }
inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
inline double dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline vec3 cross(vec3 a, vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double length(vec3 a) { return std::sqrt(dot(a, a)); }
inline vec3 normalize(vec3 a) { double l = length(a); return l > 1e-12 ? a / l : a; }
inline vec3 mix(vec3 a, vec3 b, double t) { return a + (b - a) * t; }

struct mat4;
/** Unit quaternion. */
struct quat {
  double x = 0, y = 0, z = 0, w = 1;
  static quat axis(vec3 a, double ang) { a = normalize(a); double s = std::sin(ang / 2); return {a.x * s, a.y * s, a.z * s, std::cos(ang / 2)}; }
  /** Rotation that takes unit vector a to unit vector b. */
  static quat between(vec3 a, vec3 b) {
    double r = dot(a, b) + 1; vec3 v;
    if (r < 1e-9) { r = 0; v = std::fabs(a.x) > std::fabs(a.z) ? vec3{-a.y, a.x, 0} : vec3{0, -a.z, a.y}; } else v = cross(a, b);
    quat q{v.x, v.y, v.z, r}; double l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); return {q.x / l, q.y / l, q.z / l, q.w / l};
  }
};
inline quat operator*(quat a, quat b) {
  return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline vec3 operator*(quat q, vec3 v) { vec3 u{q.x, q.y, q.z}, t = cross(u, v) * 2; return v + t * q.w + cross(u, t); }
inline quat conj(quat q) { return {-q.x, -q.y, -q.z, q.w}; }
/** Euler angles, order "XYZ" (the default of a node, same as three.js) or "YXZ" (cameras: yaw, then pitch, then roll). */
inline quat euler(double x, double y, double z) { return quat::axis({1, 0, 0}, x) * quat::axis({0, 1, 0}, y) * quat::axis({0, 0, 1}, z); }
inline quat eulerYXZ(double x, double y, double z) { return quat::axis({0, 1, 0}, y) * quat::axis({1, 0, 0}, x) * quat::axis({0, 0, 1}, z); }

struct mat4 {
  double m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  static mat4 compose(vec3 p, quat q, vec3 s) {
    mat4 r; vec3 a = q * vec3{s.x, 0, 0}, b = q * vec3{0, s.y, 0}, c = q * vec3{0, 0, s.z};
    double v[16] = {a.x, a.y, a.z, 0, b.x, b.y, b.z, 0, c.x, c.y, c.z, 0, p.x, p.y, p.z, 1}; std::copy(v, v + 16, r.m); return r;
  }
  static mat4 translate(vec3 p) { return compose(p, {}, {1, 1, 1}); }
  static mat4 scale(vec3 s) { return compose({}, {}, s); }
  static mat4 rotate(quat q) { return compose({}, q, {1, 1, 1}); }
  static mat4 perspective(double fovDeg, double aspect, double n, double f) {
    mat4 r; double t = 1 / std::tan(rad(fovDeg) / 2); double v[16] = {t / aspect, 0, 0, 0, 0, t, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, 2 * f * n / (n - f), 0}; std::copy(v, v + 16, r.m); return r;
  }
  static mat4 ortho(double l, double r_, double b, double t, double n, double f) {
    mat4 r; double v[16] = {2 / (r_ - l), 0, 0, 0, 0, 2 / (t - b), 0, 0, 0, 0, -2 / (f - n), 0, -(r_ + l) / (r_ - l), -(t + b) / (t - b), -(f + n) / (f - n), 1}; std::copy(v, v + 16, r.m); return r;
  }
  vec3 point(vec3 p) const { return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]}; }
  vec3 dir(vec3 p) const { return {m[0] * p.x + m[4] * p.y + m[8] * p.z, m[1] * p.x + m[5] * p.y + m[9] * p.z, m[2] * p.x + m[6] * p.y + m[10] * p.z}; }
  /** Projective: divides by w. */
  vec3 project(vec3 p) const { double w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]; return point(p) / w; }
  vec3 position() const { return {m[12], m[13], m[14]}; }
  double det3() const { return dot(vec3{m[0], m[1], m[2]}, cross({m[4], m[5], m[6]}, {m[8], m[9], m[10]})); }
};
inline mat4 operator*(const mat4& a, const mat4& b) {
  mat4 r; for (int c = 0; c < 4; c++) for (int i = 0; i < 4; i++) { double s = 0; for (int k = 0; k < 4; k++) s += a.m[k * 4 + i] * b.m[c * 4 + k]; r.m[c * 4 + i] = s; } return r;
}
mat4 inverse(const mat4& a);
/** Transforms a normal (inverse transpose of the 3x3 part), normalised. */
vec3 normalDir(const mat4& a, vec3 n);

/** Linear-light colour. Build from a screen colour with hex("#rrggbb"). */
struct color { double r = 0, g = 0, b = 0; };
inline double toLinear(double c) { return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4); }
inline double toSRGB(double c) { return c <= 0.0031308 ? c * 12.92 : 1.055 * std::pow(c, 1 / 2.4) - 0.055; }
color hex(const std::string& s);
inline color operator*(color c, double k) { return {c.r * k, c.g * k, c.b * k}; }
inline color operator+(color a, color b) { return {a.r + b.r, a.g + b.g, a.b + b.b}; }
inline color operator-(color a, color b) { return {a.r - b.r, a.g - b.g, a.b - b.b}; }
inline color mix(color a, color b, double t) { return a + (b - a) * t; }
std::string toHex(color c);

/** Seeded random: the same seed always gives the same sequence. */
struct rng {
  uint32_t s;
  explicit rng(double seed) : s((uint32_t)(int64_t)seed) { if (!s) s = 1; }
  double operator()() { s += 0x6d2b79f5u; uint32_t t = (s ^ (s >> 15)) * (1u | s); t = (t + (t ^ (t >> 7)) * (61u | t)) ^ t; return (t ^ (t >> 14)) / 4294967296.0; }
};
/** Movement curves. "inOut" leaves a little early, "soft" starts and stops evenly. */
double ease(double u, const std::string& kind = "inOut");
}  // namespace rk
