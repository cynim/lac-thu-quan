#include <HalDisplay.h>
#include <HalGPIO.h>
#include <Logging.h>
#include <XteinkDetect.h>

#include <cstring>

#include "HalSpiBus.h"

#if FREEINK_DEVICE_METALIO_EINK4_PLUS
namespace freeink {
bool epdiyDeepClean(int cycles);  // added by scripts/patch_epdiy_driver.py
}
#endif

namespace {
// Some SDK revisions omit the optional Quick Resume baseline restore API.
// Keep this check dependent on the display type so those revisions still build.
template <typename Display>
bool restoreVisibleFrameIfSupported(Display& display) {
  if constexpr (requires { display.restoreVisibleFrame(); }) {
    return display.restoreVisibleFrame();
  }
  // Older SDK revisions rely on the normal wake refresh instead.
  return false;
}

template <typename Display>
void setReaderRefreshIfSupported(Display& display, bool reading) {
  if constexpr (requires { display.setReaderRefresh(reading); }) display.setReaderRefresh(reading);
}

template <typename Display>
bool retainedGrayscaleOverlayIfSupported(Display& display, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                                         bool restore) {
  if constexpr (requires { display.displayRetainedGrayscaleOverlay(x, y, width, height, restore); }) {
    return display.displayRetainedGrayscaleOverlay(x, y, width, height, restore);
  }
  return false;
}
}  // namespace

// Global HalDisplay instance
HalDisplay display;

#define SD_SPI_MISO 7

HalDisplay::HalDisplay() : einkDisplay(EPD_SCLK, EPD_MOSI, EPD_CS, EPD_DC, EPD_RST, EPD_BUSY) {}

HalDisplay::~HalDisplay() {}

void HalDisplay::startBegin() {
#if !defined(SIMULATOR) && FREEINK_DEVICE_X4PRO
  if (hardwareReady || beginDone) return;
  beginDone = xSemaphoreCreateBinaryStatic(&beginDoneStorage);
  // Initialization uses a temporary 6 KiB stack; it is returned before rendering.
  if (xTaskCreate(
          [](void* context) {
            auto* self = static_cast<HalDisplay*>(context);
            self->beginHardware();
            xSemaphoreGive(self->beginDone);
            vTaskDelete(nullptr);
          },
          "displayInit", 6144, this, 1, nullptr) != pdPASS) {
    beginDone = nullptr;
    LOG_ERR("HAL", "Display init task unavailable; using synchronous startup");
  }
#endif
}

void HalDisplay::beginHardware() {
  HalSpiBus::Lock spiLock;
#if !defined(SIMULATOR) && !FREEINK_MCU_C3
  freeink::applyXteinkDisplayController();
#endif
  if (gpio.deviceIsX3()) einkDisplay.setDisplayX3();
  einkDisplay.begin();
  hardwareReady = true;
}

void HalDisplay::begin(bool seamless) {
#ifndef SIMULATOR
  if (beginDone) {
    xSemaphoreTake(beginDone, portMAX_DELAY);
    beginDone = nullptr;
  }
#endif
  if (!hardwareReady) beginHardware();
  HalSpiBus::Lock spiLock;
  if (seamless) {
    // Defuse the SDK's X3 _x3InitialFullSyncsRemaining counter (no-op on X4)
    // so the first paint isn't promoted to FULL (~770ms). Skips the wakeup-
    // gated requestResync() below for the same reason.
    einkDisplay.skipInitialResync();
    return;
  }
  // Request resync after specific wakeup events to ensure clean display state.
  const auto wakeupReason = gpio.getWakeupReason();
  if (wakeupReason == HalGPIO::WakeupReason::PowerButton || wakeupReason == HalGPIO::WakeupReason::AfterFlash ||
      wakeupReason == HalGPIO::WakeupReason::Other) {
    einkDisplay.requestResync();
  }
}

