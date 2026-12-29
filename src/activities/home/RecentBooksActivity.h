#pragma once

#include <string>
#include <vector>

#include "RecentBooksStore.h"
#include "activities/Activity.h"
#include "components/themes/BaseTheme.h"
#include "util/ButtonNavigator.h"

// "Gần đây": the last five books that were open, with cover and progress.
class RecentBooksActivity final : public Activity {
 public:
  RecentBooksActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  struct Row {
    RecentBook book;
    float percent = -1.0f;
  };
  std::vector<Row> rows;
  ButtonNavigator buttonNavigator;
  int selectedIndex = 0;
  bool showSelection = true;  // a finger needs no mark until the buttons are used
  bool coversDue = true;
  unsigned long lastInputAtMs = 0;

  Rect rowRect(int index) const;
  Rect coverRect(int index) const;
  void draw();
  void drawRow(int index);
  void move(int next);
  void open(int index);
};
