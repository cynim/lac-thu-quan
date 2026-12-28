#pragma once

#include <HalDisplay.h>
#include <HalGPIO.h>

#include <cstdint>

// Network workflows replace large parts of the screen as their state changes.
// X4-class panels use a single-pass clean refresh for those transitions;
// repeated renders within the same state (progress, signal strength, selection)
// remain fast.
class ScreenTransitionRefresh {
 public:
  HalDisplay::RefreshMode modeFor(const uint8_t screenState) {
    const bool screenChanged = !hasRendered_ || screenState != lastScreenState_;
    lastScreenState_ = screenState;
    hasRendered_ = true;
#if FREEINK_DEVICE_METALIO_EINK4_PLUS
    // Its calibrated fast pass clears the ink of the screen before; the clean
    // one takes about twice as long.
    (void)screenChanged;
    return HalDisplay::FAST_REFRESH;
#else
    return screenChanged && !gpio.deviceIsX3() ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH;
#endif
  }

 private:
  uint8_t lastScreenState_ = 0;
  bool hasRendered_ = false;
};