#if FREEINK_DEVICE_EEGO_A4
uint8_t HalDisplay::calibrateVcom() {
  HalSpiBus::Lock spiLock;
  return einkDisplay.calibrateVcom();
}
#endif

void HalDisplay::clearScreen(uint8_t color) const { einkDisplay.clearScreen(color); }

void HalDisplay::drawImage(const uint8_t* imageData, uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                           bool fromProgmem) const {
  einkDisplay.drawImage(imageData, x, y, w, h, fromProgmem);
}

void HalDisplay::drawImageTransparent(const uint8_t* imageData, uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                                      bool fromProgmem) const {
  einkDisplay.drawImageTransparent(imageData, x, y, w, h, fromProgmem);
}

EInkDisplay::RefreshMode convertRefreshMode(HalDisplay::RefreshMode mode) {
  switch (mode) {
    case HalDisplay::FULL_REFRESH:
      return EInkDisplay::FULL_REFRESH;
    case HalDisplay::HALF_REFRESH:
      return EInkDisplay::HALF_REFRESH;
    case HalDisplay::FAST_REFRESH:
    default:
      return EInkDisplay::FAST_REFRESH;
  }
}

void HalDisplay::displayBuffer(HalDisplay::RefreshMode mode, bool turnOffScreen) {
  HalSpiBus::Lock spiLock;

  if (gpio.deviceIsX3() && mode == RefreshMode::HALF_REFRESH) {
    einkDisplay.requestResync(1);
  }

  einkDisplay.displayBuffer(convertRefreshMode(mode), turnOffScreen);
#if defined(FREEINK_DEVICE_X4PRO) && FREEINK_DEVICE_X4PRO && !defined(SIMULATOR)
  lastPaintWasPlainUi = !readerRefresh && !turnOffScreen && !einkDisplay.isInverted() && einkDisplay.displayCommitted();
#endif
}

void HalDisplay::displayWindow(uint16_t x, uint16_t y, uint16_t width, uint16_t height, bool turnOffScreen) {
  rejectPlainUiBaseline();
  HalSpiBus::Lock spiLock;
  einkDisplay.displayWindow(x, y, width, height, turnOffScreen);
}

bool HalDisplay::supportsBoundedMonochromeWindow() const {
  const auto* controller = getControllerName();
  return !gpio.deviceIsX3() && !isInverted() && controller && std::strcmp(controller, "UC8279") == 0;
}

bool HalDisplay::canUpdateGrayscaleWindow() const { return einkDisplay.canUpdateGrayscaleWindow(); }

bool HalDisplay::displayGrayscaleWindow(uint16_t x, uint16_t y, uint16_t width, uint16_t height) {
  rejectPlainUiBaseline();
  HalSpiBus::Lock spiLock;
  return einkDisplay.displayGrayscaleWindow(x, y, width, height);
}

void HalDisplay::setInverted(bool inverted) {
  HalSpiBus::Lock spiLock;
  if (einkDisplay.isInverted() != inverted) rejectPlainUiBaseline();
  einkDisplay.setInverted(inverted);
}

bool HalDisplay::restoreVisibleFrame() {
  rejectPlainUiBaseline();
#ifdef SIMULATOR
  return false;
#else
  HalSpiBus::Lock spiLock;
  return restoreVisibleFrameIfSupported(einkDisplay);
#endif
}

void HalDisplay::displayBufferAsync(HalDisplay::RefreshMode mode) {
  rejectPlainUiBaseline();
  if (gpio.deviceIsX3() && mode == RefreshMode::HALF_REFRESH) {
    einkDisplay.requestResync(1);
  }

  einkDisplay.displayBufferAsyncNoShadow(convertRefreshMode(mode));
}

void HalDisplay::waitRefreshComplete() { einkDisplay.waitRefreshComplete(); }
#if FREEINK_DEVICE_PICCO
void HalDisplay::powerOffBetweenFrames() { einkDisplay.powerOffBetweenFrames(); }
#endif

