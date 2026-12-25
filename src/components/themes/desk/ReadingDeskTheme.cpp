#include "ReadingDeskTheme.h"

#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "RecentBooksStore.h"
#include "activities/reader/BookReadingStats.h"
#include "components/TouchRegistry.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {
constexpr int kSide = 20;
constexpr int kGap = 14;
constexpr int kSmallGap = 12;
constexpr int kButtonHeight = 44;
constexpr int kBarHeight = 8;
constexpr int kMaxCoverHeight = 318;
constexpr int kSelectionPad = 5;

std::array<float, ReadingDeskTheme::kBookCount> bookProgress{-1.0f, -1.0f, -1.0f, -1.0f, -1.0f};
uint32_t bookSecondsLeft = 0;

void drawBar(const GfxRenderer& renderer, const int x, const int y, const int width, const float percent) {
  renderer.drawRect(x, y, width, kBarHeight, true);
  const int filled = static_cast<int>(static_cast<float>(width) * std::clamp(percent, 0.0f, 100.0f) / 100.0f);
  if (filled > 0) renderer.fillRect(x, y, filled, kBarHeight, true);
}

// The thumbnail is made at exactly this size, so nothing is scaled here. A book
// whose thumbnail does not exist yet shows its title instead of an empty box.
void drawCover(const GfxRenderer& renderer, const Rect& rect, const RecentBook& book, const int titleFont) {
  bool drawn = false;
  if (!book.coverBmpPath.empty()) {
    const std::string path = UITheme::getCoverThumbPath(book.coverBmpPath, rect.width, rect.height, false);
    HalFile file;
    if (Storage.exists(path.c_str()) && Storage.openFileForRead("HOME", path, file)) {
      Bitmap bitmap(file);
      if (bitmap.parseHeaders() == BmpReaderError::Ok) {
        renderer.drawBitmap(bitmap, rect.x, rect.y, rect.width, rect.height);
        drawn = true;
      }
      file.close();
    }
  }
  renderer.drawRect(rect.x, rect.y, rect.width, rect.height, true);
  if (drawn) return;

  const int font = renderer.filenameFontId(titleFont);
  const int lineHeight = renderer.getLineHeight(font);
  const auto lines = renderer.wrappedText(font, book.title.c_str(), rect.width - 12, 4);
  int y = rect.y + (rect.height - static_cast<int>(lines.size()) * lineHeight) / 2;
  for (const auto& line : lines) {
    renderer.drawText(font, rect.x + (rect.width - renderer.getTextWidth(font, line.c_str())) / 2, y, line.c_str());
    y += lineHeight;
  }
}

int drawLines(const GfxRenderer& renderer, const int font, const Rect& box, int y, const char* text, const int maxLines,
              const EpdFontFamily::Style style = EpdFontFamily::REGULAR) {
  const int lineHeight = renderer.getLineHeight(font);
  const int room = std::min(maxLines, (box.y + box.height - y) / lineHeight);
  if (room <= 0 || text == nullptr || *text == '\0') return y;
  for (const auto& line : renderer.wrappedText(font, text, box.width, room, style)) {
    renderer.drawText(font, box.x, y, line.c_str(), true, style);
    y += lineHeight;
  }
  return y;
}
}  // namespace

void ReadingDeskTheme::setProgress(const std::array<float, kBookCount>& percent, const uint32_t secondsLeft) {
  bookProgress = percent;
  bookSecondsLeft = secondsLeft;
}

ReadingDeskTheme::Layout ReadingDeskTheme::layoutFor(const GfxRenderer& renderer) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const auto safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  const int top = metrics.homeTopPadding + UITheme::getHeaderRect(renderer, 0).y - metrics.topPadding;
  const int bottom = LyraCarouselTheme::buttonMenuTouchRect(renderer, 1).y;

  Layout out;
  out.area = Rect{safe.x, top, safe.width, std::max(0, bottom - top)};
  const int left = safe.x + kSide;
  const int width = safe.width - 2 * kSide;
  const int labelHeight = renderer.getLineHeight(UI_10_FONT_ID);
  const int smallWidth = (width - (kSmallCount - 1) * kSmallGap) / kSmallCount;
  const int smallHeight = smallWidth * 3 / 2;
  const int below = kGap + kButtonHeight + kGap + labelHeight + kSelectionPad + smallHeight + 6 + kBarHeight + 4;
  const int coverHeight =
      std::max(60, std::min({kMaxCoverHeight, out.area.height - kSelectionPad - below, width * 45 / 100 * 3 / 2}));

  out.cover = Rect{left, top + kSelectionPad, coverHeight * 2 / 3, coverHeight};
  const int textX = left + out.cover.width + 16;
  out.text = Rect{textX, out.cover.y, left + width - textX, coverHeight};
  out.button = Rect{left, out.cover.y + coverHeight + kGap, width, kButtonHeight};
  out.recentLabelY = out.button.y + kButtonHeight + kGap;
  const int smallY = out.recentLabelY + labelHeight + kSelectionPad;
  for (int i = 0; i < kSmallCount; ++i) {
    out.small[i] = Rect{left + i * (smallWidth + kSmallGap), smallY, smallWidth, smallHeight};
  }
  return out;
}

