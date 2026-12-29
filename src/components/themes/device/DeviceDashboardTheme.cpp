#include "DeviceDashboardTheme.h"

#include <GfxRenderer.h>
#include <HalClock.h>
#include <HalStorage.h>
#include <I18n.h>
#include <LunarCalendar.h>
#include <TrustedTime.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "CrossPointSettings.h"
#include "DashboardParts.h"
#include "DeviceDashboardFonts.h"
#include "RecentBooksStore.h"
#include "activities/reader/BookReadingStats.h"
#include "components/LogoCover.h"
#include "components/TouchRegistry.h"
#include "components/UITheme.h"
#include "components/UiAppHelpers.h"
#include "components/icons/dashboardIcons.h"
#include "fontIds.h"

using namespace dashparts;

namespace {
constexpr int kSide = 16;
constexpr int kIcon = 32;
constexpr int kBarHeight = 8;
constexpr int kButtonHeight = 36;
constexpr auto kBold = EpdFontFamily::BOLD;

// The calendar is Vietnamese whatever the interface language is.
constexpr char kWeekdays[] = "T2|T3|T4|T5|T6|T7|CN";
constexpr char kWeekdayNames[] = "Thứ Hai|Thứ Ba|Thứ Tư|Thứ Năm|Thứ Sáu|Thứ Bảy|Chủ Nhật";
constexpr char kLunarFormat[] = "%u/%u âm, năm %s %s";

// The n-th '|'-separated part of a translated list.
void listPart(const char* list, int index, char* out, const size_t size) {
  while (index > 0 && *list != '\0') {
    if (*list++ == '|') --index;
  }
  size_t used = 0;
  while (*list != '\0' && *list != '|' && used + 1 < size) out[used++] = *list++;
  out[used] = '\0';
}

}  // namespace