bool HalDisplay::supportsAsyncRefresh() const { return einkDisplay.supportsAsyncRefresh(); }

HalDisplay::GrayscaleCapabilities HalDisplay::grayscaleCapabilities(GrayscaleMode mode) const {
  return einkDisplay.grayscaleCapabilities(mode);
}

bool HalDisplay::supportsAsyncGrayscaleBase() const { return grayscaleCapabilities().asyncBase; }

bool HalDisplay::displayGrayscaleBase(GrayscaleMode mode, RefreshMode fallback, bool turnOffScreen) {
  rejectPlainUiBaseline();
  HalSpiBus::Lock spiLock;
  if (gpio.deviceIsX3() && fallback == HALF_REFRESH) einkDisplay.requestResync(1);
  return einkDisplay.displayGrayscaleBase(mode, convertRefreshMode(fallback), turnOffScreen);
}

void HalDisplay::refreshDisplay(HalDisplay::RefreshMode mode, bool turnOffScreen) {
  rejectPlainUiBaseline();
  HalSpiBus::Lock spiLock;

  if (gpio.deviceIsX3() && mode == RefreshMode::HALF_REFRESH) {
    einkDisplay.requestResync(1);
  }

  einkDisplay.refreshDisplay(convertRefreshMode(mode), turnOffScreen);
}

void HalDisplay::rejectPlainUiBaseline() {
#if defined(FREEINK_DEVICE_X4PRO) && FREEINK_DEVICE_X4PRO && !defined(SIMULATOR)
  lastPaintWasPlainUi = false;
#endif
}

bool HalDisplay::hasPlainUiBaselineForReaderEntry() {
#if defined(FREEINK_DEVICE_X4PRO) && FREEINK_DEVICE_X4PRO && !defined(SIMULATOR)
  HalSpiBus::Lock spiLock;
  const char* controller = getControllerName();
  return lastPaintWasPlainUi && controller && std::strcmp(controller, "UC8179") == 0 && !einkDisplay.isInverted() &&
         einkDisplay.supportsAsyncRefresh() && !einkDisplay.refreshBusy();
#else
  return false;
#endif
}

void HalDisplay::setReaderRefresh(bool reading) {
#if defined(FREEINK_DEVICE_X4PRO) && FREEINK_DEVICE_X4PRO && !defined(SIMULATOR)
  readerRefresh = reading;
#endif
#ifndef SIMULATOR
  // Drivers without reader-specific waveforms ignore the hint.
  setReaderRefreshIfSupported(einkDisplay, reading);
#else
  (void)reading;
#endif
}

void HalDisplay::setOverlayFullTone(bool fullTone) { einkDisplay.setOverlayFullTone(fullTone); }

bool HalDisplay::displayRetainedGrayscaleOverlay(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                                                 bool restore) {
  rejectPlainUiBaseline();
  HalSpiBus::Lock spiLock;
  return retainedGrayscaleOverlayIfSupported(einkDisplay, x, y, width, height, restore);
}

bool HalDisplay::isInverted() const { return einkDisplay.isInverted(); }

void HalDisplay::deepSleep() {
  rejectPlainUiBaseline();
  HalSpiBus::Lock spiLock;
  einkDisplay.deepSleep();
}

