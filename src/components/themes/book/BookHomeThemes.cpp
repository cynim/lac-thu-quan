#include "BookHomeThemes.h"

#include <GfxRenderer.h>
#include <HalGPIO.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>
#include <string>

#include "RecentBooksStore.h"
#include "activities/reader/BookReadingStats.h"
#include "components/TouchRegistry.h"
#include "components/UITheme.h"
#include "components/UiAppHelpers.h"
#include "components/icons/dashboardIcons.h"
#include "components/themes/device/DashboardParts.h"
#include "components/themes/device/DeviceDashboardFonts.h"
#include "components/themes/device/DeviceDashboardTheme.h"
#include "fontIds.h"

using namespace dashparts;

namespace {
constexpr int kSide = 20;
constexpr int kIcon = 32;
constexpr int kBarHeight = 8;
constexpr int kTileWidth = 88;
constexpr auto kBold = EpdFontFamily::BOLD;

int lineHeight(const GfxRenderer& renderer, const int font) { return renderer.getLineHeight(font); }

int menuHeight(const GfxRenderer& renderer) { return kIcon + lineHeight(renderer, SMALL_FONT_ID) + 14; }

int statsHeight(const GfxRenderer& renderer) { return lineHeight(renderer, UI_10_FONT_ID) + 12; }

void drawRight(const GfxRenderer& renderer, const int font, const int right, const int y, const char* text,
               const EpdFontFamily::Style style = EpdFontFamily::REGULAR, const bool black = true) {
  renderer.drawText(font, right - renderer.getTextWidth(font, text, style), y, text, black, style);
}

// Bar, then the percentage and the time left under it. Returns the bottom.
int drawProgress(const GfxRenderer& renderer, const int x, int y, const int width) {
  const auto& data = DeviceDashboardTheme::data();
  if (data.bookPercent < 0.0f) return y;
  const float percent = std::clamp(data.bookPercent, 0.0f, 100.0f);
  renderer.drawRect(x, y, width, kBarHeight, true);
  const int filled = static_cast<int>(static_cast<float>(width) * percent / 100.0f);
  if (filled > 0) renderer.fillRect(x, y, filled, kBarHeight, true);
  y += kBarHeight + 4;
  char text[48];
  snprintf(text, sizeof(text), "%d%%", static_cast<int>(percent + 0.5f));
  renderer.drawText(UI_10_FONT_ID, x, y, text, true, kBold);
  if (data.bookSecondsLeft > 0) {
    char duration[24];
    BookReadingStats::formatDuration(data.bookSecondsLeft, duration, sizeof(duration));
    snprintf(text, sizeof(text), "%s %s", tr(STR_TIME_LEFT_SHORT), duration);
    drawRight(renderer, UI_10_FONT_ID, x + width, y, text);
  }
  return y + lineHeight(renderer, UI_10_FONT_ID);
}

void drawReadButton(const GfxRenderer& renderer, const Rect& button, const bool selected) {
  if (selected) {
    renderer.fillRoundedRect(button.x, button.y, button.width, button.height, 8, Color::Black);
  } else {
    renderer.drawRoundedRect(button.x, button.y, button.width, button.height, 2, 8, true);
  }
  drawCentered(renderer, UI_12_FONT_ID, button.x + button.width / 2,
               button.y + (button.height - lineHeight(renderer, UI_12_FONT_ID)) / 2, tr(STR_CONTINUE_READING), kBold,
               !selected);
}

// "Hôm nay 19 phút ... Chuỗi đọc 5 ngày"; opens the reading statistics.
void drawStatsRow(const GfxRenderer& renderer, const Rect& row, const bool selected) {
  const auto& data = DeviceDashboardTheme::data();
  if (selected) renderer.fillRoundedRect(row.x, row.y, row.width, row.height, 6, Color::Black);
  const int y = row.y + (row.height - lineHeight(renderer, UI_10_FONT_ID)) / 2;
  const int inset = 8;
  char duration[24];
  BookReadingStats::formatDuration(data.daySeconds[6], duration, sizeof(duration));
  renderer.drawText(UI_10_FONT_ID, row.x + inset, y, tr(STR_STATS_TODAY_LBL), !selected);
  renderer.drawText(UI_10_FONT_ID, row.x + inset + renderer.getTextWidth(UI_10_FONT_ID, tr(STR_STATS_TODAY_LBL)) + 7, y,
                    duration, !selected, kBold);
  char days[24];
  snprintf(days, sizeof(days), "%u %s", static_cast<unsigned>(data.streakDays), tr(STR_STATS_DAYS));
  const int right = row.x + row.width - inset;
  const int daysWidth = renderer.getTextWidth(UI_10_FONT_ID, days, kBold);
  renderer.drawText(UI_10_FONT_ID, right - daysWidth, y, days, !selected, kBold);
  drawRight(renderer, UI_10_FONT_ID, right - daysWidth - 7, y, tr(STR_DASH_STREAK), EpdFontFamily::REGULAR, !selected);
}

void drawIconRow(const GfxRenderer& renderer, const Rect& menu, const int first, const int last, const int selected,
                 const std::function<const char*(int index)>& label, const std::function<UIIcon(int index)>& icon,
                 const freeink::Icon* (*iconForName)(UIIcon, uint32_t)) {
  const int count = last - first;
  if (count <= 0) return;
  renderer.drawLine(menu.x + kSide, menu.y, menu.x + menu.width - kSide, menu.y);
  MenuSlots slots;
  const bool allFit = menuSlots(renderer, menu, first, last, label, slots);
  for (int i = first; i < last; ++i) {
    const Rect& slot = slots[i - first];
    const int cx = slot.x + slot.width / 2;
    const int iconY = menu.y + 7;
    if (selected == i) renderer.fillRoundedRect(cx - kIcon / 2 - 8, iconY - 3, kIcon + 16, kIcon + 6, 6, Color::Black);
    const freeink::Icon* picture = iconForName(icon(i), kIcon);
    if (picture != nullptr) drawLucideIcon(renderer, *picture, cx - kIcon / 2, iconY, selected != i);
    if (allFit || selected == i) {
      const int half = renderer.getTextWidth(SMALL_FONT_ID, label(i)) / 2;
      drawCentered(renderer, SMALL_FONT_ID, std::clamp(cx, menu.x + half + 4, menu.x + menu.width - half - 4),
                   iconY + kIcon + 4, label(i));
    }
    TouchRegistry::getInstance().add(slot, i, TouchRegistry::Item);
  }
}

void storeCover(GfxRenderer& renderer, const Rect& cover, const RecentBook& book, bool& rendered, bool& stored,
                const std::function<bool()>& storeCoverBuffer) {
  if (rendered) return;
  drawCover(renderer, cover, book);
  stored = storeCoverBuffer();
  rendered = stored;
}

void drawNoBook(const GfxRenderer& renderer, const Rect& box) {
  const int cx = box.x + box.width / 2;
  const int y = box.y + box.height / 2;
  drawLucideIcon(renderer, icon_dash_pages_32, cx - kIcon / 2, y - kIcon - 8);
  drawFitted(renderer, UI_10_FONT_ID, cx, y, tr(STR_NO_RECENT_BOOKS), box.width - 16);
}

// Title in one or two lines, in the middle of a two-line block.
void drawTitle(const GfxRenderer& renderer, const Rect& box, const char* title) {
  const int cx = box.x + box.width / 2;
  const int large = renderer.filenameFontId(UI_12_FONT_ID);
  if (renderer.getTextWidth(large, title, kBold) <= box.width) {
    drawCentered(renderer, large, cx, box.y + (box.height - renderer.getLineHeight(large)) / 2, title, kBold);
    return;
  }
  const int font = renderer.filenameFontId(UI_10_FONT_ID);
  int y = box.y;
  for (const auto& line : renderer.wrappedText(font, title, box.width, 2, kBold)) {
    drawCentered(renderer, font, cx, y, line.c_str(), kBold);
    y += lineHeight(renderer, UI_10_FONT_ID);
  }
}
}  // namespace

