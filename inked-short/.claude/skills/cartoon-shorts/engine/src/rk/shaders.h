// All GPU programs.
#pragma once
namespace rk::glsl {
#define GLV "#version 410 core\n"
// ------------------------------------------------------------------ shared: noise and soft shadows
inline const char* COMMON = R"(
float h21(vec2 p){ p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float vn(vec2 p){ vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y); }
float h31(vec3 p){ p = fract(p * vec3(0.1031, 0.1030, 0.0973) * 3.7); p += dot(p, p.yzx + 33.33); return fract((p.x + p.y) * p.z); }
float vn3(vec3 p){ vec3 i = floor(p), f = fract(p); f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0); vec2 e = vec2(0.0, 1.0); return mix(mix(mix(h31(i), h31(i + e.yxx), f.x), mix(h31(i + e.xyx), h31(i + e.yyx), f.x), f.y), mix(mix(h31(i + e.xxy), h31(i + e.yxy), f.x), mix(h31(i + e.xyy), h31(i + e.yyy), f.x), f.y), f.z); }
float fb(vec2 p){ return vn(p) * 0.5 + vn(p * 2.1 + 3.0) * 0.28 + vn(p * 4.3 + 7.0) * 0.15 + vn(p * 9.0) * 0.07; }
float ign(vec2 p){ return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }
vec2 vogel(int i, float n, float phi){ float r = sqrt((float(i) + 0.5) / n), t = float(i) * 2.399963 + phi; return r * vec2(cos(t), sin(t)); }
vec3 toLin(vec3 c){ return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }
)";
inline const char* SHADOW = R"(
uniform sampler2D shMap[2]; uniform mat4 shMat[2]; uniform vec4 shPar[2]; // x: penumbra (uv per unit depth), y: 1 / map size, z: metres per texel, w: depth range
// share of the four nearest map cells that let the sun through, blended by position: no stair steps, no fraying
float lit4(sampler2D m, vec2 u, float z, float px){ vec2 g = u / px - 0.5, f = fract(g); vec4 d = textureGather(m, (floor(g) + 1.0) * px, 0), s = step(vec4(z), d); return mix(mix(s.w, s.z, f.x), mix(s.x, s.y, f.x), f.y); }
float shadowOne(sampler2D m, vec3 c, vec4 q, float phi){
  float px = q.y, search = max(q.x * 0.10, 3.0 * px), zb = 0.0, nb = 0.0; c.z -= 0.012 / q.w;
  for (int i = 0; i < 14; i++) { float d = textureLod(m, c.xy + vogel(i, 14.0, phi) * search, 0.0).r; if (d < c.z) { zb += d; nb += 1.0; } }
  if (nb < 0.5) return 1.0; zb /= nb; float r = clamp((c.z - zb) * q.x, 2.3 * px, search), s = 0.0;
  for (int i = 0; i < 26; i++) s += lit4(m, c.xy + vogel(i, 26.0, phi) * r, c.z, px);
  return s / 26.0; }
