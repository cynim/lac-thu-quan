#pragma once

#include <EpdFontFamily.h>

#include <array>
#include <cstddef>
#include <functional>

#include "components/themes/BaseTheme.h"

class GfxRenderer;
struct ReadingStatsDateTime;
struct RecentBook;

// Pieces of the device dashboard that the one-book home, the calendar home and
// the cover-wall lock screen draw too. The time and date come from
// DeviceDashboardTheme::data().
namespace dashparts {
void drawCentered(const GfxRenderer& renderer, int font, int cx, int y, const char* text,
                  EpdFontFamily::Style style = EpdFontFamily::REGULAR, bool black = true);
void drawFitted(const GfxRenderer& renderer, int font, int cx, int y, const char* text, int width,
                EpdFontFamily::Style style = EpdFontFamily::REGULAR);
// "08:05", or dashes without a clock that can be trusted.
void clockText(char* out, size_t size);
// "Thứ Ba", "21/11 âm".
void weekdayText(char* out, size_t size);
void lunarText(char* out, size_t size);
bool hasMonth();
// The local time. False without a clock that can be trusted; `out` then still
// holds the last known date, if there is one.
bool localTime(ReadingStatsDateTime& out);
extern const char* const kSetClockText;
// Weekday names and the days of the month with their lunar dates.
void drawMonth(const GfxRenderer& renderer, const Rect& box, int maxRowHeight, bool roomy);
// The book's cover from its thumbnail of that exact size, else the seal cover.
void drawCover(GfxRenderer& renderer, const Rect& cover, const RecentBook& book);
// The slots of the icon row, items `first` to `last` - 1. Each is as wide as its
// label asks for. False when the labels do not fit side by side: the slots are
// then equal and only the selected item shows its label.
using MenuSlots = std::array<Rect, 10>;
bool menuSlots(const GfxRenderer& renderer, const Rect& menu, int first, int last,
               const std::function<const char*(int index)>& label, MenuSlots& out);
}  // namespace dashparts