// ---------------------------------------------------------------- One book ---

namespace {
// Compact only: how far the lines under a one-line title move up. Set with the
// book, which is drawn before the row of the day's reading.
int compactShift = 0;
}  // namespace

bool OneBookTheme::compact() { return !gpio.hasTouch(); }

OneBookTheme::Layout OneBookTheme::layoutFor(const GfxRenderer& renderer) {
  const bool small = compact();
  const auto safe = UITheme::getInstance().getScreenSafeArea(renderer, false, false);
  const int body = lineHeight(renderer, UI_10_FONT_ID);
  const int left = safe.x + kSide;
  const int width = safe.width - 2 * kSide;

  Layout out;
  out.header = Rect{left, safe.y + 8, width, body + 8};
  const int menu = menuHeight(renderer);
  out.menu = Rect{safe.x, safe.y + safe.height - menu, safe.width, menu};
  int bottom = out.menu.y - 6;
  if (small) {
    const int extras = kIcon + 10;
    bottom -= extras;
    out.extras = Rect{left, bottom, width, extras};
    bottom -= 6;
  }
  const int stats = statsHeight(renderer);
  bottom -= stats;
  out.stats = Rect{left, bottom, width, stats};
  bottom -= 8;
  if (small) {
    out.button = Rect{};
  } else {
    const int height = lineHeight(renderer, UI_12_FONT_ID) + 24;
    bottom -= height;
    out.button = Rect{left, bottom, width, height};
    bottom -= 12;
  }
  const int text = 2 * body + 4 + body + 8 + kBarHeight + 4 + body;
  const int top = out.header.y + out.header.height + 12;
  const int room = bottom - text - 14 - top;
  const int coverHeight = std::max(60, std::min(room, safe.width * 4 / 5));
  const int coverWidth = coverHeight * 2 / 3;
  const int spare = std::max(0, room - coverHeight);
  if (small) {
    // One block: the cover, the book under it, the day's reading under that.
    const int h = std::max(60, std::min(room, safe.width * 11 / 12));
    const int w = h * 2 / 3;
    const int rest = std::max(0, room - h);
    out.cover = Rect{safe.x + (safe.width - w) / 2, top + rest / 4, w, h};
    out.text = Rect{left, out.cover.y + h + 12, width, text};
    out.stats.y = out.text.y + text + 8;
    return out;
  }
  out.cover = Rect{safe.x + (safe.width - coverWidth) / 2, top + spare / 3, coverWidth, coverHeight};
  out.text = Rect{left, bottom - text - spare / 3, width, text};
  return out;
}

