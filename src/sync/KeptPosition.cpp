#include "KeptPosition.h"

#include <FsHelpers.h>
#include <HalStorage.h>
#include <KOReaderCredentialStore.h>
#include <Logging.h>

#include "BookSyncFile.h"
#include "SyncPending.h"
#include "SyncState.h"

namespace KeptPosition {
bool find(const std::string& bookPath, Offer& out) {
  // Cheapest checks first: most opens stop at the empty parked file.
  if (!FsHelpers::hasEpubExtension(bookPath) || SyncParked::empty() || !KOREADER_STORE.hasCredentials()) return false;
  SyncScope scope;
  // The check on open keeps only positions of the book being opened.
  if (!KOREADER_STORE.getSyncOnOpen() && !SyncState::findPreparedCovering(bookPath, scope)) return false;
  out.document = BookSyncFile::documentId(bookPath);
  if (out.document.empty()) {
    LOG_ERR("SYNC", "No document id for kept position check: %s", bookPath.c_str());
    return false;
  }
  if (!SyncParked::find(out.document, out.entry)) return false;
  LOG_INF("SYNC", "Kept position %.4f from %s for %s", out.entry.percentage, out.entry.device, bookPath.c_str());
  return true;
}

void resolve(const std::string& bookPath, const Offer& offer, const bool pushLocal) {
  if (!SyncParked::remove(offer.document)) LOG_ERR("SYNC", "Cannot remove kept position: %s", bookPath.c_str());
  if (pushLocal) SyncPending::mark(bookPath, SyncPending::PROGRESS_BIT);
}

namespace {
struct Declined {
  uint32_t magic;
  float percentage;
  int64_t timestamp;
};
constexpr uint32_t DECLINED_MAGIC = 0x31434544;  // "DEC1"

std::string declinedPath(const std::string& bookPath) {
  const std::string cache = BookSyncFile::cachePathFor(bookPath);
  return cache.empty() ? cache : cache + "/sync_declined.bin";
}
}  // namespace

void rememberDeclined(const std::string& bookPath, const Offer& offer) {
  const std::string path = declinedPath(bookPath);
  if (path.empty()) return;
  const Declined declined{DECLINED_MAGIC, offer.entry.percentage, offer.entry.timestamp};
  HalFile file;
  if (!Storage.openFileForWrite("SYNC", path, file) ||
      file.write(reinterpret_cast<const uint8_t*>(&declined), sizeof(declined)) != sizeof(declined)) {
    LOG_ERR("SYNC", "Cannot remember declined position: %s", bookPath.c_str());
  }
}

bool wasDeclined(const std::string& bookPath, const float percentage, const int64_t timestamp) {
  const std::string path = declinedPath(bookPath);
  HalFile file;
  Declined declined{};
  return !path.empty() && Storage.exists(path.c_str()) && Storage.openFileForRead("SYNC", path, file) &&
         file.read(&declined, sizeof(declined)) == static_cast<int>(sizeof(declined)) &&
         declined.magic == DECLINED_MAGIC && declined.percentage == percentage && declined.timestamp == timestamp;
}
}  // namespace KeptPosition
