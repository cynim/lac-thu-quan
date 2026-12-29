#include "CoverWall.h"

#include <Epub.h>
#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Xtc.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <vector>

#include "../home/RecentBookProgress.h"
#include "CrossPointSettings.h"
#include "RecentBooksStore.h"
#include "SleepCoverAssets.h"
#include "components/LogoCover.h"
#include "components/UITheme.h"
#include "components/themes/device/DashboardParts.h"
#include "components/themes/device/DeviceDashboardFonts.h"
#include "components/themes/device/DeviceDashboardTheme.h"
#include "fontIds.h"

namespace {
constexpr auto kBold = EpdFontFamily::BOLD;
constexpr int kMostTiles = 6;

struct Layout {
  std::array<Rect, kMostTiles> tiles{};  // the current book first
  int count = kMostTiles;
  Rect lastRow;
  Rect date;
  bool strip = true;  // the date lies under the covers; else it takes the last tile
};

Layout layoutFor(const GfxRenderer& renderer) {
  const int width = renderer.getScreenWidth();
  const int height = renderer.getScreenHeight();
  const int gap = renderer.uiScale() > 1.0f ? 5 : 6;
  const int w = (width - 4 * gap) / 3;
  const int h = w * 3 / 2;
  const int x0 = (width - 3 * w - 2 * gap) / 2;
  const int covers = 3 * h + 4 * gap;

  Layout out;
  out.strip = height - covers >= 60;
  const int y0 = out.strip ? gap : (height - 3 * h - 2 * gap) / 2;
  const auto at = [&](const int column, const int row) {
    return Rect{x0 + column * (w + gap), y0 + row * (h + gap), w, h};
  };
  out.tiles[0] = Rect{x0, y0, 2 * w + gap, 2 * h + gap};
  out.tiles[1] = at(2, 0);
  out.tiles[2] = at(2, 1);
  for (int i = 0; i < 3; ++i) out.tiles[3 + i] = at(i, 2);
  if (out.strip) {
    const int y = y0 + 3 * (h + gap);
    out.date = Rect{x0, y, 3 * w + 2 * gap, height - gap - y};
  } else {
    out.date = out.tiles[5];
    out.count = 5;
  }
  const Rect& last = out.tiles[out.count - 1];
  out.lastRow = Rect{x0, last.y, last.x + last.width - x0, h};
  return out;
}

// The current book, then the others, last read first.
std::vector<RecentBook> wallBooks(const std::string& currentPath, const int count) {
  std::vector<RecentBook> out;
  out.reserve(count);
  const auto& recents = RECENT_BOOKS.getBooks();
  for (const RecentBook& book : recents) {
    if (book.path == currentPath) out.push_back(book);
  }
  for (const RecentBook& book : recents) {
    if (static_cast<int>(out.size()) >= count) break;
    if (book.path == currentPath || RecentBooksStore::isMissing(book)) continue;
    out.push_back(book);
  }
  for (RecentBook& book : out) {
    if (book.coverState != RecentBook::CoverState::Missing && book.coverBmpPath.empty()) {
      book.coverBmpPath = SleepCoverAssets::reusableCoverPathFor(book.path);
    }
  }
  return out;
}

bool canHaveThumb(const RecentBook& book) {
  return book.coverState != RecentBook::CoverState::Missing &&
         (FsHelpers::hasEpubExtension(book.path) || FsHelpers::hasXtcExtension(book.path));
}

std::string thumbPath(const RecentBook& book, const Rect& tile) {
  return UITheme::getCoverThumbPath(SleepCoverAssets::reusableCoverPathFor(book.path), tile.width, tile.height, false);
}

bool hasThumb(const std::string& path) {
  if (!Storage.exists(path.c_str())) return false;
#if CROSSPOINT_GRAY_UI_COVERS
  return !Bitmap::lacksGrayCopy(path);
#else
  return true;
#endif
}

// Covers that could not be made are not tried again before the next start.
std::array<size_t, 8> failed{};
size_t nextFailed = 0;

bool makeThumb(const GfxRenderer& renderer, const RecentBook& book, const Rect& tile) {
  const int width = UITheme::coverThumbPixels(tile.width);
  const int height = UITheme::coverThumbPixels(tile.height);
  if (FsHelpers::hasXtcExtension(book.path)) {
    Xtc xtc(book.path, "/.crosspoint");
    return xtc.load() && xtc.generateThumbBmp(static_cast<uint16_t>(width), static_cast<uint16_t>(height));
  }
  Epub epub(book.path, "/.crosspoint");
  if (!epub.load(/*buildIfMissing=*/true, /*skipLoadingCss=*/true, Epub::XLocationLoadMode::Skip)) return false;
  if (epub.generateThumbBmp(width, height, &renderer, SETTINGS.getReaderFontId())) return true;
  if (!epub.hasCoverImage()) {
    (void)RECENT_BOOKS.updateBook(book.path, book.title, book.author, "", RecentBook::CoverState::Missing);
  }
  return false;
}

void drawLine(const GfxRenderer& renderer, const int font, const int x, const int y, const char* text,
              const EpdFontFamily::Style style = EpdFontFamily::REGULAR) {
  renderer.drawText(font, x, y, text, true, style);
}

// "38%": the digits in the large face, which holds no percent sign.
void drawPercent(const GfxRenderer& renderer, const int right, const int middle, const float percent) {
  char digits[8];
  snprintf(digits, sizeof(digits), "%d", static_cast<int>(std::clamp(percent, 0.0f, 100.0f) + 0.5f));
  const int signWidth = renderer.getTextWidth(UI_12_FONT_ID, "%", kBold);
  const int digitsWidth = renderer.getTextWidth(DASH_CLOCK_FONT_ID, digits, kBold);
  const int y = middle - renderer.getLineHeight(DASH_CLOCK_FONT_ID) / 2;
  drawLine(renderer, DASH_CLOCK_FONT_ID, right - signWidth - 2 - digitsWidth, y, digits, kBold);
  const int baseline = y + renderer.getFontAscenderSize(DASH_CLOCK_FONT_ID);
  drawLine(renderer, UI_12_FONT_ID, right - signWidth, baseline - renderer.getFontAscenderSize(UI_12_FONT_ID), "%",
           kBold);
}

// Drawn so that the middle of the digits, not of their line, is at `middle`.
void drawDay(const GfxRenderer& renderer, const int x, const int middle, const char* day) {
  const int ascender = renderer.getFontAscenderSize(DASH_BIG_FONT_ID);
  drawLine(renderer, DASH_BIG_FONT_ID, x, middle - ascender + ascender * 3 / 8, day, kBold);
}

void drawDate(const GfxRenderer& renderer, const Layout& layout, const RecentBook* book, const std::string& chapter) {
  const auto& data = DeviceDashboardTheme::data();
  const float percent = book != nullptr ? RecentBookProgress::loadPercent(*book) : -1.0f;
  const Rect& box = layout.date;
  const int body = renderer.getLineHeight(UI_10_FONT_ID);
  const int head = renderer.getLineHeight(UI_12_FONT_ID);
  char day[8];
  char weekday[24];
  char month[24];
  char lunarDay[24];
  snprintf(day, sizeof(day), "%u", static_cast<unsigned>(data.now.date.day));
  snprintf(month, sizeof(month), "Tháng %u", static_cast<unsigned>(data.now.date.month));
  if (data.timeIsLive) {
    dashparts::weekdayText(weekday, sizeof(weekday));
    dashparts::lunarText(lunarDay, sizeof(lunarDay));
  }

  if (!layout.strip) {
    const int cx = box.x + box.width / 2;
    if (!data.timeIsLive) {
      drawLogoCover(renderer, box, nullptr, false);
      return;
    }
    const int digits = renderer.getFontAscenderSize(DASH_BIG_FONT_ID) * 3 / 4;
    const int percentHeight = percent >= 0.0f ? head + 16 : 0;
    int y = box.y + (box.height - (head + 8 + digits + 10 + 2 * body + percentHeight)) / 2;
    dashparts::drawCentered(renderer, UI_12_FONT_ID, cx, y, weekday, kBold);
    y += head + 8;
    drawDay(renderer, cx - renderer.getTextWidth(DASH_BIG_FONT_ID, day, kBold) / 2, y + digits / 2, day);
    y += digits + 10;
    dashparts::drawCentered(renderer, UI_10_FONT_ID, cx, y, month);
    y += body;
    dashparts::drawCentered(renderer, UI_10_FONT_ID, cx, y, lunarDay);
    y += body;
    if (percent < 0.0f) return;
    renderer.drawLine(cx - 34, y + 7, cx + 34, y + 7, 2, true);
    snprintf(day, sizeof(day), "%d%%", static_cast<int>(std::clamp(percent, 0.0f, 100.0f) + 0.5f));
    dashparts::drawCentered(renderer, UI_12_FONT_ID, cx, y + 15, day, kBold);
    return;
  }

  const bool tall = box.height >= 110;
  const int pad = tall ? 22 : 18;
  const int middle = box.y + box.height / 2;
  int right = box.x + box.width - pad;
  if (percent >= 0.0f) {
    const bool withChapter = tall && !chapter.empty();
    drawPercent(renderer, right, middle - (withChapter ? body / 2 : 0), percent);
    if (withChapter) {
      const int font = renderer.filenameFontId(UI_10_FONT_ID);
      const auto line = renderer.truncatedText(font, chapter.c_str(), box.width * 2 / 5);
      drawLine(renderer, font, right - renderer.getTextWidth(font, line.c_str()),
               middle + renderer.getLineHeight(DASH_CLOCK_FONT_ID) / 2 - body / 2, line.c_str());
    }
    right -= renderer.getTextWidth(DASH_CLOCK_FONT_ID, "100", kBold) + head;
  }
  const int left = box.x + pad;
  if (!data.timeIsLive) {
    // No clock that can be trusted: the book instead of a wrong date.
    if (book == nullptr) return;
    const int font = renderer.filenameFontId(UI_12_FONT_ID);
    const auto lines = renderer.wrappedText(font, book->title.c_str(), right - left, 2, kBold);
    int y = middle - static_cast<int>(lines.size()) * head / 2;
    for (const auto& line : lines) {
      drawLine(renderer, font, left, y, line.c_str(), kBold);
      y += head;
    }
    return;
  }
  drawDay(renderer, left, middle, day);
  const int x = left + renderer.getTextWidth(DASH_BIG_FONT_ID, "29", kBold) + 16;
  if (tall) {
    int y = middle - (head + 2 * body) / 2;
    drawLine(renderer, UI_12_FONT_ID, x, y, weekday, kBold);
    y += head;
    drawLine(renderer, UI_10_FONT_ID, x, y, month);
    drawLine(renderer, UI_10_FONT_ID, x, y + body, lunarDay);
  } else {
    char text[56];
    snprintf(text, sizeof(text), "%s · %s", month, lunarDay);
    const int y = middle - (head + body) / 2;
    drawLine(renderer, UI_12_FONT_ID, x, y, weekday, kBold);
    drawLine(renderer, UI_10_FONT_ID, x, y + head, text);
  }
}
}  // namespace