void OneBookTheme::drawRecentBookCover(GfxRenderer& renderer, Rect /*rect*/, const std::vector<RecentBook>& recentBooks,
                                       const int selectorIndex, bool& coverRendered, bool& coverBufferStored,
                                       bool& /*bufferRestored*/, const std::function<bool()>& storeCoverBuffer,
                                       const BookReadingStats* /*stats*/, float /*progressPercent*/,
                                       const GlobalReadingStats* /*globalStats*/,
                                       const char* currentChapterTitle) const {
  const Layout layout = layoutFor(renderer);
  const auto& data = DeviceDashboardTheme::data();
  char text[96];

  const Rect& header = layout.header;
  if (data.timeIsLive) {
    clockText(text, sizeof(text));
    renderer.drawText(UI_10_FONT_ID, header.x, header.y, text, true, kBold);
    char weekday[24];
    char lunarDay[24];
    weekdayText(weekday, sizeof(weekday));
    lunarText(lunarDay, sizeof(lunarDay));
    snprintf(text, sizeof(text), "%s, %u/%u · %s", weekday, data.now.date.day, data.now.date.month, lunarDay);
    drawCentered(renderer, UI_10_FONT_ID, header.x + header.width / 2, header.y, text);
  } else {
    renderer.drawText(UI_10_FONT_ID, header.x, header.y, "Lạc Thư Quán", true, kBold);
  }
  snprintf(text, sizeof(text), "%u%%", static_cast<unsigned>(data.batteryPercent));
  drawRight(renderer, UI_10_FONT_ID, header.x + header.width, header.y, text, kBold);
  renderer.drawLine(header.x, header.y + header.height, header.x + header.width, header.y + header.height);

  if (recentBooks.empty()) {
    compactShift = 0;
    drawNoBook(renderer, layout.cover);
    return;
  }
  const RecentBook& book = recentBooks[0];
  storeCover(renderer, layout.cover, book, coverRendered, coverBufferStored, storeCoverBuffer);

  const int body = lineHeight(renderer, UI_10_FONT_ID);
  int y = layout.text.y;
  const int titleFont = renderer.filenameFontId(UI_12_FONT_ID);
  const bool oneLine = renderer.getTextWidth(titleFont, book.title.c_str(), kBold) <= layout.text.width;
  int titleHeight = 2 * body;
  if (compact()) {
    titleHeight = oneLine ? lineHeight(renderer, UI_12_FONT_ID)
                          : body * static_cast<int>(renderer
                                                        .wrappedText(renderer.filenameFontId(UI_10_FONT_ID),
                                                                     book.title.c_str(), layout.text.width, 2, kBold)
                                                        .size());
  }
  compactShift = 2 * body - titleHeight;
  drawTitle(renderer, Rect{layout.text.x, y, layout.text.width, titleHeight}, book.title.c_str());
  y += titleHeight + 4;
  std::string detail = book.author;
  if (currentChapterTitle != nullptr && *currentChapterTitle != '\0') {
    if (!detail.empty()) detail += " · ";
    detail += currentChapterTitle;
  }
  drawFitted(renderer, renderer.filenameFontId(UI_10_FONT_ID), layout.text.x + layout.text.width / 2, y, detail.c_str(),
             layout.text.width);
  y += body + 8;
  drawProgress(renderer, layout.text.x, y, layout.text.width);

  if (layout.button.height > 0) drawReadButton(renderer, layout.button, selectorIndex == 0);
  const int touchBottom = layout.button.height > 0 ? layout.button.y + layout.button.height : layout.text.y;
  TouchRegistry::getInstance().add(
      Rect{layout.text.x, layout.cover.y, layout.text.width, touchBottom - layout.cover.y}, 0, TouchRegistry::Cover);
}