namespace dashparts {
const char* const kSetClockText = "Ấn để cập nhật giờ";

void drawCentered(const GfxRenderer& renderer, const int font, const int cx, const int y, const char* text,
                  const EpdFontFamily::Style style, const bool black) {
  renderer.drawText(font, cx - renderer.getTextWidth(font, text, style) / 2, y, text, black, style);
}

void drawFitted(const GfxRenderer& renderer, const int font, const int cx, const int y, const char* text,
                const int width, const EpdFontFamily::Style style) {
  const auto fitted = renderer.truncatedText(font, text, width, style);
  drawCentered(renderer, font, cx, y, fitted.c_str(), style);
}

void clockText(char* out, const size_t size) {
  const auto& data = DeviceDashboardTheme::data();
  if (!data.timeIsLive) {
    snprintf(out, size, "--:--");
    return;
  }
  int hour = data.now.hour;
  if (SETTINGS.clockFormat == 1) hour = hour % 12 == 0 ? 12 : hour % 12;
  snprintf(out, size, "%02d:%02d", hour, data.now.minute);
}

void weekdayText(char* out, const size_t size) {
  listPart(kWeekdayNames, readingStatsDayOfWeekIndex(DeviceDashboardTheme::data().now.date), out, size);
}

void lunarText(char* out, const size_t size) {
  const auto& date = DeviceDashboardTheme::data().now.date;
  const auto day = lunar::fromSolar(date.day, date.month, date.year);
  snprintf(out, size, "%u/%u âm", static_cast<unsigned>(day.day), static_cast<unsigned>(day.month));
}

bool localTime(ReadingStatsDateTime& out) {
  if (!getCurrentLocalDailyReadingDateTime(out)) return false;
#ifdef SIMULATOR
  return getenv("LTQ_NO_CLOCK") == nullptr;
#else
  if (out.date.year < 2025) return false;
  if (halClock.isAvailable()) return SETTINGS.clockDateHasBeenSynced != 0;
  return trustedtime::wallNow() != 0;
#endif
}

bool hasMonth() {
  const auto& date = DeviceDashboardTheme::data().now.date;
  return date.isValid() && date.year >= 2025;
}

void drawCover(GfxRenderer& renderer, const Rect& cover, const RecentBook& book) {
  if (!book.coverBmpPath.empty()) {
    const std::string path = UITheme::getCoverThumbPath(book.coverBmpPath, cover.width, cover.height, false);
    HalFile file;
    if (Storage.exists(path.c_str()) && Storage.openFileForRead("HOME", path, file)) {
      Bitmap bitmap(file);
      const bool readable = bitmap.parseHeaders() == BmpReaderError::Ok;
      if (readable) renderer.drawBitmap(bitmap, cover.x, cover.y, cover.width, cover.height);
      file.close();
      if (readable) {
        renderer.drawRect(cover.x, cover.y, cover.width, cover.height, true);
        return;
      }
    }
  }
  drawLogoCover(renderer, cover, book.title.c_str(), true, book.author.c_str());
}

void drawMonth(const GfxRenderer& renderer, const Rect& box, const int maxRowHeight, const bool roomy) {
  if (!hasMonth()) return;
  const auto& data = DeviceDashboardTheme::data();
  const auto& date = data.now.date;
  int y = box.y;
  char text[24];

  const int x0 = box.x + 4;
  const int cell = (box.width - 8) / 7;
  for (int i = 0; i < 7; ++i) {
    listPart(kWeekdays, i, text, sizeof(text));
    drawCentered(renderer, SMALL_FONT_ID, x0 + cell * i + cell / 2, y, text);
  }
  y += renderer.getLineHeight(SMALL_FONT_ID) + 1;
  renderer.drawLine(x0, y, x0 + cell * 7, y);
  y += 3;

  const ReadingStatsDate first{date.year, date.month, 1};
  const int offset = readingStatsDayOfWeekIndex(first);
  const int days = daysInMonth(date.year, date.month);
  const int rows = (offset + days + 6) / 7;
  const int slotHeight = (box.y + box.height - y) / rows;
  const int lunarHeight = renderer.getLineHeight(DASH_LUNAR_FONT_ID);
  const int bigHeight = renderer.getLineHeight(UI_10_FONT_ID);
  const int dayFont = roomy && slotHeight >= bigHeight + lunarHeight - 4 ? UI_10_FONT_ID : SMALL_FONT_ID;
  const int dayHeight = renderer.getLineHeight(dayFont);
  const int rowHeight = std::min(maxRowHeight, std::max(dayHeight + 4, slotHeight));
  const bool showLunar = rowHeight >= dayHeight + lunarHeight - 4;

  // The full conversion costs dozens of sines, so it runs only where a lunar
  // month can turn; the days between are counted.
  auto lunarDay = lunar::fromSolar(1, date.month, date.year);
  for (int day = 1; day <= days; ++day) {
    if (day > 1) {
      if (lunarDay.day < 29) {
        ++lunarDay.day;
      } else {
        lunarDay = lunar::fromSolar(day, date.month, date.year);
      }
    }
    const int slot = offset + day - 1;
    const int cellX = x0 + slot % 7 * cell;
    const int cellY = y + slot / 7 * rowHeight;
    const bool today = data.timeIsLive && day == date.day;
    // On a roomy row the box holds the two dates, not the whole cell.
    const int boxHeight = std::min(rowHeight - 1, showLunar ? dayHeight + lunarHeight : dayHeight + 2);
    if (today) {
      const int width = roomy ? std::min(cell, boxHeight * 5 / 4) : cell;
      renderer.fillRoundedRect(cellX + (cell - width) / 2, cellY, width,
                               roomy || renderer.uiScale() > 1.0f ? boxHeight : rowHeight - 1, roomy ? 6 : 4,
                               Color::Black);
    }
    snprintf(text, sizeof(text), "%d", day);
    drawCentered(renderer, dayFont, cellX + cell / 2, cellY, text, EpdFontFamily::REGULAR, !today);
    if (!showLunar) continue;
    if (lunarDay.day == 1) {
      snprintf(text, sizeof(text), "%u/%u", lunarDay.day, lunarDay.month);
    } else {
      snprintf(text, sizeof(text), "%u", lunarDay.day);
    }
    drawCentered(renderer, DASH_LUNAR_FONT_ID, cellX + cell / 2, cellY + dayHeight - 4, text, EpdFontFamily::REGULAR,
                 !today);
  }
}

bool menuSlots(const GfxRenderer& renderer, const Rect& menu, const int first, const int last,
               const std::function<const char*(int index)>& label, MenuSlots& out) {
  const int count = std::min(last - first, static_cast<int>(out.size()));
  if (count <= 0) return false;
  int labels = 0;
  for (int i = 0; i < count; ++i) labels += renderer.getTextWidth(SMALL_FONT_ID, label(first + i));
  const bool fit = labels + count * 10 <= menu.width;
  const int spare = menu.width - labels;
  int x = menu.x;
  for (int i = 0; i < count; ++i) {
    const int width = fit ? renderer.getTextWidth(SMALL_FONT_ID, label(first + i)) + spare / count : menu.width / count;
    out[i] = Rect{x, menu.y, width, menu.height};
    x += width;
  }
  return fit;
}
}  // namespace dashparts