// contact-hardening: sharp where things touch, softer with distance. A crisp map round the action, a wide one for the street, blended at the border.
float sunShadow(vec3 wp, vec3 n){
  float phi = ign(gl_FragCoord.xy) * 6.2831853; vec3 a = (shMat[0] * vec4(wp + n * (shPar[0].z * 1.6 + 0.004), 1.0)).xyz, b = (shMat[1] * vec4(wp + n * (shPar[1].z * 1.6 + 0.01), 1.0)).xyz;
  vec2 e = abs(a.xy - 0.5); float k = smoothstep(0.42, 0.49, max(e.x, e.y)); if (a.z > 1.0) k = 1.0; float s = 0.0;
  if (k < 1.0) s += (1.0 - k) * shadowOne(shMap[0], a, shPar[0], phi);
  if (k > 0.0) { vec2 f = abs(b.xy - 0.5); s += k * (max(f.x, f.y) > 0.495 || b.z > 1.0 ? 1.0 : shadowOne(shMap[1], b, shPar[1], phi)); }
  return s; }
)";
inline const char* SKYFN = R"(
uniform vec3 skyA, skyB, skyC, sunCol, sunDir, moonDir; uniform float clouds, dark, stars, moon, skyT; uniform vec4 bank;
// the air: fogCol = its colour; fogR = distance haze; mistR = low fog (strength per metre, ground height, how high it reaches in metres, sky veil); wind = metres per second along x and z
uniform vec3 fogCol; uniform vec2 fogR, wind; uniform vec4 mistR; uniform float fogFrom, fogThin;
float hazeAt(float d){ return fogR.x < 0.0 ? -fogR.x * (1.0 - exp(-max(d - fogFrom, 0.0) / fogR.y)) : smoothstep(fogR.x, fogR.y, d); }  // thickens quickly at first, then stops at a limit. Or the old near/far fog
float lowFog(vec3 e, vec3 p){ if (mistR.x <= 0.0) return 0.0; float d = distance(e, p), a = max((e.y - mistR.y) / mistR.z, 0.0), b = max((p.y - mistR.y) / mistR.z, 0.0), h = b - a, m = abs(h) < 1e-3 ? exp(-a) : (exp(-a) - exp(-b)) / h; vec2 q = mix(e.xz, p.xz, 0.75) * 0.11 - wind * skyT * 0.11; return 1.0 - exp(-mistR.x * d * m * (0.15 + 1.7 * smoothstep(0.25, 0.75, fb(q)))); }
float airAt(vec3 e, vec3 p){ return 1.0 - (1.0 - hazeAt(distance(e, p)) * (1.0 - fogThin * smoothstep(6.0, 50.0, p.y - e.y))) * (1.0 - lowFog(e, p)); }
vec3 skyGrad(float y){ vec3 k = mix(skyC, skyB, smoothstep(0.0, 0.28, y)); return mix(k, skyA, smoothstep(0.22, 0.85, y)); }
)";
// ------------------------------------------------------------------ surfaces
inline const char* MESH_VS = GLV R"(
layout(location = 0) in vec3 p; layout(location = 1) in vec3 n; layout(location = 2) in vec2 uv; layout(location = 3) in mat4 inst; layout(location = 7) in vec3 icol;
uniform mat4 M, VP; uniform bool isInst, localPat; out vec3 vWP, vWN, vPP, vPN, vCol; out vec2 vUv;
void main(){ mat4 im = isInst ? M * inst : M; vec4 w = im * vec4(p, 1.0); mat3 m = mat3(im); vWN = normalize(cross(m[1], m[2]) * n.x + cross(m[2], m[0]) * n.y + cross(m[0], m[1]) * n.z) * (determinant(m) < 0.0 ? -1.0 : 1.0); vWP = w.xyz;
  if (localPat) { vPP = isInst ? (inst * vec4(p, 1.0)).xyz : p; vPN = isInst ? normalize(mat3(inst) * n) : n; } else { vPP = vWP; vPN = vWN; } vCol = isInst ? icol : vec3(1.0); vUv = uv; gl_Position = VP * w; }
)";
inline const char* MESH_FS = R"(
in vec3 vWP, vWN, vPP, vPN, vCol; in vec2 vUv; layout(location = 0) out vec4 o;
uniform vec3 eye, col, inkCol, emitCol, sheen, sunK, up, side, low, shelterAt, shelterHalf; uniform vec2 pwh, off; uniform float rough, metal, inkK, joint, grime, emit, alphaTest, bump, bumpScale, duo, env, opacity, spec, lampN;
uniform int pat, special; uniform bool hasMap, unlit, foggy, opaque; uniform sampler2D map; uniform vec4 lampP[8], lampC[8]; uniform vec3 castCol, mulCol, glowCol; uniform vec4 glowAt; uniform float fogK;
#define PW pwh.x
#define PH pwh.y
#define JW joint
#define INKK inkK
#define INKC inkCol
float gW;
float fadeP(float k){ return 1.0 - smoothstep(0.35, 1.0, gW * k); }
// seams: about 1.3 px wide far away, `joint` metres wide close up, gone before they turn to noise
float lineP(vec2 g, vec2 z){ vec2 f = fract(g + 0.5) - 0.5, w = fwidth(g) + 1e-5; vec2 hw = max(vec2(1.0), 0.5 * JW / (z * w)); vec2 a = 1.0 - smoothstep(hw - 0.45, hw + 0.45, abs(f) / w); vec2 k = 1.0 - smoothstep(vec2(0.10), vec2(0.34), w); return max(a.x * k.x, a.y * k.y); }
float lineO(vec2 g, vec2 z, float q){ vec2 w = fwidth(g); return lineP(g - max(2.0 * w, JW / z), z); }
void brickP(vec2 q, vec2 z, inout vec3 c, float k){ vec2 g = q / z; float r = floor(g.y); g.x += 0.5 * mod(r, 2.0) + 0.18 * h21(vec2(r, 1.0)); vec2 id = vec2(floor(g.x), r); float far = 1.0 - smoothstep(0.10, 0.30, fwidth(q.y / z.y));
  c *= mix(1.0, 0.975 + 0.05 * h21(id), far); vec2 f = fract(g), w = fwidth(q / z) + 1e-5; vec2 jw = max(vec2(1.0), JW / (z * w)); float ly = 1.0 - smoothstep(jw.y - 0.45, jw.y + 0.45, f.y / w.y), lx = 1.0 - smoothstep(jw.x - 0.45, jw.x + 0.45, f.x / w.x);
  float da = step(0.25, h21(floor(vec2(q.x * 9.0, r)))), db = step(0.35, h21(floor(vec2(q.y * 14.0, id.x)))); float l = max(ly * mix(1.0, da, 0.55), lx * mix(1.0, db, 0.6)); c = mix(c, INKC, l * far * k); vec2 hp = abs(f - (jw + 1.3) * w) / w; float hi = max(1.0 - smoothstep(0.6, 1.5, hp.y), 1.0 - smoothstep(0.6, 1.5, hp.x)); c *= 1.0 + 0.30 * hi * far; }