namespace CoverWall {
bool isSelected() { return SETTINGS.sleepScreen == CrossPointSettings::SLEEP_SCREEN_MODE::COVER_WALL_SLEEP; }

bool showsChapter(const GfxRenderer& renderer) {
  const Layout layout = layoutFor(renderer);
  return layout.strip && layout.date.height >= 110;
}

bool makeMissingCover(const GfxRenderer& renderer, const RecentBook& book, const Rect& tile) {
  if (!canHaveThumb(book)) return false;
  const std::string path = thumbPath(book, tile);
  const size_t key = std::hash<std::string>{}(path);
  if (path.empty() || hasThumb(path)) return false;
  if (std::find(failed.begin(), failed.end(), key) != failed.end()) return false;
  if (makeThumb(renderer, book, tile)) return true;
  failed[nextFailed++ % failed.size()] = key;
  return false;
}

bool prepare(const GfxRenderer& renderer, const std::function<bool()>& stop) {
  const Layout layout = layoutFor(renderer);
  const auto& recents = RECENT_BOOKS.getBooks();
  if (recents.empty()) return true;
  const auto books = wallBooks(recents.front().path, layout.count);
  for (size_t i = 0; i < books.size(); ++i) {
    const RecentBook& book = books[i];
    if (!canHaveThumb(book)) continue;
    // A book moves between the large tile and a small one, so the current book
    // gets both: opening another book then leaves one cover to make, not two.
    for (int size = i == 0 ? 0 : 1; size < 2; ++size) {
      const Rect& tile = layout.tiles[size];
      const std::string path = thumbPath(book, tile);
      const size_t key = std::hash<std::string>{}(path);
      if (path.empty() || hasThumb(path)) continue;
      if (std::find(failed.begin(), failed.end(), key) != failed.end()) continue;
      if (stop()) return false;
      if (!makeThumb(renderer, book, tile)) failed[nextFailed++ % failed.size()] = key;
    }
  }
  return true;
}

void draw(GfxRenderer& renderer, const std::string& currentPath, const std::string& chapter) {
  auto& data = DeviceDashboardTheme::data();
  data.timeIsLive = dashparts::localTime(data.now);
  const Layout layout = layoutFor(renderer);
  const auto books = wallBooks(currentPath, layout.count);
  const int count = static_cast<int>(books.size());

  renderer.clearScreen(0x00);
  const auto blank = [&](const Rect& box) {
    renderer.fillRect(box.x, box.y, box.width, box.height, false);
    drawLogoCover(renderer, box, nullptr, false);
  };
  for (int i = 0; i < layout.count; ++i) {
    if (i < count) {
      // One-bit covers only draw their ink. The outer pixel is the cover's frame.
      const Rect& tile = layout.tiles[i];
      renderer.fillRect(tile.x + 1, tile.y + 1, tile.width - 2, tile.height - 2, false);
      dashparts::drawCover(renderer, tile, books[i]);
    } else if (i < 3 || count > 3) {
      blank(layout.tiles[i]);
    }
  }
  if (count <= 3) blank(layout.lastRow);
  renderer.fillRect(layout.date.x, layout.date.y, layout.date.width, layout.date.height, false);
  drawDate(renderer, layout, count > 0 ? &books[0] : nullptr, chapter);
}
}  // namespace CoverWall
