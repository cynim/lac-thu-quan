#pragma once

#include <cstdint>
#include <memory>

class GfxRenderer;

// "Trúc dưới trăng": the picture laid over the page when the reader sleeps with
// Quick Resume. Drawn at the panel's own pixels, in portrait, never scaled:
// four levels on the Xteink readers, fifteen on the 16-level panel.
class SleepBambooArt {
 public:
  explicit SleepBambooArt(GfxRenderer& renderer) : renderer(renderer) {}

  // Draw into the frame buffer in the renderer's current mode. In black and
  // white, `grayAsBlack` prepares the base that the gray masks then lighten;
  // without it gray falls to the nearer of black and white. False when there is
  // no memory for the decoder.
  bool draw(bool grayAsBlack);
  // The page as it was under the gray pixels, inverted. The frame kept for the
  // wake has to differ from the page there: a gray pixel that is saved as the
  // page's own color would not be driven, and would stay gray on the page.
  void markGrayForRedraw();

 private:
  enum class Pass : uint8_t { Draw, DrawGrayAsBlack, Mark };
  bool decode(Pass pass);

  GfxRenderer& renderer;
  std::unique_ptr<uint8_t[]> underGray;  // one bit a gray pixel, set = black page
  bool underSaved = false;
};
