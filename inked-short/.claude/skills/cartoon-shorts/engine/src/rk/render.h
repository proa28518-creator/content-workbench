// Renderer: scene at 2x size with 4x multisampling in half float -> soft contact shading -> ink on depth edges -> bloom -> film curve -> caption.
// No motion blur: the look is tack sharp even in whip moves.
#pragma once
#include "scene.h"
namespace rk {
struct RenderOpt { int w = 1080, h = 1920; double scale = 2; int msaa = 4; int shadow = 4096; };
struct RenderStats { double prepMs = 0, drawMs = 0; long tris = 0; int calls = 0; };
class Renderer {
 public:
  explicit Renderer(RenderOpt o = {}); ~Renderer();
  /** Draws the world at time t. pixels: RGBA, bottom row first. */
  void render(World& w, double t, const std::string& caption, std::vector<uint8_t>& pixels);
  RenderStats stats; std::string gpu; RenderOpt opt;
 private:
  struct Impl; std::unique_ptr<Impl> I;
};
}  // namespace rk
