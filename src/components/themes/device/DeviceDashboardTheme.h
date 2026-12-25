#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "activities/reader/ReadingStatsUtils.h"
#include "components/themes/lyra/LyraTheme.h"

class GfxRenderer;

// Lac Thu Quan device dashboard: the current book (top left), clock and month
// calendar with lunar days (top right), a week of reading, battery and card
// gauges, and six figures with icons.
namespace DeviceDashboardMetrics {
constexpr ThemeMetrics values = [] {
  ThemeMetrics v = LyraMetrics::values;
  v.homeTopPadding = 5;
  v.homeRecentBooksCount = 1;
  v.keyboardCenteredText = true;
  return v;
}();
}  // namespace DeviceDashboardMetrics

struct DeviceDashboardData {
  // Local time. timeIsLive is false when the reader has no trustworthy clock
  // (the X4 after sleep): the month is then the last one known, without a
  // marked day, and the clock shows dashes.
  ReadingStatsDateTime now;
  bool timeIsLive = false;
  float bookPercent = -1.0f;
  uint32_t bookSecondsLeft = 0;
  std::array<uint32_t, 7> daySeconds{};  // oldest first, today last
  uint8_t batteryPercent = 0;
  uint64_t cardTotalBytes = 0;
  uint64_t cardUsedBytes = 0;
  bool cardKnown = false;
  uint16_t streakDays = 0;
  uint32_t finishedBooks = 0;
  uint32_t totalReadingSeconds = 0;
  uint32_t pagesTurned = 0;
  int libraryBooks = -1;  // -1 = the library has not been scanned yet
  bool hasLight = false;
  bool lightOn = false;
  uint8_t lightPercent = 0;
  std::string network;  // last joined Wi-Fi network
};

class DeviceDashboardTheme : public LyraTheme {
 public:
  struct Layout {
    Rect book;      // top left quarter
    Rect calendar;  // top right quarter
    Rect cover;
    Rect button;
    Rect lower;
    Rect menu;
  };
  static Layout layoutFor(const GfxRenderer& renderer);
  static DeviceDashboardData& data();

  void drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                           int selectorIndex, bool& coverRendered, bool& coverBufferStored, bool& bufferRestored,
                           const std::function<bool()>& storeCoverBuffer, const BookReadingStats* stats = nullptr,
                           float progressPercent = -1.0f, const GlobalReadingStats* globalStats = nullptr,
                           const char* currentChapterTitle = nullptr) const override;
  // Item 0 is the calendar (press = set the clock over Wi-Fi); the others are
  // the icon row.
  void drawButtonMenu(GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex,
                      const std::function<const char*(int index)>& buttonLabel,
                      const std::function<UIIcon(int index)>& rowIcon) const override;
};
