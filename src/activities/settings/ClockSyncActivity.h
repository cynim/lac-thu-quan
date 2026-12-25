#pragma once

#include "activities/Activity.h"
#include "activities/ScreenTransitionRefresh.h"

// Manual NTP resync action. Runs a forced sync (bypassing the once-per-device debounce),
// reports success/failure, then waits for Back. If WiFi is not connected yet, it reuses the
// normal WiFi selection flow first.
class ClockSyncActivity final : public Activity {
 public:
  // closeWhenDone: return to the caller shortly after a successful sync instead
  // of waiting for Back (the calendar of the device dashboard).
  explicit ClockSyncActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, const bool closeWhenDone = false)
      : Activity("ClockSync", renderer, mappedInput), closeWhenDone(closeWhenDone) {}

  void onEnter() override;
  void onExit() override;
  void loop() override;
  bool skipLoopDelay() override { return true; }
  void render(RenderLock&&) override;

 private:
  enum State { SYNCING, SUCCESS, NO_WIFI, FAILED };
  State state = SYNCING;
  ScreenTransitionRefresh screenTransitionRefresh;
  char syncedTime[16] = {0};
  bool shouldTearDownWifiOnExit = false;
  const bool closeWhenDone;
  unsigned long succeededAtMs = 0;

  void runSync();
  void launchWifiSelection();
  void onWifiSelectionComplete(bool connected);
};
