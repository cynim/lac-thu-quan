#pragma once

#include <array>
#include <cstdint>

#include "components/themes/lyra/LyraCarouselTheme.h"

class GfxRenderer;

// Lac Thu Quan "Ban doc" (reading desk): the current book with its progress on
// top, four earlier books under it and an icon row at the bottom.
namespace ReadingDeskMetrics {
constexpr ThemeMetrics values = [] {
  ThemeMetrics v = LyraMetrics::values;
  v.homeTopPadding = 28;
  v.homeRecentBooksCount = 5;
  v.keyboardCenteredText = true;
  return v;
}();
}  // namespace ReadingDeskMetrics

class ReadingDeskTheme : public LyraTheme {
 public:
  static constexpr int kBookCount = ReadingDeskMetrics::values.homeRecentBooksCount;
  static constexpr int kSmallCount = kBookCount - 1;

  // Everything the home draws, in logical units. The cover sizes name the
  // thumbnail files, so the loader and the drawing code must share them.
  struct Layout {
    Rect area;  // from the header to the icon row
    Rect cover;
    Rect text;
    Rect button;
    int recentLabelY = 0;
    std::array<Rect, kSmallCount> small{};
  };
  static Layout layoutFor(const GfxRenderer& renderer);

  // Saved progress of each shown book (-1 = unknown) and the time left in the
  // current one (0 = unknown). Held by the theme because the drawing interface
  // carries the values of the selected book only.
  static void setProgress(const std::array<float, kBookCount>& percent, uint32_t secondsLeft);

  void drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                           int selectorIndex, bool& coverRendered, bool& coverBufferStored, bool& bufferRestored,
                           const std::function<bool()>& storeCoverBuffer, const BookReadingStats* stats = nullptr,
                           float progressPercent = -1.0f, const GlobalReadingStats* globalStats = nullptr,
                           const char* currentChapterTitle = nullptr) const override;
  void drawButtonMenu(GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex,
                      const std::function<const char*(int index)>& buttonLabel,
                      const std::function<UIIcon(int index)>& rowIcon) const override;
};