namespace {
void thousands(const uint32_t value, char* out, const size_t size) {
  if (value >= 1000000) {
    snprintf(out, size, "%lu.%03lu.%03lu", static_cast<unsigned long>(value / 1000000),
             static_cast<unsigned long>(value / 1000 % 1000), static_cast<unsigned long>(value % 1000));
  } else if (value >= 1000) {
    snprintf(out, size, "%lu.%03lu", static_cast<unsigned long>(value / 1000), static_cast<unsigned long>(value % 1000));
  } else {
    snprintf(out, size, "%lu", static_cast<unsigned long>(value));
  }
}

void drawBook(GfxRenderer& renderer, const DeviceDashboardTheme::Layout& layout, const RecentBook& book,
              const char* chapter, const bool selected, bool& coverRendered, bool& coverBufferStored,
              const std::function<bool()>& storeCoverBuffer) {
  const Rect& cover = layout.cover;
  if (!coverRendered) {
    drawCover(renderer, cover, book);
    coverBufferStored = storeCoverBuffer();
    coverRendered = coverBufferStored;
  }

  const auto& data = DeviceDashboardTheme::data();
  const int cx = layout.book.x + layout.book.width / 2;
  const int left = layout.button.x;
  const int width = layout.button.width;
  int y = cover.y + cover.height + 6;
  // Titles of web novels run long: two smaller lines rather than a cut one.
  const int titleFont = renderer.filenameFontId(UI_12_FONT_ID);
  const int titleHeight = 2 * renderer.getLineHeight(UI_10_FONT_ID);
  if (renderer.getTextWidth(titleFont, book.title.c_str(), kBold) <= width) {
    drawCentered(renderer, titleFont, cx, y + (titleHeight - renderer.getLineHeight(UI_12_FONT_ID)) / 2,
                 book.title.c_str(), kBold);
  } else {
    const int smallFont = renderer.filenameFontId(UI_10_FONT_ID);
    int lineY = y;
    for (const auto& line : renderer.wrappedText(smallFont, book.title.c_str(), width, 2, kBold)) {
      drawCentered(renderer, smallFont, cx, lineY, line.c_str(), kBold);
      lineY += renderer.getLineHeight(UI_10_FONT_ID);
    }
  }
  y += titleHeight;
  if (chapter != nullptr && *chapter != '\0') {
    drawFitted(renderer, renderer.filenameFontId(SMALL_FONT_ID), cx, y, chapter, width);
  }
  y += renderer.getLineHeight(SMALL_FONT_ID) + 4;
  if (data.bookPercent >= 0.0f) {
    const float percent = std::clamp(data.bookPercent, 0.0f, 100.0f);
    renderer.drawRect(left, y, width, kBarHeight, true);
    const int filled = static_cast<int>(static_cast<float>(width) * percent / 100.0f);
    if (filled > 0) renderer.fillRect(left, y, filled, kBarHeight, true);
    y += kBarHeight + 3;
    char label[48];
    snprintf(label, sizeof(label), "%d%%", static_cast<int>(percent + 0.5f));
    renderer.drawText(SMALL_FONT_ID, left, y, label);
    if (data.bookSecondsLeft > 0) {
      char duration[24];
      BookReadingStats::formatDuration(data.bookSecondsLeft, duration, sizeof(duration));
      snprintf(label, sizeof(label), "%s %s", tr(STR_TIME_LEFT_SHORT), duration);
      renderer.drawText(SMALL_FONT_ID, left + width - renderer.getTextWidth(SMALL_FONT_ID, label), y, label);
    }
  }

  const Rect& button = layout.button;
  if (selected) {
    renderer.fillRoundedRect(button.x, button.y, button.width, button.height, 6, Color::Black);
  } else {
    renderer.drawRoundedRect(button.x, button.y, button.width, button.height, 1, 6, true);
  }
  drawCentered(renderer, UI_10_FONT_ID, cx, button.y + (button.height - renderer.getLineHeight(UI_10_FONT_ID)) / 2,
               tr(STR_CONTINUE_READING), kBold, !selected);
  TouchRegistry::getInstance().add(layout.book, 0, TouchRegistry::Cover);
}

void drawCalendar(const GfxRenderer& renderer, const Rect& box) {
  const auto& data = DeviceDashboardTheme::data();
  const auto& date = data.now.date;
  const int cx = box.x + box.width / 2;
  int y = box.y + 4;

  char text[96];
  clockText(text, sizeof(text));
  drawCentered(renderer, DASH_CLOCK_FONT_ID, cx, y, text, kBold);
  y += renderer.getLineHeight(DASH_CLOCK_FONT_ID);

  if (data.timeIsLive) {
    char weekday[24];
    listPart(kWeekdayNames, readingStatsDayOfWeekIndex(date), weekday, sizeof(weekday));
    snprintf(text, sizeof(text), "%s, %u/%u/%u", weekday, date.day, date.month, date.year);
    if (renderer.getTextWidth(UI_10_FONT_ID, text, kBold) > box.width) {
      snprintf(text, sizeof(text), "%s, %u/%u/%02u", weekday, date.day, date.month, date.year % 100);
    }
    drawFitted(renderer, UI_10_FONT_ID, cx, y, text, box.width, kBold);
    y += renderer.getLineHeight(UI_10_FONT_ID);
    const auto lunarDay = lunar::fromSolar(date.day, date.month, date.year);
    snprintf(text, sizeof(text), kLunarFormat, static_cast<unsigned>(lunarDay.day),
             static_cast<unsigned>(lunarDay.month), lunar::yearStem(lunarDay.year), lunar::yearBranch(lunarDay.year));
    drawFitted(renderer, SMALL_FONT_ID, cx, y, text, box.width);
    y += renderer.getLineHeight(SMALL_FONT_ID) + 4;
  } else {
    drawFitted(renderer, UI_10_FONT_ID, cx, y, kSetClockText, box.width, kBold);
    y += renderer.getLineHeight(UI_10_FONT_ID);
    if (hasMonth()) {
      snprintf(text, sizeof(text), "%u/%u", date.month, date.year);
      drawCentered(renderer, SMALL_FONT_ID, cx, y, text);
    }
    y += renderer.getLineHeight(SMALL_FONT_ID) + 4;
  }
  // The dense panel is tall: its rows may take the whole calendar.
  drawMonth(renderer, Rect{box.x, y, box.width, box.y + box.height - y}, renderer.uiScale() > 1.0f ? 60 : 44, false);
}

void drawWeek(const GfxRenderer& renderer, const Rect& box) {
  const auto& data = DeviceDashboardTheme::data();
  char text[48];
  renderer.drawText(UI_10_FONT_ID, box.x, box.y, tr(STR_DASH_LAST_WEEK), true, kBold);
  uint32_t total = 0;
  uint32_t most = 0;
  for (const uint32_t seconds : data.daySeconds) {
    total += seconds;
    most = std::max(most, seconds);
  }
  snprintf(text, sizeof(text), "%s %lu%s", tr(STR_DASH_AVERAGE), static_cast<unsigned long>(total / 7 / 60),
           tr(STR_STATS_MINUTE_SUFFIX));
  renderer.drawText(SMALL_FONT_ID, box.x + box.width - renderer.getTextWidth(SMALL_FONT_ID, text), box.y + 3, text);

  const int numberHeight = renderer.getLineHeight(DASH_LUNAR_FONT_ID);
  const int labelY = box.y + box.height - renderer.getLineHeight(SMALL_FONT_ID);
  const int baseY = labelY - 2;
  const int room = baseY - (box.y + renderer.getLineHeight(UI_10_FONT_ID) + 2 + numberHeight);
  const int slot = box.width / 7;
  const bool hasDate = data.now.date.isValid();
  for (int i = 0; i < 7; ++i) {
    const int x = box.x + i * slot + 3;
    const int width = slot - 8;
    const uint32_t seconds = data.daySeconds[i];
    int height = most > 0 ? static_cast<int>(static_cast<uint64_t>(seconds) * room / most) : 0;
    if (seconds > 0) height = std::max(height, 3);
    if (height == 0) {
      renderer.drawLine(x, baseY - 1, x + width - 1, baseY - 1);
    } else if (i == 6) {
      renderer.fillRect(x, baseY - height, width, height, true);
    } else {
      renderer.drawRect(x, baseY - height, width, height, true);
      if (height > 4) renderer.drawRect(x + 1, baseY - height + 1, width - 2, height - 2, true);
    }
    if (seconds >= 60) {
      snprintf(text, sizeof(text), "%lu", static_cast<unsigned long>(seconds / 60));
      drawCentered(renderer, DASH_LUNAR_FONT_ID, x + width / 2, baseY - height - numberHeight, text);
    }
    if (hasDate) {
      const int weekday = (readingStatsDayOfWeekIndex(data.now.date) + 1 + i) % 7;
      listPart(kWeekdays, weekday, text, sizeof(text));
      drawCentered(renderer, SMALL_FONT_ID, x + width / 2, labelY, text);
    }
  }
}

#if CROSSPOINT_GRAY_UI
// The ring below at the panel's own resolution, with smooth edges.
void drawSmoothRing(const GfxRenderer& renderer, const int cx, const int cy, const int radius, const int thickness,
                    const int percent) {
  int x = cx - radius, y = cy - radius, width = 2 * radius, height = 2 * radius;
  renderer.physicalRect(x, y, width, height);
  const float outer = static_cast<float>(std::min(width, height)) / 2.0f;
  const float inner = outer - outer * static_cast<float>(thickness) / static_cast<float>(radius);
  constexpr float kStroke = 1.5f;
  const int filled = std::clamp(percent, 0, 100);
  const float angle = static_cast<float>(filled) * 6.2831853f / 100.0f;
  const float endX = std::sin(angle), endY = -std::cos(angle);
  renderer.drawShape(x, y, width, height, [&](const int col, const int row) {
    const float dx = static_cast<float>(col) + 0.5f - outer, dy = static_cast<float>(row) + 0.5f - outer;
    const float d = dx * dx + dy * dy;
    if (d > (outer + 1) * (outer + 1) || d < (inner - 1) * (inner - 1)) return 0;
    const float distance = std::sqrt(d);
    const auto share = [](const float depth) { return std::clamp(depth + 0.5f, 0.0f, 1.0f); };
    const float ring = std::min(share(outer - distance), share(distance - inner));
    // How far inside each stroke, and inside the filled arc, the pixel lies.
    const float strokes = std::max(share(kStroke - (outer - distance)), share(kStroke - (distance - inner)));
    const float afterStart = share(dx);
    const float beforeEnd = share(dx * endY - dy * endX);
    const float arc = filled >= 100 ? 1.0f
                      : filled <= 0 ? 0.0f
                      : filled <= 50 ? std::min(afterStart, beforeEnd)
                                     : std::max(afterStart, beforeEnd);
    return static_cast<int>(256.0f * ring * std::max(strokes, arc));
  });
}
#endif

// A ring filled clockwise from twelve o'clock.
void drawGauge(const GfxRenderer& renderer, const int cx, const int cy, const int radius, const int percent,
               const freeink::Icon& icon) {
  constexpr int kThickness = 10;
#if CROSSPOINT_GRAY_UI
  drawSmoothRing(renderer, cx, cy, radius, kThickness, percent);
#else
  const int outer = radius * radius;
  const int outerEdge = (radius - 1) * (radius - 1);
  const int inner = (radius - kThickness) * (radius - kThickness);
  const int innerEdge = (radius - kThickness + 1) * (radius - kThickness + 1);
  const int filled = std::clamp(percent, 0, 100);
  const float angle = static_cast<float>(filled) * 6.2831853f / 100.0f;
  const int endX = static_cast<int>(std::sin(angle) * 1024.0f);
  const int endY = static_cast<int>(-std::cos(angle) * 1024.0f);
  for (int dy = -radius; dy <= radius; ++dy) {
    for (int dx = -radius; dx <= radius; ++dx) {
      const int d = dx * dx + dy * dy;
      if (d > outer || d < inner) continue;
      const bool edge = d >= outerEdge || d < innerEdge;
      const bool afterStart = dx >= 0;                     // first half turn
      const bool beforeEnd = dx * endY - dy * endX >= 0;  // the end lies clockwise of here
      const bool inside = filled >= 100 || (filled > 0 && (filled <= 50 ? (afterStart && beforeEnd)
                                                                        : (afterStart || beforeEnd)));
      if (edge || inside) renderer.drawPixel(cx + dx, cy + dy);
    }
  }
#endif
  drawLucideIcon(renderer, icon, cx - kIcon / 2, cy - kIcon / 2);
}

// Between a figure and its label. The 4 Plus shows the accents over the label
// in full, so they need room under the g and y of the figure.
#if CROSSPOINT_HIRES_UI_ICONS
constexpr int kFigureGap = 1;
#else
constexpr int kFigureGap = -2;
#endif

void drawFigure(const GfxRenderer& renderer, const Rect& box, const freeink::Icon& icon, const char* value,
                const char* label) {
  const int valueHeight = renderer.getLineHeight(UI_10_FONT_ID);
  const int height = valueHeight + renderer.getLineHeight(SMALL_FONT_ID) + kFigureGap;
  const int y = box.y + (box.height - height) / 2;
  drawLucideIcon(renderer, icon, box.x, box.y + (box.height - kIcon) / 2);
  const int textX = box.x + kIcon + 8;
  const int width = box.x + box.width - textX;
  const auto fittedValue = renderer.truncatedText(UI_10_FONT_ID, value, width, kBold);
  renderer.drawText(UI_10_FONT_ID, textX, y, fittedValue.c_str(), true, kBold);
  const auto fittedLabel = renderer.truncatedText(SMALL_FONT_ID, label, width);
  renderer.drawText(SMALL_FONT_ID, textX, y + valueHeight + kFigureGap, fittedLabel.c_str());
}

void drawLower(const GfxRenderer& renderer, const Rect& box) {
  const auto& data = DeviceDashboardTheme::data();
  char text[48];
  const int figureRow = std::max(kIcon + 4, renderer.getLineHeight(UI_10_FONT_ID) + renderer.getLineHeight(SMALL_FONT_ID) +
                                                 std::max(0, kFigureGap));
  const int topHeight = box.height - 2 * figureRow - 16;
  const int half = box.width / 2;

  drawWeek(renderer, Rect{box.x, box.y, half - 10, topHeight});

  const int gaugeText = renderer.getLineHeight(UI_10_FONT_ID) + renderer.getLineHeight(SMALL_FONT_ID) - 2;
  const int radius = std::min((topHeight - gaugeText - 6) / 2, (half - 24) / 4);
  // The dense panel leaves room under the rings: they sit in its middle.
  const int spare = topHeight - (2 * radius + gaugeText + 6);
  const int gaugeY = box.y + radius + 1 + (renderer.uiScale() > 1.0f ? std::max(0, spare / 2) : 0);
  const int batteryX = box.x + half + half / 4 + 2;
  const int cardX = box.x + half + half * 3 / 4 + 2;
  drawGauge(renderer, batteryX, gaugeY, radius, data.batteryPercent, icon_dash_battery_32);
  int y = gaugeY + radius + 4;
  snprintf(text, sizeof(text), "%u%%", static_cast<unsigned>(data.batteryPercent));
  drawCentered(renderer, UI_10_FONT_ID, batteryX, y, text, kBold);
  drawCentered(renderer, SMALL_FONT_ID, batteryX, y + renderer.getLineHeight(UI_10_FONT_ID) - 2, tr(STR_DASH_BATTERY));

  int usedPercent = 0;
  snprintf(text, sizeof(text), "-");
  if (data.cardKnown && data.cardTotalBytes > 0) {
    const uint64_t used = std::min(data.cardUsedBytes, data.cardTotalBytes);
    usedPercent = static_cast<int>(used * 100 / data.cardTotalBytes);
    const unsigned long tenths = static_cast<unsigned long>((data.cardTotalBytes - used) / 100000000ULL);
    snprintf(text, sizeof(text), "%lu,%lu GB", tenths / 10, tenths % 10);
  }
  drawGauge(renderer, cardX, gaugeY, radius, usedPercent, icon_dash_card_32);
  drawFitted(renderer, UI_10_FONT_ID, cardX, y, text, half / 2, kBold);
  drawFitted(renderer, SMALL_FONT_ID, cardX, y + renderer.getLineHeight(UI_10_FONT_ID) - 2, tr(STR_DASH_CARD_FREE),
             half / 2);

  const int lineY = box.y + topHeight + 6;
  renderer.drawLine(box.x, lineY, box.x + box.width, lineY);
  const int column = box.width / 3;
  const auto cell = [&](const int index) {
    return Rect{box.x + index % 3 * column, lineY + 8 + index / 3 * figureRow, column - 6, figureRow};
  };
  snprintf(text, sizeof(text), "%u %s", static_cast<unsigned>(data.streakDays), tr(STR_STATS_DAYS));
  drawFigure(renderer, cell(0), icon_dash_flame_32, text, tr(STR_DASH_STREAK));
  thousands(data.finishedBooks, text, sizeof(text));
  drawFigure(renderer, cell(1), icon_dash_finished_32, text, tr(STR_DASH_FINISHED));
  if (data.libraryBooks >= 0) {
    thousands(static_cast<uint32_t>(data.libraryBooks), text, sizeof(text));
  } else {
    snprintf(text, sizeof(text), "-");
  }
  drawFigure(renderer, cell(2), icon_dash_books_32, text, tr(STR_DASH_BOOKS));
  snprintf(text, sizeof(text), "%lu %s", static_cast<unsigned long>(data.totalReadingSeconds / 3600),
           tr(STR_DASH_HOURS));
  drawFigure(renderer, cell(3), icon_dash_total_32, text, tr(STR_DASH_TOTAL));
  if (data.hasLight) {
    if (data.lightOn) {
      snprintf(text, sizeof(text), "%u%%", static_cast<unsigned>(data.lightPercent));
    } else {
      snprintf(text, sizeof(text), "%s", tr(STR_DASH_OFF));
    }
    drawFigure(renderer, cell(4), icon_dash_light_32, text, tr(STR_DASH_LIGHT));
  } else {
    thousands(data.pagesTurned, text, sizeof(text));
    drawFigure(renderer, cell(4), icon_dash_pages_32, text, tr(STR_DASH_PAGES));
  }
  drawFigure(renderer, cell(5), icon_dash_network_32, data.network.empty() ? "-" : data.network.c_str(), "Wi-Fi");
}
}  // namespace

