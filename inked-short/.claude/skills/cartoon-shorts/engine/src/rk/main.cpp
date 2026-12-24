// engine list | still <scene> <t,t,...> <out_%04d.png> [--half] | video <scene> <out.mp4> [--half] [--from s] [--to s] [--fps 30] [--crf 14] [--bench file.json] [--shot name] | shots <scene>
// Times can be given inside a shot: engine still launch smirk:0.4,panel:1.2 out_%04d.png
#include "render.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <sstream>
using namespace rk;
static std::string captionAt(const Film& f, double t) { for (size_t k = f.captions.size(); k-- > 0;) if (t >= f.captions[k].from - 1e-6) return t < f.captions[k].to ? f.captions[k].text : ""; return ""; }
static Cut cutOf(const Film& f, const std::string& name) { for (auto& c : f.cuts) if (c.name == name) return c; if (f.cuts.empty() && name == "film") return {"film", f.from, f.to, 1};  // one unbroken take
  fprintf(stderr, "this film has no shot called %s\n", name.c_str()); exit(1); }
/** "1.5" = second of the film, "smirk:0.4" = 0.4 on that shot's own clock. */
static double timeOf(const Film& f, const std::string& s) { size_t k = s.find(':'); if (k == std::string::npos) return std::stod(s); Cut c = cutOf(f, s.substr(0, k)); return c.from + std::stod(s.substr(k + 1)) / c.speed; }
#ifdef _WIN32
static FILE* openPipe(const char* cmd) { return _popen(cmd, "wb"); }   // b: picture data, no line endings to translate
static int closePipe(FILE* p) { return _pclose(p); }
static std::string shellPath(const std::string& s) { return "\"" + s + "\""; }
#else
static FILE* openPipe(const char* cmd) { return popen(cmd, "w"); }
static int closePipe(FILE* p) { return pclose(p); }
/** A path for the shell, safe with spaces and apostrophes. */
static std::string shellPath(const std::string& s) { std::string q = "'"; for (char c : s) q += c == '\'' ? "'\\''" : std::string(1, c); return q + "'"; }
#endif
static int run(int n, char** a) {
  std::vector<std::string> pos; std::map<std::string, std::string> op; for (int k = 1; k < n; k++) { std::string s = a[k]; if (s.rfind("--", 0) == 0) { if (s == "--half" || s == "--draft") op[s] = "1"; else if (k + 1 < n) op[s] = a[++k]; } else pos.push_back(s); }
  if (pos.empty() || pos[0] == "list") { printf("scenes:\n"); for (auto& s : scenes()) printf("  %s\n", s.first.c_str()); printf("usage: engine still <scene> 0,1.5 out/%%04d.png | engine video <scene> out/film.mp4\n"); return 0; }
  if (pos[0] == "shots" && pos.size() > 1 && scenes().count(pos[1])) { Film f = scenes()[pos[1]](); for (auto& c : f.cuts) printf("%s %.3f %.3f %g\n", c.name.c_str(), c.from, c.to, c.speed); if (f.cuts.empty()) printf("film %.3f %.3f 1\n", f.from, f.to); return 0; }
  if (pos.size() < 3 || !scenes().count(pos[1])) { fprintf(stderr, "no scene called %s (engine list shows them)\n", pos.size() > 1 ? pos[1].c_str() : "?"); return 1; }
  auto T0 = std::chrono::steady_clock::now(); auto since = [&](auto t) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); };
  RenderOpt ro; if (op.count("--half")) { ro.w = 540; ro.h = 960; } if (op.count("--draft")) { ro.scale = 1; } Film f = scenes()[pos[1]](); double build = since(T0); Renderer r(ro); auto pick = [&](double t) -> World& { return f.pick ? *f.pick(t) : *f.world; }; auto local = [&](double t) { return f.clock ? f.clock(t) : t; }; std::vector<uint8_t> px; fprintf(stderr, "%s | scene built in %.0f ms\n", r.gpu.c_str(), build);
  if (pos[0] == "still") { std::stringstream ss(pos[2]); std::string q; int k = 0; std::string out = pos.size() > 3 ? pos[3] : "out/tmp/still_%04d.png"; while (std::getline(ss, q, ',')) { double t = timeOf(f, q); r.render(pick(t), local(t), captionAt(f, t), px); char b[1000]; snprintf(b, sizeof b, out.c_str(), k++); if (!savePNG(b, ro.w, ro.h, px.data(), false, true)) { fprintf(stderr, "cannot write %s\n", b); return 1; } fprintf(stderr, "%s  t=%.3f  prep %.1f ms, draw %.1f ms, %ld triangles, %d calls\n", b, t, r.stats.prepMs, r.stats.drawMs, r.stats.tris, r.stats.calls); } return 0; }
  double fps = op.count("--fps") ? std::stod(op["--fps"]) : 30, from = op.count("--shot") ? cutOf(f, op["--shot"]).from : op.count("--from") ? std::stod(op["--from"]) : f.from, to = op.count("--shot") ? cutOf(f, op["--shot"]).to : op.count("--to") ? std::stod(op["--to"]) : f.to; int N = (int)std::lround((to - from) * fps); std::string crf = op.count("--crf") ? op["--crf"] : "14", audio = f.audio.empty() ? "" : " -i " + shellPath(f.audio) + " -c:a aac -b:a 192k -shortest";
  char cmd[2000]; snprintf(cmd, sizeof cmd, "ffmpeg -v error -y -f rawvideo -pix_fmt rgba -s %dx%d -r %g -i -%s -vf vflip,scale=out_color_matrix=bt709:out_range=tv -c:v libx264 -preset slow -crf %s -pix_fmt yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 -movflags +faststart %s", ro.w, ro.h, fps, audio.c_str(), crf.c_str(), shellPath(pos[2]).c_str());
  FILE* p = openPipe(cmd); if (!p) { fprintf(stderr, "ffmpeg not found\n"); return 1; } std::vector<double> prep, draw; auto t1 = std::chrono::steady_clock::now(); long tr = 0; int calls = 0;
  for (int k = 0; k < N; k++) { double t = from + k / fps; r.render(pick(t), local(t), captionAt(f, t), px); prep.push_back(r.stats.prepMs); draw.push_back(r.stats.drawMs); tr = std::max(tr, r.stats.tris); calls = std::max(calls, r.stats.calls); if (fwrite(px.data(), 1, px.size(), p) != px.size()) { fprintf(stderr, "ffmpeg stopped early\n"); return 1; } }
  double loop = since(t1); int rc = closePipe(p); double total = since(T0); auto mean = [](std::vector<double>& v) { double s = 0; for (double x : v) s += x; return v.empty() ? 0 : s / v.size(); };
  fprintf(stderr, "%d frames in %.1f s (%.1f frames/s; per frame: figures and scene %.1f ms, GPU and readback %.1f ms), whole run %.1f s, peak %ld triangles, %d draw calls -> %s\n", N, loop / 1000, N / (loop / 1000), mean(prep), mean(draw), total / 1000, tr, calls, pos[2].c_str());
  if (op.count("--bench")) { FILE* b = fopen(op["--bench"].c_str(), "w"); if (b) { fprintf(b, "{\"scene\": \"%s\", \"gpu\": \"%s\", \"size\": [%d, %d], \"supersampling\": %g, \"msaa\": %d, \"frames\": %d, \"scene_build_ms\": %.1f, \"prep_ms\": %.2f, \"draw_ms\": %.2f, \"loop_s\": %.2f, \"total_s\": %.2f, \"fps\": %.2f, \"peak_triangles\": %ld, \"peak_draw_calls\": %d}\n", pos[1].c_str(), r.gpu.c_str(), ro.w, ro.h, ro.scale, ro.msaa, N, build, mean(prep), mean(draw), loop / 1000, total / 1000, N / (loop / 1000), tr, calls); fclose(b); } } return rc ? 1 : 0;
}
int main(int n, char** a) { try { return run(n, a); } catch (const std::exception& e) { fprintf(stderr, "%s\n", e.what()); return 1; } }