void OneBookTheme::drawButtonMenu(GfxRenderer& renderer, Rect /*rect*/, const int buttonCount, const int selectedIndex,
                                  const std::function<const char*(int index)>& buttonLabel,
                                  const std::function<UIIcon(int index)>& rowIcon) const {
  Layout layout = layoutFor(renderer);
  if (compact()) {
    layout.stats.y -= compactShift;
    // The icons stand midway between the line of the day's reading and the buttons.
    const int lineBottom = layout.stats.y + layout.stats.height - 6;
    layout.extras.y = (lineBottom + layout.menu.y - layout.extras.height) / 2;
  }
  const bool hasStats = buttonCount > 0 && rowIcon(0) == UIIcon::Chart;
  if (hasStats) {
    drawStatsRow(renderer, layout.stats, selectedIndex == 0);
    TouchRegistry::getInstance().add(layout.stats, 0, TouchRegistry::Item);
  }
  const int first = hasStats ? 1 : 0;
  if (!compact()) {
    drawIconRow(renderer, layout.menu, first, buttonCount, selectedIndex, buttonLabel, rowIcon, iconForName);
    return;
  }
  const int count = buttonCount - first;
  if (count <= 0) return;
  const int slot = layout.extras.width / count;
  for (int i = 0; i < count; ++i) {
    const bool selected = selectedIndex == first + i;
    const Rect& row = layout.extras;
    const int cx = row.x + i * slot + slot / 2;
    // The name joins the icon while it is selected.
    const std::string name =
        selected ? renderer.truncatedText(UI_10_FONT_ID, buttonLabel(first + i), slot - kIcon - 34) : std::string{};
    const int nameWidth = selected ? renderer.getTextWidth(UI_10_FONT_ID, name.c_str()) + 8 : 0;
    const int x = cx - (kIcon + nameWidth) / 2;
    if (selected) {
      renderer.fillRoundedRect(x - 12, row.y, kIcon + nameWidth + 24, row.height, 8, Color::Black);
      renderer.drawText(UI_10_FONT_ID, x + kIcon + 8, row.y + (row.height - lineHeight(renderer, UI_10_FONT_ID)) / 2,
                        name.c_str(), false);
    }
    const freeink::Icon* picture = iconForName(rowIcon(first + i), kIcon);
    if (picture != nullptr) drawLucideIcon(renderer, *picture, x, row.y + (row.height - kIcon) / 2, !selected);
  }
}

