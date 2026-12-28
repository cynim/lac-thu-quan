#include "LogoCover.h"

#include <GfxRenderer.h>

#include <algorithm>
#include <string>

#include "components/themes/BaseTheme.h"
#include "fontIds.h"
#include "images/LogoLacThuQuan.h"

namespace {
// The stored seal is turned for the panel: one row per logical column, from
// the right, and a cleared bit is ink.
bool sealInk(const int x, const int y, const bool letters) {
  // The name under the character is unreadable on a small seal: plain ink.
  if (!letters && x >= 55 && x < 265 && y >= 236 && y < 275) return true;
  constexpr int kStride = kLogoLacThuQuanSize / 8;
  const int row = kLogoLacThuQuanSize - 1 - x;
  return (LogoLacThuQuan[row * kStride + (y >> 3)] & (0x80 >> (y & 7))) == 0;
}

void drawSeal(const GfxRenderer& renderer, const int left, const int top, const int size) {
  const bool letters = size * renderer.uiScale() >= 130;
#if CROSSPOINT_GRAY_UI
  // At the panel's own resolution, each pixel with its share of ink.
  int x = left, y = top, width = size, height = size;
  renderer.physicalRect(x, y, width, height);
  renderer.drawShape(x, y, width, height, [&](const int col, const int row) {
    const int x0 = col * kLogoLacThuQuanSize / width, x1 = std::max(x0 + 1, (col + 1) * kLogoLacThuQuanSize / width);
    const int y0 = row * kLogoLacThuQuanSize / height, y1 = std::max(y0 + 1, (row + 1) * kLogoLacThuQuanSize / height);
    int ink = 0;
    for (int sy = y0; sy < y1; ++sy) {
      for (int sx = x0; sx < x1; ++sx) ink += sealInk(sx, sy, letters);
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
        for (int sx = x0; sx < x1; ++sx) ink += sealInk(sx, sy, letters);
      }
      if (2 * ink >= (x1 - x0) * (y1 - y0)) renderer.drawPixel(left + x, top + y);
    }
  }
}
}  // namespace

void drawLogoCover(const GfxRenderer& renderer, const Rect& cover, const char* title, const bool border,
                   const char* author) {
  if (cover.width < 24 || cover.height < 24) return;
  renderer.fillRect(cover.x, cover.y, cover.width, cover.height, false);
  if (border) renderer.drawRect(cover.x, cover.y, cover.width, cover.height, true);

  const int cx = cover.x + cover.width / 2;
  if (title == nullptr || *title == '\0') {
    const int size = std::min({cover.width * 76 / 100, cover.height * 76 / 100, kLogoLacThuQuanSize});
    drawSeal(renderer, cx - size / 2, cover.y + (cover.height - size) / 2, size);
    return;
  }

  // Like the first page of a book: title, seal, author.
  const bool large = cover.width >= 180;
  const int pad = std::max(5, cover.width / 14);
  const int width = cover.width - 2 * pad;
  const int seal = std::min({width * (large ? 50 : 46) / 100, cover.height * 32 / 100, kLogoLacThuQuanSize});
  const int sealY = cover.y + (cover.height - seal) / 2 + (large ? cover.height / 30 : cover.height / 20);
  const auto centered = [&](const int font, const std::string& line, const int y, const EpdFontFamily::Style style) {
    renderer.drawText(font, cx - renderer.getTextWidth(font, line.c_str(), style) / 2, y, line.c_str(), true, style);
  };

  // The largest face that keeps the whole title above the seal.
  const int titleTop = cover.y + pad;
  const int fonts[] = {large ? UI_12_FONT_ID : UI_10_FONT_ID, UI_10_FONT_ID, SMALL_FONT_ID};
  for (const int uiFont : fonts) {
    const int font = renderer.filenameFontId(uiFont);
    const auto style = uiFont == SMALL_FONT_ID ? EpdFontFamily::REGULAR : EpdFontFamily::BOLD;
    const int lineHeight = renderer.getLineHeight(font);
    const int room = (sealY - 4 - titleTop) / lineHeight;
    if (room <= 0) continue;
    // One line more than fits tells whether a smaller face is needed.
    const auto lines = renderer.wrappedText(font, title, width, room + (uiFont != SMALL_FONT_ID), style);
    if (static_cast<int>(lines.size()) > room && uiFont != SMALL_FONT_ID) continue;
    const int count = std::min<int>(room, lines.size());
    int y = titleTop + (sealY - 4 - titleTop - count * lineHeight) / 2;
    for (int i = 0; i < count; ++i, y += lineHeight) centered(font, lines[i], y, style);
    break;
  }
  drawSeal(renderer, cx - seal / 2, sealY, seal);

  if (author == nullptr || *author == '\0') return;
  const int font = renderer.filenameFontId(large ? UI_10_FONT_ID : SMALL_FONT_ID);
  const int lineHeight = renderer.getLineHeight(font);
  const int bottom = cover.y + cover.height - pad;
  if (bottom - lineHeight < sealY + seal + 2) return;
  centered(font, renderer.truncatedText(font, author, width), bottom - lineHeight, EpdFontFamily::REGULAR);
}