DeviceDashboardData& DeviceDashboardTheme::data() {
  static DeviceDashboardData instance;
  return instance;
}

DeviceDashboardTheme::Layout DeviceDashboardTheme::layoutFor(const GfxRenderer& renderer) {
  const auto safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  const int smallHeight = renderer.getLineHeight(SMALL_FONT_ID);
  const int menuHeight = kIcon + smallHeight + 12;
  const int top = safe.y + 8;

  Layout out;
  out.menu = Rect{safe.x, safe.y + safe.height - menuHeight, safe.width, menuHeight};
  const int available = out.menu.y - top;
  const int upper = std::min(410, available * 58 / 100);
  const int half = safe.width / 2;
  out.book = Rect{safe.x, top, half, upper};
  out.calendar = Rect{safe.x + half + 4, top, half - 4 - 8, upper};
  out.lower = Rect{safe.x + kSide, top + upper + 10, safe.width - 2 * kSide, available - upper - 14};

  out.button = Rect{safe.x + 20, top + upper - kButtonHeight - 8, half - 36, kButtonHeight};
  const int textHeight = 6 + 2 * renderer.getLineHeight(UI_10_FONT_ID) + smallHeight + 4 + kBarHeight + 3 + smallHeight + 6;
  int coverHeight = std::max(60, out.button.y - textHeight - top - 4);
  coverHeight = std::min(coverHeight, out.button.width * 3 / 2);
  const int coverWidth = coverHeight * 2 / 3;
  out.cover = Rect{out.book.x + (half - coverWidth) / 2, top + 4, coverWidth, coverHeight};
  return out;
}

