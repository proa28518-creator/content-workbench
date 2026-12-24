#include "math.h"
namespace rk {
mat4 inverse(const mat4& A) {
  const double* a = A.m; double inv[16];
  inv[0] = a[5] * a[10] * a[15] - a[5] * a[11] * a[14] - a[9] * a[6] * a[15] + a[9] * a[7] * a[14] + a[13] * a[6] * a[11] - a[13] * a[7] * a[10];
  inv[4] = -a[4] * a[10] * a[15] + a[4] * a[11] * a[14] + a[8] * a[6] * a[15] - a[8] * a[7] * a[14] - a[12] * a[6] * a[11] + a[12] * a[7] * a[10];
  inv[8] = a[4] * a[9] * a[15] - a[4] * a[11] * a[13] - a[8] * a[5] * a[15] + a[8] * a[7] * a[13] + a[12] * a[5] * a[11] - a[12] * a[7] * a[9];
  inv[12] = -a[4] * a[9] * a[14] + a[4] * a[10] * a[13] + a[8] * a[5] * a[14] - a[8] * a[6] * a[13] - a[12] * a[5] * a[10] + a[12] * a[6] * a[9];
  inv[1] = -a[1] * a[10] * a[15] + a[1] * a[11] * a[14] + a[9] * a[2] * a[15] - a[9] * a[3] * a[14] - a[13] * a[2] * a[11] + a[13] * a[3] * a[10];
  inv[5] = a[0] * a[10] * a[15] - a[0] * a[11] * a[14] - a[8] * a[2] * a[15] + a[8] * a[3] * a[14] + a[12] * a[2] * a[11] - a[12] * a[3] * a[10];
  inv[9] = -a[0] * a[9] * a[15] + a[0] * a[11] * a[13] + a[8] * a[1] * a[15] - a[8] * a[3] * a[13] - a[12] * a[1] * a[11] + a[12] * a[3] * a[9];
  inv[13] = a[0] * a[9] * a[14] - a[0] * a[10] * a[13] - a[8] * a[1] * a[14] + a[8] * a[2] * a[13] + a[12] * a[1] * a[10] - a[12] * a[2] * a[9];
  inv[2] = a[1] * a[6] * a[15] - a[1] * a[7] * a[14] - a[5] * a[2] * a[15] + a[5] * a[3] * a[14] + a[13] * a[2] * a[7] - a[13] * a[3] * a[6];
  inv[6] = -a[0] * a[6] * a[15] + a[0] * a[7] * a[14] + a[4] * a[2] * a[15] - a[4] * a[3] * a[14] - a[12] * a[2] * a[7] + a[12] * a[3] * a[6];
  inv[10] = a[0] * a[5] * a[15] - a[0] * a[7] * a[13] - a[4] * a[1] * a[15] + a[4] * a[3] * a[13] + a[12] * a[1] * a[7] - a[12] * a[3] * a[5];
  inv[14] = -a[0] * a[5] * a[14] + a[0] * a[6] * a[13] + a[4] * a[1] * a[14] - a[4] * a[2] * a[13] - a[12] * a[1] * a[6] + a[12] * a[2] * a[5];
  inv[3] = -a[1] * a[6] * a[11] + a[1] * a[7] * a[10] + a[5] * a[2] * a[11] - a[5] * a[3] * a[10] - a[9] * a[2] * a[7] + a[9] * a[3] * a[6];
  inv[7] = a[0] * a[6] * a[11] - a[0] * a[7] * a[10] - a[4] * a[2] * a[11] + a[4] * a[3] * a[10] + a[8] * a[2] * a[7] - a[8] * a[3] * a[6];
  inv[11] = -a[0] * a[5] * a[11] + a[0] * a[7] * a[9] + a[4] * a[1] * a[11] - a[4] * a[3] * a[9] - a[8] * a[1] * a[7] + a[8] * a[3] * a[5];
  inv[15] = a[0] * a[5] * a[10] - a[0] * a[6] * a[9] - a[4] * a[1] * a[10] + a[4] * a[2] * a[9] + a[8] * a[1] * a[6] - a[8] * a[2] * a[5];
  double det = a[0] * inv[0] + a[1] * inv[4] + a[2] * inv[8] + a[3] * inv[12]; mat4 r; if (std::fabs(det) < 1e-300) return r;
  for (int i = 0; i < 16; i++) r.m[i] = inv[i] / det; return r;
}
vec3 normalDir(const mat4& M, vec3 n) {
  vec3 a{M.m[0], M.m[1], M.m[2]}, b{M.m[4], M.m[5], M.m[6]}, c{M.m[8], M.m[9], M.m[10]};  // cofactor matrix = inverse transpose x determinant
  vec3 r = cross(b, c) * n.x + cross(c, a) * n.y + cross(a, b) * n.z; return normalize(M.det3() < 0 ? -r : r);
}
color hex(const std::string& s) {
  auto v = [&](size_t i) { return std::stoi(s.substr(i, 2), nullptr, 16) / 255.0; };
  if (s.size() == 4) { std::string t = "#"; for (int i = 1; i < 4; i++) { t += s[i]; t += s[i]; } return hex(t); }
  return {toLinear(v(1)), toLinear(v(3)), toLinear(v(5))};
}
std::string toHex(color c) { char b[8]; auto k = [](double v) { return (int)std::lround(clamp(toSRGB(clamp(v))) * 255); }; snprintf(b, 8, "#%02x%02x%02x", k(c.r), k(c.g), k(c.b)); return b; }
double ease(double u, const std::string& k) {
  u = clamp(u);
  if (k == "linear") return u; if (k == "out") return 1 - std::pow(1 - u, 3); if (k == "in") return u * u * u; if (k == "snap") return 1 - std::pow(1 - u, 5);
  if (k == "soft") return u * u * (3 - 2 * u); if (k == "smoother") return u * u * u * (u * (u * 6 - 15) + 10);
  if (k == "back") { double c = 1.9, v = u - 1; return 1 + (c + 1) * v * v * v + c * v * v; }  // small overshoot, for eyebrows and hands
  u = std::pow(u, 0.85); return u * u * (3 - 2 * u);
}
}  // namespace rk
