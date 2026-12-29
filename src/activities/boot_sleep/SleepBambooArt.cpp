#include "SleepBambooArt.h"

#include <BitmapHelpers.h>
#include <GfxRenderer.h>
#include <InflateReader.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>
#include <cstring>

#if CROSSPOINT_GRAY_UI
#include "images/SleepBambooGray16.h"
#else
#include "images/SleepBamboo.h"
#endif

namespace {
using namespace sleepbamboo;

struct Decoder {
  static constexpr size_t WINDOW = 1024;
  InflateReader reader;
  uint8_t window[WINDOW];
  uint8_t row[kWidth / 2];
};
}  // namespace

bool SleepBambooArt::draw(const bool grayAsBlack) { return decode(grayAsBlack ? Pass::DrawGrayAsBlack : Pass::Draw); }

void SleepBambooArt::markGrayForRedraw() {
  if (underSaved) decode(Pass::Mark);
}

bool SleepBambooArt::decode(const Pass pass) {
  auto decoder = makeUniqueNoThrow<Decoder>();
  if (!decoder) {
    LOG_ERR("SLP", "No memory for the sleep picture");
    return false;
  }
  decoder->reader.initWithWindow(decoder->window, Decoder::WINDOW);
  decoder->reader.setSource(kData, sizeof(kData));

  const auto mode = renderer.getRenderMode();
  const bool bw = mode == GfxRenderer::BW;
  // Taken once: a second drawing finds the picture itself in the frame buffer.
  const bool saveUnder = bw && pass != Pass::Mark && !underSaved;
  if (saveUnder) underGray = makeUniqueNoThrow<uint8_t[]>((kGrayPixels + 7) / 8);
  if (saveUnder && underGray) std::memset(underGray.get(), 0, (kGrayPixels + 7) / 8);

  // The picture is portrait. A page read sideways lies under it as it is.
  const auto savedOrientation = renderer.getOrientation();
  if (savedOrientation != GfxRenderer::PortraitInverted) renderer.setOrientation(GfxRenderer::Portrait);
  const GfxRenderer::PhysicalScope physical(renderer);
  // The clump stands on the bottom left corner of any panel.
  const int top = renderer.getScreenHeight() - kHeight;
  int gray = 0;
  bool complete = true;
  for (int y = 0; y < kHeight; ++y) {
    if (!decoder->reader.read(decoder->row, sizeof(decoder->row))) {
      LOG_ERR("SLP", "Sleep picture ends at row %d", y);
      complete = false;
      break;
    }
    for (int x = 0; x < kWidth; ++x) {
      const uint8_t packed = decoder->row[x / 2];
      const uint8_t level = x % 2 == 0 ? packed >> 4 : packed & 0x0F;
      if (level == kClear) {
        if (packed == (kClear << 4 | kClear)) x |= 1;
        continue;
      }
      const int py = top + y;
      const bool isGray = level > 0 && level < kWhite;
      const int index = isGray ? gray++ : 0;
      if (py < 0) continue;
      if (pass == Pass::Mark) {
        if (isGray) renderer.drawPixel(x, py, !(underGray[index / 8] & (1 << (index % 8))));
      } else if (!bw) {
        const auto pixel = grayPlanePixel(level, mode == GfxRenderer::GRAYSCALE_MSB, renderer.grayPlanesAreAbsolute());
        if (pixel.write) renderer.drawPixel(x, py, pixel.black);
      } else {
        if (isGray && saveUnder && underGray && renderer.isPixelBlack(x, py)) underGray[index / 8] |= 1 << (index % 8);
        const bool black = pass == Pass::DrawGrayAsBlack ? level < kWhite : level * 2 < kWhite;
        renderer.drawPixel(x, py, black);
#if CROSSPOINT_GRAY_UI
        if (renderer.isGrayFrame()) renderer.setGrayPixel(x, py, 15 - (level * 15 + kWhite / 2) / kWhite);
#endif
      }
    }
  }
  if (saveUnder) underSaved = underGray != nullptr;
  renderer.setOrientation(savedOrientation);
  return complete;
}
