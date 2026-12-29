#include "RecentBooksActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>

#include "FilenameFontSystem.h"
#include "MappedInputManager.h"
#include "RecentBookProgress.h"
#include "activities/ActivityManager.h"
#include "activities/boot_sleep/CoverWall.h"
#include "activities/boot_sleep/SleepCoverAssets.h"
#include "components/CompactHeader.h"
#include "components/TouchHeaderBackButton.h"
#include "components/TouchRegistry.h"
#include "components/UITheme.h"
#include "components/themes/device/DashboardParts.h"
#include "fontIds.h"

namespace {
constexpr int kMostBooks = 5;
constexpr int kSide = 20;
constexpr int kPad = 7;
constexpr int kBarHeight = 8;
constexpr unsigned long kIdleMs = 1500;
constexpr auto kBold = EpdFontFamily::BOLD;
}  // namespace

RecentBooksActivity::RecentBooksActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity("RecentBooks", renderer, mappedInput) {}

void RecentBooksActivity::onEnter() {
  Activity::onEnter();
  {
    RenderLock lock(*this);
    filenameFontSystem.refreshIfLoaded(renderer);
    rows.clear();
    rows.reserve(kMostBooks);
    for (const RecentBook& stored : RECENT_BOOKS.getBooks()) {
      if (static_cast<int>(rows.size()) >= kMostBooks) break;
      if (RecentBooksStore::isMissing(stored)) continue;
      Row row{stored};
      if (row.book.title.empty()) row.book.title = stored.path.substr(stored.path.find_last_of('/') + 1);
      if (row.book.coverState != RecentBook::CoverState::Missing && row.book.coverBmpPath.empty()) {
        row.book.coverBmpPath = SleepCoverAssets::reusableCoverPathFor(stored.path);
      }
      row.percent = RecentBookProgress::loadPercent(stored);
      rows.push_back(std::move(row));
    }
    selectedIndex = 0;
    showSelection = !mappedInput.hasTouch();
    coversDue = true;
    lastInputAtMs = millis();
  }
  requestUpdate();
}

void RecentBooksActivity::open(const int index) {
  if (index < 0 || index >= static_cast<int>(rows.size())) return;
  activityManager.goToSelectedBook(rows[index].book.path);
}

void RecentBooksActivity::move(const int next) {
  if (showSelection) selectedIndex = next;
  showSelection = true;
  requestUpdate();
}

void RecentBooksActivity::loop() {
  if (TouchHeaderBackButton::wasTapped(mappedInput, TouchHeaderBackButton::compactHeaderRect(renderer)) ||
      mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    onGoHome();
    return;
  }
  const int count = static_cast<int>(rows.size());
  if (count == 0) return;

  int tapped = -1;
  if (mappedInput.wasItemTapped(tapped)) {
    open(tapped);
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    open(selectedIndex);
    return;
  }
  buttonNavigator.onNextRelease([this, count] { move(ButtonNavigator::nextIndex(selectedIndex, count)); });
  buttonNavigator.onPreviousRelease([this, count] { move(ButtonNavigator::previousIndex(selectedIndex, count)); });

  // A press stopped the covers: go on once nobody is pressing anything.
  if (!coversDue || mappedInput.wasAnyPressed() || mappedInput.wasAnyReleased()) {
    lastInputAtMs = millis();
  } else if (millis() - lastInputAtMs >= kIdleMs) {
    lastInputAtMs = millis();
    requestUpdate();
  }
}

Rect RecentBooksActivity::rowRect(const int index) const {
  const auto safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  const Rect header = TouchHeaderBackButton::compactHeaderRect(renderer);
  const int top =
      (mappedInput.hasTouchHardware() ? header.y + header.height : CompactHeader::contentTop(renderer)) + 4;
  const int height = (safe.y + safe.height - 4 - top) / kMostBooks;
  return Rect{safe.x + kSide - 8, top + index * height, safe.width - 2 * (kSide - 8), height};
}

Rect RecentBooksActivity::coverRect(const int index) const {
  const Rect row = rowRect(index);
  const int height = row.height - 2 * kPad;
  return Rect{row.x + 8, row.y + kPad, height * 2 / 3, height};
}

