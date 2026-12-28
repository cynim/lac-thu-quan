#pragma once

#include "components/themes/lyra/LyraTheme.h"

class GfxRenderer;

// Two homes built around the current book. Both draw the time, the battery and
// the day's reading themselves, from DeviceDashboardTheme::data().
namespace BookHomeMetrics {
constexpr ThemeMetrics values = [] {
  ThemeMetrics v = LyraMetrics::values;
  v.homeTopPadding = 5;
  v.homeRecentBooksCount = 1;
  v.keyboardCenteredText = true;
  return v;
}();
}  // namespace BookHomeMetrics

// "Một cuốn": one large cover. On readers without a touch screen the four front
// buttons are the menu, so their labels take the place of the icon row.
class OneBookTheme : public LyraTheme {
 public:
  struct Layout {
    Rect header;
    Rect cover;
    Rect text;    // title to the reading time left
    Rect button;  // "Continue reading"; empty where the front buttons are the menu
    Rect stats;
    Rect extras;  // compact only: a line of the rarer items
    Rect menu;
  };
  static bool compact();
  static Layout layoutFor(const GfxRenderer& renderer);
  // The labels over the four front buttons.
  static void drawFrontButtons(GfxRenderer& renderer, const char* const (&labels)[4], const UIIcon (&icons)[4]);

  void drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                           int selectorIndex, bool& coverRendered, bool& coverBufferStored, bool& bufferRestored,
                           const std::function<bool()>& storeCoverBuffer, const BookReadingStats* stats = nullptr,
                           float progressPercent = -1.0f, const GlobalReadingStats* globalStats = nullptr,
                           const char* currentChapterTitle = nullptr) const override;
  void drawButtonMenu(GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex,
                      const std::function<const char*(int index)>& buttonLabel,
                      const std::function<UIIcon(int index)>& rowIcon) const override;
};

// "Lịch và sách": a large clock, the month over the whole width, the book under
// it. Menu item 0 is the calendar (press = set the clock over Wi-Fi).
class CalendarBookTheme : public LyraTheme {
 public:
  struct Layout {
    Rect header;
    Rect calendar;
    Rect book;
    Rect cover;
    Rect button;
    Rect stats;
    Rect menu;
  };
  static Layout layoutFor(const GfxRenderer& renderer);

  void drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                           int selectorIndex, bool& coverRendered, bool& coverBufferStored, bool& bufferRestored,
                           const std::function<bool()>& storeCoverBuffer, const BookReadingStats* stats = nullptr,
                           float progressPercent = -1.0f, const GlobalReadingStats* globalStats = nullptr,
                           const char* currentChapterTitle = nullptr) const override;
  void drawButtonMenu(GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex,
                      const std::function<const char*(int index)>& buttonLabel,
                      const std::function<UIIcon(int index)>& rowIcon) const override;
};
