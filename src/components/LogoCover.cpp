#include "LogoCover.h"

#include <GfxRenderer.h>

#include <algorithm>

#include "components/themes/BaseTheme.h"
#include "fontIds.h"
#include "images/LogoLacThuQuan.h"

namespace {
// The stored seal is turned for the panel: one row per logical column, from
// the right, and a cleared bit is ink.
bool sealInk(const int x, const int y) {
  constexpr int kStride = kLogoLacThuQuanSize / 8;
  const int row = kLogoLacThuQuanSize - 1 - x;
  return (LogoLacThuQuan[row * kStride + (y >> 3)] & (0x80 >> (y & 7))) == 0;
}

void drawSeal(const GfxRenderer& renderer, const int left, const int top, const int size) {
#if CROSSPOINT_GRAY_UI
  // At the panel's own resolution, each pixel with its share of ink.
  int x = left, y = top, width = size, height = size;
  renderer.physicalRect(x, y, width, height);
  renderer.drawShape(x, y, width, height, [&](const int col, const int row) {
    const int x0 = col * kLogoLacThuQuanSize / width, x1 = std::max(x0 + 1, (col + 1) * kLogoLacThuQuanSize / width);
    const int y0 = row * kLogoLacThuQuanSize / height, y1 = std::max(y0 + 1, (row + 1) * kLogoLacThuQuanSize / height);
    int ink = 0;
    for (int sy = y0; sy < y1; ++sy) {
      for (int sx = x0; sx < x1; ++sx) ink += sealInk(sx, sy);
    }
    return 256 * ink / ((x1 - x0) * (y1 - y0));
  });
  return;
#endif
  for (int y = 0; y < size; ++y) {
    const int y0 = y * kLogoLacThuQuanSize / size;
    const int y1 = std::max(y0 + 1, (y + 1) * kLogoLacThuQuanSize / size);
    for (int x = 0; x < size; ++x) {
      const int x0 = x * kLogoLacThuQuanSize / size;
      const int x1 = std::max(x0 + 1, (x + 1) * kLogoLacThuQuanSize / size);
      int ink = 0;
      for (int sy = y0; sy < y1; ++sy) {
        for (int sx = x0; sx < x1; ++sx) ink += sealInk(sx, sy);
      }
      if (2 * ink >= (x1 - x0) * (y1 - y0)) renderer.drawPixel(left + x, top + y);
    }
  }
}
}  // namespace

void drawLogoCover(const GfxRenderer& renderer, const Rect& cover, const char* title, const bool border) {
  if (cover.width < 24 || cover.height < 24) return;
  renderer.fillRect(cover.x, cover.y, cover.width, cover.height, false);
  if (border) renderer.drawRect(cover.x, cover.y, cover.width, cover.height, true);

  const int size = std::min({cover.width * 76 / 100, cover.height * 76 / 100, kLogoLacThuQuanSize});
  const int left = cover.x + (cover.width - size) / 2;
  if (title == nullptr || *title == '\0') {
    drawSeal(renderer, left, cover.y + (cover.height - size) / 2, size);
    return;
  }
  const int font = renderer.filenameFontId(SMALL_FONT_ID);
  const int lineHeight = renderer.getLineHeight(font);
  const int room = std::clamp((cover.height - size - 18) / lineHeight, 0, 3);
  const auto lines = renderer.wrappedText(font, title, cover.width - 8, std::max(1, room));
  const int textHeight = room > 0 ? static_cast<int>(lines.size()) * lineHeight + 4 : 0;
  int y = cover.y + (cover.height - size - textHeight) / 2;
  drawSeal(renderer, left, y, size);
  if (room == 0) return;
  y += size + 4;
  for (const auto& line : lines) {
    renderer.drawText(font, cover.x + (cover.width - renderer.getTextWidth(font, line.c_str())) / 2, y, line.c_str());
    y += lineHeight;
  }
}
