#include "OpenBookSync.h"

#include <Arduino.h>
#include <FsHelpers.h>
#include <HalPowerManager.h>
#include <I18n.h>
#include <KOReaderCredentialStore.h>
#include <KOReaderSyncClient.h>
#include <Logging.h>
#include <WiFi.h>
#include <esp_heap_caps.h>

#include <cstring>

#include "MappedInputManager.h"
#include "WifiCredentialStore.h"
#include "WifiUtils.h"
#include "components/UITheme.h"
#include "sync/BookSyncFile.h"
#include "sync/KeptPosition.h"
#include "sync/SyncParked.h"

namespace {
constexpr uint32_t JOIN_TIMEOUT_MS = 6000;
constexpr uint32_t BUDGET_MS = 10000;
constexpr uint16_t MIN_BATTERY_PERCENT = 20;
// The largest free block a book needs after this: its layout on a reader
// without PSRAM, a picture's decoder on one with it.
constexpr size_t MIN_BLOCK_NO_PSRAM = 80 * 1024;
constexpr size_t MIN_BLOCK_PSRAM = 48 * 1024;

bool skip = false;

bool batteryLow() {
#ifdef SIMULATOR
  return false;
#else
  uint16_t battery = 0;
  return powerManager.readBatteryPercentage(battery) && battery < MIN_BATTERY_PERCENT;
#endif
}

struct Attempt {
  MappedInputManager& input;
  uint32_t started;
  bool cancelled = false;
};

bool shouldStop(void* const context) {
  auto& attempt = *static_cast<Attempt*>(context);
  if (attempt.cancelled) return true;
  attempt.input.update();
  attempt.cancelled = attempt.input.wasAnyPressed();
  return attempt.cancelled || millis() - attempt.started >= BUDGET_MS;
}

bool join(Attempt& attempt) {
  if (hasActiveStationWifiConnection()) return true;
  auto credential = WIFI_STORE.findCredential(WIFI_STORE.getLastConnectedSsid());
  if (!credential) credential = WIFI_STORE.getCredentialAt(0);
  if (!credential) return false;

  WiFi.persistent(false);
  if (!WiFi.mode(WIFI_STA)) return false;
  WiFi.begin(credential->ssid.c_str(), credential->password.c_str());
  const uint32_t started = millis();
  while (!hasActiveStationWifiConnection()) {
    // Away from home the network is missing: do not wait for the timeout.
    if (WiFi.status() == WL_NO_SSID_AVAIL || millis() - started >= JOIN_TIMEOUT_MS || shouldStop(&attempt)) {
      return false;
    }
    delay(50);
  }
  return true;
}

void fetch(const std::string& bookPath, const std::string& document, Attempt& attempt) {
  KOReaderProgress remote{};
  const auto result = KOReaderSyncClient::getProgress(document, remote, shouldStop, &attempt);
  if (result != KOReaderSyncClient::OK) {
    LOG_INF("OpenSync", "No position (result=%d)", static_cast<int>(result));
    return;
  }
  char reader[40] = {};
  if (KOReaderSyncClient::readerId(reader, sizeof(reader)) && remote.deviceId == reader) return;
  if (KeptPosition::wasDeclined(bookPath, remote.percentage, remote.timestamp)) return;

  KOReaderProgressChange change;
  change.document = document;
  change.percentage = remote.percentage;
  change.progress = std::move(remote.progress);
  change.position = std::move(remote.position);
  change.device = std::move(remote.device);
  change.timestamp = remote.timestamp;
  const bool parked = SyncParked::park(change);
  LOG_INF("OpenSync", "Position %.4f kept=%d", static_cast<double>(remote.percentage), parked);
}
}  // namespace

void OpenBookSync::skipNext() { skip = true; }

OpenBookSync::Result OpenBookSync::run(const std::string& bookPath, GfxRenderer& renderer, MappedInputManager& input) {
  if (skip) {
    skip = false;
    return Result::NotRun;
  }
  if (!KOREADER_STORE.getSyncOnOpen() || !KOREADER_STORE.hasCredentials() ||
      !FsHelpers::hasEpubExtension(bookPath)) {
    return Result::NotRun;
  }
  const bool wasConnected = hasActiveStationWifiConnection();
  if (!wasConnected && (WIFI_STORE.getCredentialCount() == 0 || batteryLow())) return Result::NotRun;
  const std::string document = BookSyncFile::documentId(bookPath);
  if (document.empty()) return Result::NotRun;

  GUI.drawPopup(renderer, tr(STR_CHECKING_POSITION));
  Attempt attempt{input, millis()};
  if (join(attempt)) fetch(bookPath, document, attempt);
  LOG_INF("OpenSync", "Finished in %lu ms%s", static_cast<unsigned long>(millis() - attempt.started),
          attempt.cancelled ? " (skipped by a key)" : "");
  if (attempt.cancelled) {
    // The key that skipped the check must not turn a page once the book is open.
    const uint32_t started = millis();
    while (!input.wasAnyReleased() && millis() - started < 2000) {
      delay(10);
      input.update();
    }
    input.update();
  }
  if (wasConnected) return Result::Open;

  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  const bool psram = ESP.getPsramSize() > 0;
  const size_t block = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  LOG_INF("OpenSync", "Largest internal block %u", static_cast<unsigned>(block));
  return block < (psram ? MIN_BLOCK_PSRAM : MIN_BLOCK_NO_PSRAM) ? Result::Restart : Result::Open;
}