void OneBookTheme::drawFrontButtons(GfxRenderer& renderer, const char* const (&labels)[4], const UIIcon (&icons)[4]) {
  // Over the buttons themselves, as the ordinary hints are.
  static constexpr int kNarrow[] = {58, 146, 254, 342};
  static constexpr int kWide[] = {65, 157, 291, 383};
  const int* positions = renderer.getScreenWidth() >= 528 ? kWide : kNarrow;
  const Rect menu = layoutFor(renderer).menu;
  for (int i = 0; i < 4; ++i) {
    if (labels[i] == nullptr || *labels[i] == '\0') continue;
    const Rect tile{positions[i] - (kTileWidth - 80) / 2 + (i % 2 ? -1 : 1), menu.y, kTileWidth - 2, menu.height + 8};
    const bool first = i == 0;
    if (first) {
      renderer.fillRoundedRect(tile.x, tile.y, tile.width, tile.height, 8, Color::Black);
    } else {
      renderer.drawRoundedRect(tile.x, tile.y, tile.width, tile.height, 1, 8, true);
    }
    const int cx = tile.x + tile.width / 2;
    const freeink::Icon* picture = iconForName(icons[i], kIcon);
    if (picture != nullptr) drawLucideIcon(renderer, *picture, cx - kIcon / 2, tile.y + 6, !first);
    drawCentered(renderer, SMALL_FONT_ID, cx, tile.y + 6 + kIcon + 3, labels[i], EpdFontFamily::REGULAR, !first);
  }
}

// ------------------------------------------------------- Calendar and book ---

CalendarBookTheme::Layout CalendarBookTheme::layoutFor(const GfxRenderer& renderer) {
  const auto safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  const int left = safe.x + kSide;
  const int width = safe.width - 2 * kSide;
  const int menu = menuHeight(renderer);
  const int stats = statsHeight(renderer);
  const int digits = renderer.getTextHeight(DASH_BIG_FONT_ID) * 3 / 4;

  Layout out;
  out.header = Rect{left, safe.y + 14, width, std::max(digits, 3 * lineHeight(renderer, UI_10_FONT_ID))};
  out.menu = Rect{safe.x, safe.y + safe.height - menu, safe.width, menu};
  out.stats = Rect{left, out.menu.y - 4 - stats, width, stats};
  const int calendarTop = out.header.y + out.header.height + 12;
  const int room = out.stats.y - calendarTop;
  // The size of the cover may not follow the number of weeks: it names the file.
  const int rows = 6 * (lineHeight(renderer, UI_10_FONT_ID) + lineHeight(renderer, DASH_LUNAR_FONT_ID) - 3);
  const int least = lineHeight(renderer, SMALL_FONT_ID) + 6 + rows;
  const int coverHeight = std::clamp(room - least - 24, 90, std::min(300, safe.width * 9 / 16));
  out.cover = Rect{left, out.stats.y - 10 - coverHeight, coverHeight * 2 / 3, coverHeight};
  out.calendar = Rect{safe.x + 12, calendarTop, safe.width - 24, out.cover.y - 14 - calendarTop};
  const int textX = out.cover.x + out.cover.width + 18;
  out.book = Rect{textX, out.cover.y, left + width - textX, coverHeight};
  const int button = lineHeight(renderer, UI_12_FONT_ID) + 18;
  out.button = Rect{textX, out.cover.y + coverHeight - button, out.book.width, button};
  return out;
}