void DeviceDashboardTheme::drawRecentBookCover(GfxRenderer& renderer, Rect /*rect*/,
                                               const std::vector<RecentBook>& recentBooks, int selectorIndex,
                                               bool& coverRendered, bool& coverBufferStored, bool& /*bufferRestored*/,
                                               const std::function<bool()>& storeCoverBuffer,
                                               const BookReadingStats* /*stats*/, float /*progressPercent*/,
                                               const GlobalReadingStats* /*globalStats*/,
                                               const char* currentChapterTitle) const {
  const Layout layout = layoutFor(renderer);
  if (recentBooks.empty()) {
    drawLucideIcon(renderer, icon_dash_pages_32, layout.book.x + (layout.book.width - kIcon) / 2,
                   layout.book.y + layout.book.height / 2 - 50);
    drawFitted(renderer, UI_10_FONT_ID, layout.book.x + layout.book.width / 2, layout.book.y + layout.book.height / 2,
               tr(STR_NO_RECENT_BOOKS), layout.book.width - 16);
  } else {
    drawBook(renderer, layout, recentBooks[0], currentChapterTitle, selectorIndex == 0, coverRendered,
             coverBufferStored, storeCoverBuffer);
  }
  drawCalendar(renderer, layout.calendar);
  const int splitX = layout.calendar.x - 4;
  const int splitY = layout.book.y + layout.book.height + 3;
  renderer.drawLine(splitX, layout.book.y + 6, splitX, splitY - 4);
  renderer.drawLine(layout.lower.x, splitY, layout.lower.x + layout.lower.width, splitY);
  drawLower(renderer, layout.lower);
}