void pattern(inout vec3 c, vec2 q, vec3 an, inout vec3 glow){
  vec2 z = vec2(PW, PH);
  if (pat == 1) c *= 0.95 + 0.09 * vn(q * 0.9);
  else if (pat == 2) brickP(q, z, c, INKK);
  else if (pat == 3) brickP(q, z, c, INKK * 0.8);
  else if (pat == 4) { vec2 g = q / z, id = floor(g); c *= 0.96 + 0.08 * h21(id); vec2 gr = q * (1.85 / PW); c *= 0.91 + 0.10 * vn(vec2(gr.x * 0.8 + gr.y * 0.3, gr.y * 14.0)) + 0.07 * vn(vec2(gr.x * 2.0, gr.y * 46.0)); float s = lineP(g, z); c = mix(c, INKC, s * INKK); float hl = lineO(g, z, 0.02); c = mix(c, c * 1.25, hl * 0.5); c *= 1.0 - 0.5 * step(0.985, vn(q * 9.0 + 7.0)) * fadeP(9.0); }
  else if (pat == 5) { float n = h21(floor(q * 46.0)); c *= 1.0 - 0.30 * step(0.93, n) * fadeP(46.0); c *= 0.97 + 0.06 * vn(q * 1.4); }
  else if (pat == 6) { float y = fract(q.y / PH), w = fwidth(q.y / PH); c *= 1.0 - 0.22 * (1.0 - smoothstep(0.0, 0.16, y)) * (1.0 - smoothstep(0.25, 0.7, w)); c = mix(c, INKC, (1.0 - smoothstep(0.0, 1.4 * w, y)) * 0.55 * INKK * (1.0 - smoothstep(0.1, 0.4, w))); }
  else if (pat == 7) { float y = fract(q.y / PH), w = fwidth(q.y / PH), f = 1.0 - smoothstep(0.3, 0.8, w); c *= mix(1.0, 0.80 + 0.20 * smoothstep(0.0, 0.45, y), f); }
  else if (pat == 8) { vec2 g = q / z, f = fract(g), w = fwidth(g); float a = max(1.0 - smoothstep(0.12, 0.12 + max(0.12, w.x * 1.3), f.x), 0.45 * (1.0 - smoothstep(0.10, 0.10 + max(0.08, w.y * 1.3), f.y))); c = mix(c, vec3(0.12, 0.125, 0.155), mix(a, 0.22, smoothstep(0.35, 0.9, w.x))); }
  else if (pat == 9) { vec2 g = q / z; float id = floor(g.y); g.x += h21(vec2(id, 3.0)); c *= 0.86 + 0.26 * h21(vec2(id, floor(g.x))); c *= 0.93 + 0.12 * vn(vec2(q.x * 1.6, q.y * 26.0)); c = mix(c, INKC, lineP(g, z) * INKK); }
  else if (pat == 10) { float n = vn(q * 7.0), m = vn(q * 0.6); c *= 0.72 + 0.5 * n * fadeP(7.0) + 0.24 * m; c = mix(c, c * vec3(1.25, 1.18, 0.7), step(0.72, vn(q * 19.0)) * fadeP(19.0) * 0.6); }
  else if (pat == 11) { float g = 0.085 * (vn(q * 26.0) - 0.5) * fadeP(26.0) + 0.11 * (vn(q * 61.0 + 3.0) - 0.5) * fadeP(61.0) + 0.09 * (vn(q * 140.0) - 0.5) * fadeP(140.0); c *= (1.0 + 0.045 * (vn(q * 0.45) - 0.5) + 0.03 * (vn(q * 1.7 + 5.0) - 0.5)) * (1.0 + g); } // tarmac by day: soft blotches, and three sizes of mottled grain. Each fades out before it is smaller than a pixel, so grain grows toward the lens and never shimmers
  else if (pat == 12) c *= 0.78 + 0.34 * vn(q * 1.2) + 0.16 * vn(q * 6.0) * fadeP(6.0);
  else if (pat == 13) { float n = vn(q * 1.1) + 0.5 * vn(q * 2.7); c *= 0.62 + 0.42 * n; c = mix(c, INKC, 0.35 * (1.0 - smoothstep(0.0, 0.05, abs(fract(n * 3.0) - 0.5)))); }
  else if (pat == 14) c *= 0.88 + 0.22 * vn(vec2(q.x * 0.6, q.y * 5.0));
  else if (pat == 15) { float u = normalize(vWN).y; c = mix(vec3(0.045, 0.10, 0.62), vec3(0.9, 0.86, 0.95), smoothstep(0.02, 0.22, u)); c = mix(c, vec3(0.30, 0.36, 0.75), smoothstep(-0.55, -0.95, u) * 0.7); glow += c * 0.55; c *= vec3(0.12, 0.16, 0.25); }
  else if (pat == 16) { vec2 g = q * vec2(7.0, 9.0), id = floor(g), fr = fract(g); float d1 = 9.0, d2 = 9.0, n = 0.0; for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) { vec2 e = vec2(float(a), float(b)); vec2 k = e + vec2(0.15 + 0.7 * h21(id + e), 0.15 + 0.7 * h21(id + e + 7.0)) - fr; float d = dot(k, k); if (d < d1) { d2 = d1; d1 = d; n = h21(id + e + 3.0); } else if (d < d2) d2 = d; } c = mix(vec3(0.05, 0.045, 0.05), c * (0.72 + 0.4 * n), smoothstep(0.03, 0.12, sqrt(d2) - sqrt(d1))); }
  else if (pat == 17) { float a1 = vn(q * vec2(34.0, 60.0)), a2 = vn(q * vec2(90.0, 70.0) + a1 * 3.0); float cr = 1.0 - smoothstep(0.0, 0.10, abs(a2 - 0.5)); c *= 0.95 + 0.08 * a1; c *= 1.0 - 0.20 * cr * fadeP(70.0); }
  else if (pat == 18) { float pc = an.y > 0.6 ? q.y : q.x, al = an.y > 0.6 ? q.x : q.y, g = pc / PW, gf = abs(fract(g) - 0.5) * PW, fw = max(fwidth(pc), 1e-5); gf = 0.5 * PW - gf; float f1 = fadeP(26.0); vec2 hq = vec2(pc, al) / 0.0135, hf = fract(hq) - 0.5; float hole = 1.0 - smoothstep(0.20, 0.20 + max(0.10, gW / 0.0135), length(hf)); hole *= step(0.021, gf); c *= 1.0 - 0.62 * hole * fadeP(52.0); c *= 1.0 - 0.55 * (1.0 - smoothstep(0.002, 0.002 + fw * 1.2, gf)) * f1; float st = (1.0 - smoothstep(0.0011, 0.0011 + fw, abs(gf - 0.0105))) * step(0.32, fract(al / 0.0115)); c = mix(c, INKC, st * f1); }
}
// what a shiny surface mirrors: sky, a broken line of roofs, warm road
vec3 around(vec3 r){ float y = r.y; vec3 s = skyGrad(max(y, 0.0)) * 1.15 + sunCol * pow(max(dot(r, sunDir), 0.0), 24.0) * 0.5; float az = atan(r.z, r.x) * 5.0, id = floor(az); float top = 0.10 + 0.26 * h21(vec2(id, 5.0)); vec3 b = mix(vec3(0.10, 0.085, 0.12), vec3(0.34, 0.25, 0.22), h21(vec2(id, 9.0))) * 0.8; s = mix(b, s, smoothstep(top - 0.03, top + 0.03, y)); return mix(vec3(0.10, 0.085, 0.085), s, smoothstep(-0.06, 0.0, y)); }
void main(){
  vec4 t = hasMap ? texture(map, vec2(vUv.x, 1.0 - vUv.y)) : vec4(1.0); vec3 tc = hasMap ? toLin(clamp(t.rgb / max(t.a, 1e-3), 0.0, 1.0)) : vec3(1.0); float dist = distance(vWP, eye);
  if (special == 2) { float foot = glowAt.w, h = clamp((vUv.y - foot) / (1.0 - foot), 0.0, 1.0); vec2 p = vec2((vUv.x - glowAt.x) * glowAt.y, (vUv.y - foot) * glowAt.z); float R = 0.2, y1 = 1.7, s = mix(0.03, 0.10, h); vec2 e = vec2(abs(p.x) - R, max(p.y - y1, -p.y - 0.02) * 0.6) + 0.06; float d = length(max(e, 0.0)) + min(max(e.x, e.y), 0.0) - 0.06, a = opacity * (1.0 - smoothstep(-s, s, d)) * mix(1.0, 0.74, h) * (1.0 - 0.8 * smoothstep(0.7, 0.97, -fogR.x)) * (1.0 - airAt(eye, vWP)); o = vec4(mix(vec3(1.0), col, a), 1.0); return; }  // thick air: hardly any shadow
  if (special == 3) { vec3 s = abs(vWP - shelterAt) - shelterHalf; if (max(s.x, max(s.y, s.z)) < 0.0) discard; o = vec4(mix(col, fogCol, 0.6 * airAt(eye, vWP)), opacity * smoothstep(glowAt.x, glowAt.x * 2.0 + 0.1, dist) * (1.0 - smoothstep(glowAt.y * 0.6, glowAt.y, dist))); return; }  // dust, rain, snow: gone near the lens and far off, and never inside the shelter
  if (special == 1) { if (t.a < 0.04) discard; float lit = sunShadow(vWP, sunDir * 0.5); vec3 c = tc * mix(castCol, vec3(1.0), lit) * mulCol; c += c * glowCol * smoothstep(glowAt.z, 0.0, distance(vUv, glowAt.xy)) * glowAt.w; c = mix(c, fogCol, airAt(eye, vWP) * mix(fogK, 1.0, smoothstep(0.7, 0.95, -fogR.x))); o = vec4(c, t.a * opacity); return; }
  float a = t.a * opacity; if (alphaTest > 0.0 && t.a < alphaTest) discard;
  vec3 N = normalize(vWN), V = normalize(eye - vWP); if (!gl_FrontFacing) N = -N; vec3 c = col * vCol * tc, glow = vec3(0.0), an = abs(normalize(vPN)); vec2 q = an.y > 0.6 ? vPP.xz : (an.x > an.z ? vPP.zy : vPP.xy); q -= off; gW = max(fwidth(q.x), fwidth(q.y));
  pattern(c, q, an, glow); if (grime > 0.0) { float st = vn(vec2(q.x * 5.0, q.y * 0.35)) * vn(vec2(q.x * 17.0, 3.0)); c *= 1.0 - grime * smoothstep(0.25, 0.7, st); }
  if (duo > 0.0) c *= mix(1.0 - duo, 1.0, smoothstep(-0.1, 0.12, (vWP.y - eye.y) / dist));
  if (bump > 0.0) { vec2 b = q * bumpScale; float x = vn(b), y = vn(b + vec2(0.35, 0.0)), z = vn(b + vec2(0.0, 0.35)); vec3 g = an.y > 0.6 ? vec3(x - y, 0.0, x - z) : an.x > an.z ? vec3(0.0, x - z, x - y) : vec3(x - y, x - z, 0.0); N = normalize(N + g * bump * (1.0 - smoothstep(0.3, 1.2, gW * bumpScale))); }
  vec3 r; if (unlit) r = c; else {
    float nl = max(dot(N, sunDir), 0.0), nv = max(dot(N, V), 1e-3), sh = nl > 0.0 && dot(sunK, sunK) > 0.0 ? sunShadow(vWP, N) : 0.0; vec3 E = side + (up - side) * max(N.y, 0.0) + (low - side) * max(-N.y, 0.0); vec3 dif = c * (1.0 - metal), F0 = mix(vec3(0.04) * spec, c, metal);
    r = dif * (E + sunK * nl * sh);
    for (int i = 0; i < int(lampN); i++) { vec3 L = lampP[i].xyz - vWP; float d = length(L); L /= d; float k = lampP[i].w, w = clamp(1.0 - pow(d / k, 4.0), 0.0, 1.0); r += dif * lampC[i].rgb * max(dot(N, L), 0.0) * pow(max(d, 0.05), -1.8) * w * w; }
    if ((spec > 0.0 || metal > 0.0) && nl > 0.0) { vec3 H = normalize(V + sunDir); float al = max(rough * rough, 0.003), a2 = al * al, nh = max(dot(N, H), 0.0), vh = max(dot(V, H), 0.0), D = a2 / (3.14159 * pow(nh * nh * (a2 - 1.0) + 1.0, 2.0)), G = 0.5 / max(nl * sqrt(nv * nv * (1.0 - a2) + a2) + nv * sqrt(nl * nl * (1.0 - a2) + a2), 1e-4); r += 3.14159 * sunK * nl * sh * D * G * (F0 + (1.0 - F0) * pow(1.0 - vh, 5.0) * spec); }
    if (env > 0.0) { float f = pow(1.0 - nv, 4.0), k = env * mix(0.28, 1.0, f); vec3 e = around(reflect(-V, N)); if (metal > 0.0) e *= mix(vec3(1.0), c * 1.3, metal); if (opaque) r = r * (1.0 - k * 0.6) + e * k; else { float na = a + (1.0 - a) * k; r = (r * a + e * k) / max(na, 1e-3); a = na; } }
    r += sheen * pow(1.0 - nv, 3.0); }
  r += glow + emitCol * emit * (hasMap ? tc : vec3(1.0)); if (foggy) r = mix(r, fogCol, airAt(eye, vWP));
  o = vec4(r, opaque ? 0.0 : a); }
)";
inline const char* DEPTH_VS = GLV R"(
layout(location = 0) in vec3 p; layout(location = 2) in vec2 uv; layout(location = 3) in mat4 inst; uniform mat4 M, VP; uniform bool isInst; out vec2 vUv; void main(){ vUv = uv; gl_Position = VP * (isInst ? M * inst : M) * vec4(p, 1.0); }
)";
inline const char* DEPTH_FS = GLV R"(
in vec2 vUv; uniform sampler2D map; uniform float alphaTest; void main(){ if (alphaTest > 0.0 && texture(map, vec2(vUv.x, 1.0 - vUv.y)).a < alphaTest) discard; }
)";
// ------------------------------------------------------------------ sky
inline const char* QUAD_VS = GLV R"(
out vec2 vUv; uniform float z; void main(){ vec2 p = vec2(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0); vUv = p * 0.5 + 0.5; gl_Position = vec4(p, z, 1.0); }
)";
inline const char* SKY_FS = R"(
in vec2 vUv; out vec4 o; uniform mat4 invVP; uniform vec3 eye;
void main(){ vec4 h = invVP * vec4(vUv * 2.0 - 1.0, 1.0, 1.0); vec3 v = normalize(h.xyz / h.w - eye); float y = clamp(v.y, 0.0, 1.0); vec3 k = skyGrad(y);
  if (clouds > 0.0 && v.y > 0.02) { // soft blurred banks: noise in 3D along the view direction, so nothing stretches and there is no seam
    vec3 p = vec3(v.x, v.y * 3.4, v.z) * 2.9 + vec3(3.7 + skyT * 0.006, 1.9, 8.2); float wv = vn3(p * 1.3 + 4.0), f = vn3(p + wv * 0.9) * 0.55 + vn3(p * 2.1 + wv + 7.0) * 0.28 + vn3(p * 4.3 + 2.0) * 0.12 + vn3(p * 9.0) * 0.05; float m = smoothstep(0.60 - clouds * 0.24, 0.90 - clouds * 0.16, f) * smoothstep(0.02, 0.26, v.y); vec3 w = mix(mix(vec3(0.86, 0.92, 1.0), sunCol, 0.12), skyA * 0.75 + 0.02, dark); k = mix(k, w * mix(0.86, 1.0, smoothstep(0.6, 0.95, f)), m * mix(0.5, 0.85, dark) * (stars > 0.0 ? 0.3 : 1.0)); }
  if (bank.w > 0.0) { vec3 e = v - bank.xyz, r = normalize(cross(bank.xyz, vec3(0.0, 1.0, 0.001))), q = cross(r, bank.xyz); vec2 p = vec2(dot(e, r) * 1.5, dot(e, q)); float f = fb(p * 3.4 + 4.0), m = smoothstep(0.62, 0.0, length(p) + (f - 0.5) * 0.9); k = mix(k, vec3(0.93, 0.94, 1.0), m * bank.w); }
  if (stars > 0.0) { vec2 q = v.xy / max(0.2, abs(v.z) + 0.3) * 60.0; float s = h21(floor(q)); k += stars * step(0.985, s) * smoothstep(0.35, 0.0, length(fract(q) - 0.5)) * vec3(0.9, 0.95, 1.2) * (0.5 + s * 0.5); }
  if (moon > 0.0) { float m = dot(v, moonDir); k = mix(k, vec3(1.7, 1.75, 1.9), smoothstep(0.9986, 0.9989, m)); k += vec3(0.25, 0.32, 0.55) * pow(max(m, 0.0), 260.0) * 0.8; }
  k += sunCol * pow(max(dot(v, sunDir), 0.0), 40.0) * (stars > 0.0 ? 0.0 : 0.16);
  if (mistR.w > 0.0) k = mix(k, fogCol, max(mistR.w * exp(-y * mix(7.0, 0.1, mistR.w)), 0.0)); if (mistR.x > 0.0) k = mix(k, fogCol, lowFog(eye, eye + v * min(400.0, mistR.z * 6.0 / max(y, 0.001)))); o = vec4(k, 1.0); }
)";
// ------------------------------------------------------------------ picture finishing
inline const char* LIN = R"(uniform float near, far; float iz(sampler2D t, vec2 u){ float d = texture(t, u).r; return (far - d * (far - near)) / (near * far); }
)";
inline const char* AO_FS = R"(
in vec2 vUv; out vec4 o; uniform sampler2D tD; uniform vec2 px; uniform float fov;
float gather(float c, float gx, float gy, float metres, float maxR, float phi){ float R = clamp(metres * fov * c, 3.0 * px.y, maxR), s0 = 0.0; for (int i = 0; i < 16; i++) { vec2 v = vogel(i, 16.0, phi); vec2 d = vec2(v.x * px.x / px.y, v.y) * R; float e = c + gx * d.x / px.x + gy * d.y / px.y, s = iz(tD, vUv + d); float zz = (1.0 / max(e, 1e-5) - 1.0 / max(s, 1e-5)) / metres; s0 += smoothstep(0.12, 0.9, zz) * (1.0 - smoothstep(2.2, 5.0, zz)); } return s0 / 16.0; }
void main(){ float c = iz(tD, vUv), z = 1.0 / c; if (z > far * 0.9) { o = vec4(1.0); return; } float gx = (iz(tD, vUv + vec2(px.x, 0.0)) - iz(tD, vUv - vec2(px.x, 0.0))) * 0.5, gy = (iz(tD, vUv + vec2(0.0, px.y)) - iz(tD, vUv - vec2(0.0, px.y))) * 0.5;
  float phi = ign(gl_FragCoord.xy) * 6.2831; float a = gather(c, gx, gy, 0.16, 0.045, phi), b = gather(c, gx, gy, 0.6, 0.11, phi + 1.7); o = vec4(vec3(mix(clamp(1.0 - a * 0.75 - b * 0.42, 0.0, 1.0), 1.0, smoothstep(14.0, 32.0, z))), 1.0); }  // far off the depth is too coarse for it: it drew a dark band along the horizon
)";
inline const char* AOB_FS = R"(
in vec2 vUv; out vec4 o; uniform sampler2D t, tD; uniform vec2 dir; void main(){ float c = iz(tD, vUv), s = 0.0, w = 0.0; for (int i = -4; i <= 4; i++) { vec2 u = vUv + dir * float(i); float k = exp(-float(i * i) * 0.10) * step(abs(iz(tD, u) / c - 1.0), 0.05); s += texture(t, u).r * k; w += k; } o = vec4(vec3(s / max(w, 1e-4)), 1.0); }
)";
inline const char* PRE_FS = GLV R"(
in vec2 vUv; out vec4 o; uniform sampler2D t; uniform float expo, thr; void main(){ vec4 k = texture(t, vUv); vec3 c = min(k.rgb * expo, vec3(9.0)) * (1.0 - clamp(k.a, 0.0, 1.0)); float m = max(c.r, max(c.g, c.b)); o = vec4(c * max(m - thr, 0.0) / max(m, 1e-4), 1.0); }
)";
inline const char* BLUR_FS = GLV R"(
in vec2 vUv; out vec4 o; uniform sampler2D t; uniform vec2 dir; void main(){ vec3 c = texture(t, vUv).rgb * 0.227027; c += (texture(t, vUv + dir * 1.384615).rgb + texture(t, vUv - dir * 1.384615).rgb) * 0.316216; c += (texture(t, vUv + dir * 3.230769).rgb + texture(t, vUv - dir * 3.230769).rgb) * 0.070270; o = vec4(c, 1.0); }
)";
inline const char* FINAL_FS = R"(
in vec2 vUv; out vec4 o; uniform sampler2D t, tD, tAO, b1, b2, b3, tCap; uniform vec4 capR; uniform vec3 airK; uniform float capOn, soft, expo, sat, bloomK, vig, inkK, fade, flash, lift, aoK; uniform vec2 px, shade; uniform vec3 inkCol, aoCol;
vec3 enc(vec3 c){ return mix(c * 12.92, 1.055 * pow(max(c, 0.0), vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c)); }
vec3 aces(vec3 c){ c /= 0.6; c = vec3(dot(c, vec3(0.59719, 0.35458, 0.04823)), dot(c, vec3(0.07600, 0.90834, 0.01566)), dot(c, vec3(0.02840, 0.13383, 0.83777))); c = (c * (c + 0.0245786) - 0.000090537) / (c * (0.983729 * c + 0.4329510) + 0.238081); return clamp(vec3(dot(c, vec3(1.60475, -0.53108, -0.07367)), dot(c, vec3(-0.10208, 1.10813, -0.00605)), dot(c, vec3(-0.00327, -0.07276, 1.07602))), 0.0, 1.0); }
vec3 one(vec2 p){ vec4 k = texture(t, p); float card = clamp(k.a, 0.0, 1.0); vec3 c = k.rgb; float ao = mix(1.0, texture(tAO, p).r, aoK); c *= mix(vec3(1.0), mix(aoCol, vec3(1.0), ao), 1.0 - card);
  float z = iz(tD, p), l = iz(tD, p - vec2(px.x, 0.0)), r = iz(tD, p + vec2(px.x, 0.0)), u = iz(tD, p + vec2(0.0, px.y)), d = iz(tD, p - vec2(0.0, px.y)); float e = max(l + r - 2.0 * z, u + d - 2.0 * z) / max(z, 1e-5);  // > 0 on the far side of an edge
  vec2 toNear = vec2(r - l, u - d); float side = dot(-toNear / max(length(toNear), 1e-9), shade);  // which side of the nearer thing this edge is on: 1 = in the shade, -1 = toward the sun
  float lit2 = iz(tD, p - shade * px * 2.0), far2 = iz(tD, p + shade * px * 2.0), e2 = lit2 > far2 ? (lit2 + far2 - 2.0 * z) / max(z, 1e-5) : 0.0;  // and a second row of ink on the shade side only
  float ink = max(smoothstep(0.012, 0.05, e) * mix(0.34, 1.0, smoothstep(-0.6, 0.5, side)), smoothstep(0.03, 0.09, e2) * 0.9) * inkK * (1.0 - smoothstep(18.0, 60.0, 1.0 / max(z, 1e-5))) * (1.0 - airK.x * (1.0 - exp(-max(1.0 / max(z, 1e-5) - airK.z, 0.0) / airK.y))); float nb = max(max(texture(t, p - vec2(px.x, 0.0)).a, texture(t, p + vec2(px.x, 0.0)).a), max(texture(t, p + vec2(0.0, px.y)).a, texture(t, p - vec2(0.0, px.y)).a)); ink *= 1.0 - clamp(max(card, nb) * 30.0, 0.0, 1.0); c = mix(c, inkCol, ink);
  vec3 bl = texture(b1, p).rgb + texture(b2, p).rgb * 0.7 + texture(b3, p).rgb * 0.7; vec3 s = aces(c * expo); float Y = dot(s, vec3(0.2126, 0.7152, 0.0722)); s = clamp(mix(vec3(Y), s, sat), 0.0, 1.0);
  c = mix(s, c, card); c = 1.0 - (1.0 - clamp(c, 0.0, 1.0)) * exp(-bl * bloomK * mix(1.0, 0.45, card)); return enc(clamp(c, 0.0, 1.0)); }
void main(){ vec2 h = px * (0.25 + soft * smoothstep(20.0, 110.0, 1.0 / max(iz(tD, vUv), 1e-5)));  // far things a touch softer
  vec3 c = 0.25 * (one(vUv + h) + one(vUv - h) + one(vUv + vec2(h.x, -h.y)) + one(vUv + vec2(-h.x, h.y))); c += lift * pow(1.0 - c, vec3(7.0)); vec2 q = vUv - 0.5; c *= 1.0 - vig * smoothstep(0.25, 0.75, dot(q, q) * 1.6); c = mix(c, vec3(1.0), flash); c *= fade;
  if (capOn > 0.5 && vUv.y >= capR.y && vUv.y <= capR.w) { vec4 g = texture(tCap, vec2(vUv.x, 1.0 - (vUv.y - capR.y) / (capR.w - capR.y))); c = c * (1.0 - g.a) + g.rgb; } o = vec4(c, 1.0); }
)";
}  // namespace rk::glsl