void CalendarBookTheme::drawRecentBookCover(GfxRenderer& renderer, Rect /*rect*/,
                                            const std::vector<RecentBook>& recentBooks, const int selectorIndex,
                                            bool& coverRendered, bool& coverBufferStored, bool& /*bufferRestored*/,
                                            const std::function<bool()>& storeCoverBuffer,
                                            const BookReadingStats* /*stats*/, float /*progressPercent*/,
                                            const GlobalReadingStats* /*globalStats*/,
                                            const char* currentChapterTitle) const {
  const Layout layout = layoutFor(renderer);
  const auto& data = DeviceDashboardTheme::data();
  const auto& date = data.now.date;
  const Rect& header = layout.header;
  const int body = lineHeight(renderer, UI_10_FONT_ID);
  char text[64];

  clockText(text, sizeof(text));
  // The text box of the digits starts well above them.
  const int digitTop = renderer.getTextHeight(DASH_BIG_FONT_ID) / 4;
  // Part by part: the kerning of the face lets the colon touch a 1.
  int x = header.x;
  for (const std::string& part : {std::string(text, 2), std::string(text + 2, 1), std::string(text + 3)}) {
    renderer.drawText(DASH_BIG_FONT_ID, x, header.y - digitTop, part.c_str(), true, kBold);
    x += renderer.getTextWidth(DASH_BIG_FONT_ID, part.c_str(), kBold) + 5;
  }
  const int right = header.x + header.width;
  int y = header.y + (header.height - 3 * body) / 2;
  if (data.timeIsLive) {
    char weekday[24];
    weekdayText(weekday, sizeof(weekday));
    snprintf(text, sizeof(text), "%s, %u/%u", weekday, date.day, date.month);
    drawRight(renderer, UI_10_FONT_ID, right, y, text, kBold);
    lunarText(text, sizeof(text));
    drawRight(renderer, UI_10_FONT_ID, right, y + body, text);
  } else {
    drawRight(renderer, UI_10_FONT_ID, right, y, kSetClockText, kBold);
    if (hasMonth()) {
      snprintf(text, sizeof(text), "%u/%u", date.month, date.year);
      drawRight(renderer, UI_10_FONT_ID, right, y + body, text);
    }
  }
  snprintf(text, sizeof(text), "%s %u%%", tr(STR_DASH_BATTERY), static_cast<unsigned>(data.batteryPercent));
  drawRight(renderer, UI_10_FONT_ID, right, y + 2 * body, text);

  const Rect& calendar = layout.calendar;
  drawMonth(renderer, Rect{calendar.x + 4, calendar.y + 4, calendar.width - 8, calendar.height - 6}, 60, true);
  const int lineY = calendar.y + calendar.height + 6;
  renderer.drawLine(header.x, lineY, right, lineY);

  if (recentBooks.empty()) {
    drawNoBook(renderer, Rect{header.x, layout.cover.y, header.width, layout.cover.height});
    return;
  }
  const RecentBook& book = recentBooks[0];
  storeCover(renderer, layout.cover, book, coverRendered, coverBufferStored, storeCoverBuffer);

  const Rect& box = layout.book;
  const int bottom = layout.button.y - 8;
  const int progress = kBarHeight + 4 + body;
  const int chapterFont = renderer.filenameFontId(SMALL_FONT_ID);
  const int chapterHeight = lineHeight(renderer, SMALL_FONT_ID);
  y = box.y;
  const int titleRoom = bottom - progress - 6 - chapterHeight - y;
  const int large = renderer.filenameFontId(UI_12_FONT_ID);
  int font = large;
  int lines = std::min(3, titleRoom / lineHeight(renderer, UI_12_FONT_ID));
  auto title = renderer.wrappedText(large, book.title.c_str(), box.width, std::max(1, lines) + 1, kBold);
  if (static_cast<int>(title.size()) > lines) {
    font = renderer.filenameFontId(UI_10_FONT_ID);
    lines = std::max(1, std::min(4, titleRoom / body));
    title = renderer.wrappedText(font, book.title.c_str(), box.width, lines, kBold);
  }
  for (const auto& line : title) {
    renderer.drawText(font, box.x, y, line.c_str(), true, kBold);
    y += renderer.getLineHeight(font);
  }
  if (currentChapterTitle != nullptr && *currentChapterTitle != '\0') {
    renderer.drawText(chapterFont, box.x, y + 2,
                      renderer.truncatedText(chapterFont, currentChapterTitle, box.width).c_str());
  }
  drawProgress(renderer, box.x, bottom - progress, box.width);
  drawReadButton(renderer, layout.button, selectorIndex == 0);
  TouchRegistry::getInstance().add(Rect{header.x, layout.cover.y, header.width, layout.cover.height}, 0,
                                   TouchRegistry::Cover);
}

void CalendarBookTheme::drawButtonMenu(GfxRenderer& renderer, Rect /*rect*/, const int buttonCount,
                                       const int selectedIndex,
                                       const std::function<const char*(int index)>& buttonLabel,
                                       const std::function<UIIcon(int index)>& rowIcon) const {
  if (buttonCount <= 0) return;
  const Layout layout = layoutFor(renderer);
  const Rect& calendar = layout.calendar;
  if (selectedIndex == 0) {
    renderer.drawRoundedRect(calendar.x, calendar.y - 2, calendar.width, calendar.height + 4, 3, 10, true);
  }
  // The clock is part of the same button.
  TouchRegistry::getInstance().add(
      Rect{calendar.x, layout.header.y, calendar.width, calendar.y + calendar.height - layout.header.y}, 0,
      TouchRegistry::Item);
  int first = 1;
  if (buttonCount > 1 && rowIcon(1) == UIIcon::Chart) {
    drawStatsRow(renderer, layout.stats, selectedIndex == 1);
    TouchRegistry::getInstance().add(layout.stats, 1, TouchRegistry::Item);
    first = 2;
  }
  drawIconRow(renderer, layout.menu, first, buttonCount, selectedIndex, buttonLabel, rowIcon, iconForName);
}