bool HalDisplay::displayBalancedForSleep() {
#ifdef SIMULATOR
  return false;
#else
  const bool uc8279 = BoardConfig::ACTIVE.board == BoardConfig::Board::XteinkX3Uc8279;
  const bool x4 = BoardConfig::ACTIVE.board == BoardConfig::Board::XteinkX4;
  if (!uc8279 && !x4 && BoardConfig::ACTIVE.board != BoardConfig::Board::XteinkX3) return false;
  rejectPlainUiBaseline();
  HalSpiBus::Lock spiLock;
  if (uc8279) {
    // This controller's clean bank already drives unchanged pixels both ways.
    einkDisplay.displayBuffer(EInkDisplay::HALF_REFRESH, true);
    return true;
  }
  uint8_t* frame = einkDisplay.getFrameBuffer();
  if (!frame) return false;
  const auto invert = [&] {
    for (uint32_t i = 0, size = einkDisplay.getBufferSize(); i < size; ++i) frame[i] = ~frame[i];
  };
  if (x4) {
    // One HALF alone left areas that were white already a blotchy gray, with
    // the last screen's text brighter in them (seen on an X4). Each HALF cuts
    // the panel's power by itself, so there are no rails to settle here.
    invert();
    einkDisplay.displayBuffer(EInkDisplay::HALF_REFRESH, false);
    invert();
    einkDisplay.displayBuffer(EInkDisplay::HALF_REFRESH, true);
    return true;
  }
  // The X3's full refresh starts from "the panel is white", whatever is on it,
  // so earlier screens keep a trace that grows back once the rails are off.
  // The HALF bank drives each pixel fully to its color (24 frames), so the
  // negative and then the picture clear that trace and cancel out in charge.
  // HALF goes to the driver directly: displayBuffer() would make it a resync.
  // The driver still turns the first HALF into its weaker full refresh when it
  // owes one: after a gray picture, or within two paints of a start. Whether it
  // does cannot be asked, so the pair runs twice; the second is always HALF.
  for (int pair = 0; pair < 2; ++pair) {
    invert();
    einkDisplay.displayBuffer(EInkDisplay::HALF_REFRESH, false);
    invert();
    einkDisplay.displayBuffer(EInkDisplay::HALF_REFRESH, false);
  }
  // Repeating the frame drives almost nothing: its idle frames let the panel
  // settle before the rails go down.
  einkDisplay.displayBuffer(EInkDisplay::FAST_REFRESH, true);
  return true;
#endif
}

void HalDisplay::powerDownForRestart() {
#ifndef SIMULATOR
  if (!gpio.deviceIsX3()) return;
  // A FAST refresh leaves the X3's rails up. A restart then floats the bus and
  // resets the controller under full charge, and the glass blooms gray until
  // the next frame. Draining the rails alone only weakens that (seen on an X3):
  // the charge of earlier fast updates has to go too, so repaint the frame
  // balanced, then switch off and wait, as a deep sleep does.
  constexpr unsigned long RESTART_DISCHARGE_MS = 300;
  displayBalancedForSleep();
  deepSleep();
  delay(RESTART_DISCHARGE_MS);
#endif
}

uint8_t* HalDisplay::getFrameBuffer() const { return einkDisplay.getFrameBuffer(); }

uint8_t* HalDisplay::lendFrameBufferStorage(uint32_t* sizeOut) { return einkDisplay.lendBuildStorage(sizeOut); }

void HalDisplay::returnFrameBufferStorage() { einkDisplay.returnBuildStorage(); }

void HalDisplay::copyGrayscaleBuffers(const uint8_t* lsbBuffer, const uint8_t* msbBuffer) {
  einkDisplay.copyGrayscaleBuffers(lsbBuffer, msbBuffer);
}

void HalDisplay::displayGrayscaleBase(RefreshMode fallback, bool turnOffScreen) {
  rejectPlainUiBaseline();
  // X3: a HALF or FULL fallback means the caller wants a clean base (e.g. the
  // sleep cover, a full-screen swap from arbitrary prior content). Without
  // this, the X3 grayscale base takes its gentle differential happy path and
  // the prior home/reader frame ghosts through the soft aa_pre_bw_mid
  // waveform. Forcing a resync makes displayGrayscaleBase clear first,
  // matching displayBuffer(HALF)/displayBuffer(FULL).
  if (gpio.deviceIsX3() && fallback != RefreshMode::FAST_REFRESH) {
    einkDisplay.requestResync(1);
  }

  einkDisplay.displayGrayscaleBase(convertRefreshMode(fallback), turnOffScreen);
}

void HalDisplay::preconditionGrayscale() { einkDisplay.preconditionGrayscale(); }