void ReadingDeskTheme::drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                                           int selectorIndex, bool& coverRendered, bool& coverBufferStored,
                                           bool& /*bufferRestored*/, const std::function<bool()>& storeCoverBuffer,
                                           const BookReadingStats* /*stats*/, float /*progressPercent*/,
                                           const GlobalReadingStats* /*globalStats*/,
                                           const char* currentChapterTitle) const {
  if (recentBooks.empty()) {
    drawEmptyRecents(renderer, rect);
    return;
  }
  const Layout layout = layoutFor(renderer);
  const int count = std::min(static_cast<int>(recentBooks.size()), kBookCount);

  // Artwork: read from the SD card once, then restored from RAM while moving
  // the selection (when the snapshot fits).
  if (!coverRendered) {
    drawCover(renderer, layout.cover, recentBooks[0], UI_12_FONT_ID);
    for (int i = 1; i < count; ++i) drawCover(renderer, layout.small[i - 1], recentBooks[i], SMALL_FONT_ID);
    coverBufferStored = storeCoverBuffer();
    coverRendered = coverBufferStored;
  }

  const RecentBook& book = recentBooks[0];
  const Rect& text = layout.text;
  const float progress = bookProgress[0];

  // Bottom block first, so a long title gives way to it.
  int textBottom = text.y + text.height;
  if (progress >= 0.0f) {
    char label[16];
    snprintf(label, sizeof(label), "%.0f%%", std::clamp(progress, 0.0f, 100.0f));
    drawBar(renderer, text.x, textBottom - kBarHeight, text.width, progress);
    textBottom -= kBarHeight + 4 + renderer.getLineHeight(UI_12_FONT_ID);
    renderer.drawText(UI_12_FONT_ID, text.x, textBottom, label, true, EpdFontFamily::BOLD);
  }
  if (bookSecondsLeft > 0) {
    char duration[32];
    char label[80];
    BookReadingStats::formatDuration(bookSecondsLeft, duration, sizeof(duration));
    snprintf(label, sizeof(label), "%s %s", tr(STR_TIME_LEFT_SHORT), duration);
    textBottom -= renderer.getLineHeight(UI_10_FONT_ID) + 2;
    const auto fitted = renderer.truncatedText(UI_10_FONT_ID, label, text.width);
    renderer.drawText(UI_10_FONT_ID, text.x, textBottom, fitted.c_str());
  }

  const Rect upper{text.x, text.y, text.width, std::max(0, textBottom - 6 - text.y)};
  int y = drawLines(renderer, renderer.filenameFontId(UI_12_FONT_ID), upper, upper.y, book.title.c_str(), 4,
                    EpdFontFamily::BOLD);
  y = drawLines(renderer, renderer.filenameFontId(UI_10_FONT_ID), upper, y + 4, book.author.c_str(), 2);
  drawLines(renderer, renderer.filenameFontId(UI_10_FONT_ID), upper, y + 12, currentChapterTitle, 3);

  // Continue reading: the current book's selection mark.
  const Rect& button = layout.button;
  const bool currentSelected = selectorIndex == 0;
  if (currentSelected) {
    renderer.fillRoundedRect(button.x, button.y, button.width, button.height, 8, Color::Black);
  } else {
    renderer.drawRoundedRect(button.x, button.y, button.width, button.height, 1, 8, true);
  }
  const char* action = tr(STR_CONTINUE_READING);
  renderer.drawText(UI_12_FONT_ID,
                    button.x + (button.width - renderer.getTextWidth(UI_12_FONT_ID, action, EpdFontFamily::BOLD)) / 2,
                    button.y + (button.height - renderer.getLineHeight(UI_12_FONT_ID)) / 2, action, !currentSelected,
                    EpdFontFamily::BOLD);
  TouchRegistry::getInstance().add(
      Rect{layout.area.x, layout.cover.y, layout.area.width, button.y + button.height - layout.cover.y}, 0,
      TouchRegistry::Cover);

  if (count < 2) return;
  renderer.drawText(UI_10_FONT_ID, layout.cover.x, layout.recentLabelY, tr(STR_LIBRARY_RECENTLY_OPENED));
  for (int i = 1; i < count; ++i) {
    const Rect& small = layout.small[i - 1];
    if (bookProgress[i] >= 0.0f)
      drawBar(renderer, small.x, small.y + small.height + 6, small.width, bookProgress[i]);
    if (selectorIndex == i) {
      for (int inset = 1; inset <= 4; ++inset) {
        renderer.drawRect(small.x - inset, small.y - inset, small.width + 2 * inset, small.height + 2 * inset, true);
      }
    }
    TouchRegistry::getInstance().add(Rect{small.x, small.y, small.width, small.height + 6 + kBarHeight}, i,
                                     TouchRegistry::Cover);
  }
}

void ReadingDeskTheme::drawButtonMenu(GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex,
                                      const std::function<const char*(int index)>& buttonLabel,
                                      const std::function<UIIcon(int index)>& rowIcon) const {
  // The icon row of the carousel home, which anchors itself to the screen bottom.
  LyraCarouselTheme().drawButtonMenu(renderer, rect, buttonCount, selectedIndex, buttonLabel, rowIcon);
}