void DeviceDashboardTheme::drawButtonMenu(GfxRenderer& renderer, Rect /*rect*/, int buttonCount, int selectedIndex,
                                          const std::function<const char*(int index)>& buttonLabel,
                                          const std::function<UIIcon(int index)>& rowIcon) const {
  if (buttonCount <= 0) return;
  const Layout layout = layoutFor(renderer);
  const Rect& calendar = layout.calendar;
  if (selectedIndex == 0) {
    for (int i = 0; i < 3; ++i) {
      renderer.drawRoundedRect(calendar.x - 1 + i, calendar.y - 1 + i, calendar.width + 6 - 2 * i,
                               calendar.height + 2 - 2 * i, 1, 8, true);
    }
  }
  TouchRegistry::getInstance().add(calendar, 0, TouchRegistry::Item);

  // The figures under the book open the reading statistics.
  int first = 1;
  if (buttonCount > 1 && rowIcon(1) == UIIcon::Chart) {
    const Rect box{layout.lower.x - 8, layout.lower.y - 4, layout.lower.width + 16, layout.menu.y - layout.lower.y};
    if (selectedIndex == 1) renderer.drawRoundedRect(box.x, box.y, box.width, box.height, 3, 8, true);
    TouchRegistry::getInstance().add(box, 1, TouchRegistry::Item);
    first = 2;
  }

  const int count = buttonCount - first;
  if (count <= 0) return;
  const Rect& menu = layout.menu;
  renderer.drawLine(layout.lower.x, menu.y, layout.lower.x + layout.lower.width, menu.y);
  MenuSlots slots;
  const bool allFit = menuSlots(renderer, menu, first, buttonCount, buttonLabel, slots);
  for (int i = first; i < buttonCount; ++i) {
    const Rect& slot = slots[i - first];
    const int cx = slot.x + slot.width / 2;
    const bool selected = selectedIndex == i;
    const int iconY = menu.y + 6;
    if (selected) renderer.fillRoundedRect(cx - kIcon / 2 - 8, iconY - 3, kIcon + 16, kIcon + 6, 6, Color::Black);
    const freeink::Icon* icon = iconForName(rowIcon(i), kIcon);
    if (icon != nullptr) drawLucideIcon(renderer, *icon, cx - kIcon / 2, iconY, !selected);
    if (allFit || selected) {
      const char* label = buttonLabel(i);
      const int width = renderer.getTextWidth(SMALL_FONT_ID, label);
      const int half = width / 2;
      const int labelX = std::clamp(cx, menu.x + half + 4, menu.x + menu.width - half - 4);
      drawCentered(renderer, SMALL_FONT_ID, labelX, iconY + kIcon + 4, label);
    }
    TouchRegistry::getInstance().add(slot, i, TouchRegistry::Item);
  }
}