void HalDisplay::preconditionGrayscale(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
  einkDisplay.preconditionGrayscale(x, y, w, h);
}

void HalDisplay::copyGrayscaleLsbBuffers(const uint8_t* lsbBuffer) { einkDisplay.copyGrayscaleLsbBuffers(lsbBuffer); }

void HalDisplay::copyGrayscaleMsbBuffers(const uint8_t* msbBuffer) { einkDisplay.copyGrayscaleMsbBuffers(msbBuffer); }

void HalDisplay::cleanupGrayscaleBuffers(const uint8_t* bwBuffer) { einkDisplay.cleanupGrayscaleBuffers(bwBuffer); }

void HalDisplay::displayGrayBuffer(bool turnOffScreen) {
  rejectPlainUiBaseline();
  HalSpiBus::Lock spiLock;
  einkDisplay.displayGrayBuffer(turnOffScreen);
}

#if FREEINK_DEVICE_METALIO_EINK4_PLUS
bool HalDisplay::displayPreparedFrame() {
  HalSpiBus::Lock spiLock;
  return einkDisplay.displayPreparedFrame();
}

bool HalDisplay::cleanPanel() {
  constexpr int kCycles = 20;
  HalSpiBus::Lock spiLock;
  return freeink::epdiyDeepClean(kCycles);
}
#endif

void HalDisplay::writeGrayscalePlaneStrip(bool lsbPlane, const uint8_t* rows, uint16_t yStart, uint16_t numRows) {
  HalSpiBus::Lock spiLock;
  einkDisplay.writeGrayscalePlaneStrip(lsbPlane ? EInkDisplay::GRAY_PLANE_LSB : EInkDisplay::GRAY_PLANE_MSB, rows,
                                       yStart, numRows);
}

bool HalDisplay::shouldSkipImageBlanking() const {
  // CrossInk's extra white-image pass is redundant on UC8179. Its driver
  // always supports async display; the existing query also excludes inverted
  // output, a pending inversion transition, and an uninitialized driver.
  return BoardConfig::ACTIVE.displayController == BoardConfig::DisplayController::UC8179 &&
         einkDisplay.supportsAsyncRefresh();
}

bool HalDisplay::supportsStripGrayscale() const { return einkDisplay.supportsStripGrayscale(); }

#if CROSSPOINT_GRAY_UI
bool HalDisplay::displayGray16Image(const uint8_t* levels, bool fast) {
  HalSpiBus::Lock spiLock;
  return einkDisplay.displayGray16Image(levels, true, fast);
}
#endif

const char* HalDisplay::getControllerName() const { return einkDisplay.getControllerName(); }

const char* HalDisplay::getPanelName() const { return einkDisplay.getPanelName(); }

uint16_t HalDisplay::getDisplayWidth() const { return einkDisplay.getDisplayWidth(); }

uint16_t HalDisplay::getDisplayHeight() const { return einkDisplay.getDisplayHeight(); }

uint16_t HalDisplay::getDisplayWidthBytes() const { return einkDisplay.getDisplayWidthBytes(); }

uint32_t HalDisplay::getBufferSize() const { return einkDisplay.getBufferSize(); }

bool HalDisplay::supportsDeferredGrayscaleBase() const {
#ifdef SIMULATOR
  return false;
#else
  return einkDisplay.supportsDeferredGrayscaleBase();
#endif
}

bool HalDisplay::displayGrayscaleBaseAsync(RefreshMode fallback) {
  rejectPlainUiBaseline();
#ifdef SIMULATOR
  displayGrayscaleBase(fallback);
  return false;
#else
  HalSpiBus::Lock spiLock;
  return einkDisplay.displayGrayscaleBaseAsync(convertRefreshMode(fallback));
#endif
}

void HalDisplay::controllerIdle() {
#ifndef SIMULATOR
  HalSpiBus::Lock spiLock;
  einkDisplay.controllerIdle();
#endif
}