void RecentBooksActivity::drawRow(const int index) {
  const Row& row = rows[index];
  const Rect box = rowRect(index);
  const Rect cover = coverRect(index);
  if (index > 0) renderer.drawLine(box.x + 8, box.y, box.x + box.width - 8, box.y);
  // The title stands beside it, so a book without a cover shows the seal alone.
  RecentBook picture = row.book;
  picture.title.clear();
  picture.author.clear();
  dashparts::drawCover(renderer, cover, picture);

  const int x = cover.x + cover.width + 16;
  const int width = box.x + box.width - 10 - x;
  const int body = renderer.getLineHeight(UI_10_FONT_ID);
  const int small = renderer.getLineHeight(SMALL_FONT_ID);
  const int large = renderer.filenameFontId(UI_12_FONT_ID);
  const int medium = renderer.filenameFontId(UI_10_FONT_ID);

  // One large line, else two smaller ones.
  const bool fits = renderer.getTextWidth(large, row.book.title.c_str(), kBold) <= width;
  int y = cover.y;
  if (fits) {
    renderer.drawText(large, x, y, row.book.title.c_str(), true, kBold);
    y += renderer.getLineHeight(UI_12_FONT_ID);
  } else {
    for (const auto& line : renderer.wrappedText(medium, row.book.title.c_str(), width, 2, kBold)) {
      renderer.drawText(medium, x, y, line.c_str(), true, kBold);
      y += body;
    }
  }
  const int barY = cover.y + cover.height - kBarHeight - (body - kBarHeight) / 2;
  if (!row.book.author.empty() && y + small <= cover.y + cover.height - body) {
    const int font = renderer.filenameFontId(SMALL_FONT_ID);
    renderer.drawText(font, x, y + 2, renderer.truncatedText(font, row.book.author.c_str(), width).c_str());
  }
  if (RecentBookProgress::hasPercent(row.percent)) {
    const int label = renderer.getTextWidth(UI_10_FONT_ID, "100%", kBold) + 10;
    const int bar = width - label;
    renderer.drawRect(x, barY, bar, kBarHeight, true);
    const int filled = static_cast<int>(static_cast<float>(bar) * row.percent / 100.0f);
    if (filled > 0) renderer.fillRect(x, barY, filled, kBarHeight, true);
    const std::string percent = RecentBookProgress::formatPercent(row.percent);
    renderer.drawText(UI_10_FONT_ID, x + width - renderer.getTextWidth(UI_10_FONT_ID, percent.c_str(), kBold),
                      cover.y + cover.height - body, percent.c_str(), true, kBold);
  }
  if (showSelection && index == selectedIndex) {
    renderer.drawRoundedRect(box.x, box.y + 2, box.width, box.height - 3, 3, 8, true);
  }
  TouchRegistry::getInstance().add(box, index, TouchRegistry::Item);
}

void RecentBooksActivity::draw() {
  renderer.clearScreen();
  if (mappedInput.hasTouchHardware()) {
    TouchHeaderBackButton::drawCompact(renderer, tr(STR_RECENT_BOOKS_SHORT));
  } else {
    CompactHeader::drawTitle(renderer, tr(STR_RECENT_BOOKS_SHORT));
  }
  if (rows.empty()) {
    dashparts::drawCentered(renderer, UI_10_FONT_ID, renderer.getScreenWidth() / 2, renderer.getScreenHeight() / 2,
                            tr(STR_NO_RECENT_BOOKS));
  }
  for (int i = 0; i < static_cast<int>(rows.size()); ++i) drawRow(i);
  const auto labels =
      mappedInput.mapLabels(mappedInput.withBackArrow(tr(STR_HOME)), tr(STR_OPEN), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer();
}

void RecentBooksActivity::render(RenderLock&&) {
  draw();
  if (!coversDue) return;
  // The list is on the screen; each cover joins it when it is made. This happens
  // once per book, the card keeps them.
  for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
    if (mappedInput.hasPendingActivity()) return;
    if (CoverWall::makeMissingCover(renderer, rows[i].book, coverRect(i))) {
      if (rows[i].book.coverBmpPath.empty()) {
        rows[i].book.coverBmpPath = SleepCoverAssets::reusableCoverPathFor(rows[i].book.path);
      }
      TouchRegistry::getInstance().beginFrame();
      draw();
    }
  }
  coversDue = false;
}
