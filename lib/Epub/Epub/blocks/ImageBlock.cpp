#include "ImageBlock.h"

#include <FontCacheManager.h>
#include <GfxRenderer.h>
#include <Logging.h>
#include <Memory.h>
#include <MemoryBudget.h>
#include <PrintSerialization.h>
#include <Serialization.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <utility>

#include "Epub/converters/DirectPixelWriter.h"
#include "Epub/converters/ImageDecoderFactory.h"

// Cache file format:
// - uint16_t width
// - uint16_t height
// - uint8_t pixels[...] - 2 bits per pixel, packed (4 pixels per byte), row-major order

ImageBlock::ImageBlock(std::string imagePath, std::string sourcePath, int16_t width, int16_t height)
    : imagePath(std::move(imagePath)), sourcePath(std::move(sourcePath)), width(width), height(height) {}

void* ImageBlock::extractContext = nullptr;
ImageBlock::ExtractFn ImageBlock::extractFn = nullptr;
ImageBlock::SeedCacheFn ImageBlock::seedCacheFn = nullptr;

ImageBlock::LoadFn ImageBlock::loadFn = nullptr;

void ImageBlock::setExtractor(void* context, ExtractFn extract, SeedCacheFn seedCache, LoadFn load) {
  loadFn = load;
  extractContext = context;
  extractFn = extract;
  seedCacheFn = seedCache;
}

namespace {

// PXC caches hold panel pixels, so under a UI scale a cached image is larger
// than its laid-out box by that scale (see ImageBlock::setCachePixelScale).
float cachePixelScale = 1.0f;

// The panel size of a laid-out length. render() takes the box's exact panel
// size from GfxRenderer::physicalRect(), which rounds by position and so can
// differ from this by one pixel; readValidCacheHeader() allows for that.
int cachePixels(const int length) {
  if (cachePixelScale == 1.0f) return length;
  return static_cast<int>(lroundf(static_cast<float>(length) * cachePixelScale));
}

std::string getCachePath(const std::string& imagePath, const bool grayscale) {
  // Never resize or reinterpret already-quantized pixels. Gray revision 4
  // invalidates old resized optimizer pixels; mono stores only 0/3 endpoints.
  const size_t dotPos = imagePath.rfind('.');
  const char* suffix = grayscale ? "_gray_v4.pxc" : "_mono_v1.pxc";
  return (dotPos != std::string::npos ? imagePath.substr(0, dotPos) : imagePath) + suffix;
}

// Half-open image-local bounds shared by retained and streamed PXC rendering.
// Portrait strips restrict columns; landscape strips restrict rows.
struct CachedImageClip {
  int x0, y0, x1, y1;
  bool empty() const { return x0 >= x1 || y0 >= y1; }
};

CachedImageClip cachedImageClip(const GfxRenderer& renderer, int x, int y, int width, int height) {
  CachedImageClip clip{std::max(0, -x), std::max(0, -y), std::min(width, renderer.getScreenWidth() - x),
                       std::min(height, renderer.getScreenHeight() - y)};
  if (!renderer.isStripTargetActive()) return clip;

  const int s0 = renderer.getWriteOriginY();
  const int s1 = s0 + renderer.getWriteRows();
  const int h = renderer.getDisplayHeight();
  switch (renderer.getOrientation()) {
    case GfxRenderer::LandscapeCounterClockwise:
      clip.y0 = std::max(clip.y0, s0 - y);
      clip.y1 = std::min(clip.y1, s1 - y);
      break;
    case GfxRenderer::LandscapeClockwise:
      clip.y0 = std::max(clip.y0, h - s1 - y);
      clip.y1 = std::min(clip.y1, h - s0 - y);
      break;
    case GfxRenderer::Portrait:
      clip.x0 = std::max(clip.x0, h - s1 - x);
      clip.x1 = std::min(clip.x1, h - s0 - x);
      break;
    case GfxRenderer::PortraitInverted:
      clip.x0 = std::max(clip.x0, s0 - x);
      clip.x1 = std::min(clip.x1, s1 - x);
      break;
  }
  return clip;
}

bool readValidCacheHeader(FsFile& cacheFile, const int expectedWidth, const int expectedHeight, uint16_t& cachedWidth,
                          uint16_t& cachedHeight) {
  if (cacheFile.read(&cachedWidth, 2) != 2 || cacheFile.read(&cachedHeight, 2) != 2) {
    return false;
  }

  const int widthDiff = abs(cachedWidth - expectedWidth);
  const int heightDiff = abs(cachedHeight - expectedHeight);
  if (widthDiff > 1 || heightDiff > 1) {
    return false;
  }

  const size_t bytesPerRow = (cachedWidth + 3) / 4;
  const size_t expectedSize = 4 + bytesPerRow * cachedHeight;
  return cacheFile.size() >= expectedSize;
}

// Pages are deserialized afresh on each visit. Keep a bounded, allocation-free
// record so an image that failed renders its placeholder directly for the rest
// of the reader session instead of paying another placeholder refresh and
// decode. The reader clears this on entry so transient memory/storage failures
// are retried.
constexpr size_t MAX_SESSION_IMAGE_FAILURES = 16;
uint64_t failedImageHashes[MAX_SESSION_IMAGE_FAILURES];
size_t failedImageCount = 0;

// Retain up to two recently rendered 2-bit PXC payloads. Their allocated
// capacities share this 128 KB budget (a full 800x480 payload is 96 KB), so
// alternating images avoid repeated SD reads without adding PSRAM pressure.
// PSRAM-only ownership leaves C3 on the existing small streamed-reader path.
#if FREEINK_DEVICE_METALIO_EINK4_PLUS
// A full page here is 684x1216 at two bits a pixel, 208 KB; PSRAM is 16 MB.
constexpr size_t MAX_RETAINED_PXC_BYTES = 640 * 1024;
#else
constexpr size_t MAX_RETAINED_PXC_BYTES = 128 * 1024;
#endif
constexpr size_t RETAINED_PXC_ENTRY_COUNT = 2;

struct RetainedPxcEntry {
  HeapByteBuffer pixels;
  size_t capacity = 0;
  size_t payloadBytes = 0;
  uint16_t width = 0;
  uint16_t height = 0;
  uint32_t lastUse = 0;
  std::string path;
};

RetainedPxcEntry retainedPxcEntries[RETAINED_PXC_ENTRY_COUNT];
// Kept separately for aggregate-budget checks and host assertions. It counts
// allocated capacity, never just active payload bytes.
size_t retainedPxcCapacity = 0;
uint32_t retainedPxcUseClock = 0;

uint64_t imagePathHash(const std::string& path) {
  uint64_t hash = 14695981039346656037ull;
  for (const char c : path) {
    hash ^= static_cast<uint8_t>(c);
    hash *= 1099511628211ull;
  }
  return hash;
}

uint64_t imageFailureHash(const std::string& path, const bool grayscale) {
  // A failed decode for one output mode must not suppress the other mode.
  return imagePathHash(path) ^ (grayscale ? 0ULL : 0x9E3779B97F4A7C15ULL);
}

bool imageFailedThisSession(const std::string& path, const bool grayscale) {
  const uint64_t hash = imageFailureHash(path, grayscale);
  for (size_t i = 0; i < failedImageCount; i++) {
    if (failedImageHashes[i] == hash) return true;
  }
  return false;
}

void rememberImageFailure(const std::string& path, const bool grayscale) {
  if (failedImageCount == MAX_SESSION_IMAGE_FAILURES || imageFailedThisSession(path, grayscale)) return;
  failedImageHashes[failedImageCount++] = imageFailureHash(path, grayscale);
}

void clearRetainedPxcEntry(RetainedPxcEntry& entry) {
  retainedPxcCapacity -= entry.capacity;
  entry.pixels.reset();
  entry.capacity = 0;
  entry.payloadBytes = 0;
  entry.width = 0;
  entry.height = 0;
  entry.lastUse = 0;
  entry.path.clear();
}

void forgetRetainedPxcContent(RetainedPxcEntry& entry) {
  entry.payloadBytes = 0;
  entry.width = 0;
  entry.height = 0;
  entry.lastUse = 0;
  entry.path.clear();
}

void invalidateRetainedPxcPath(const std::string& cachePath) {
  for (auto& entry : retainedPxcEntries) {
    if (entry.payloadBytes != 0 && entry.path == cachePath) clearRetainedPxcEntry(entry);
  }
}

void touchRetainedPxcEntry(RetainedPxcEntry& entry) { entry.lastUse = ++retainedPxcUseClock; }

RetainedPxcEntry* findRetainedPxcEntry(const std::string& cachePath, const int expectedWidth,
                                       const int expectedHeight) {
  for (auto& entry : retainedPxcEntries) {
    if (entry.payloadBytes != 0 && entry.path == cachePath && abs(entry.width - expectedWidth) <= 1 &&
        abs(entry.height - expectedHeight) <= 1) {
      return &entry;
    }
  }
  return nullptr;
}

RetainedPxcEntry* leastRecentlyUsedEntry(const size_t minimumCapacity = 0) {
  RetainedPxcEntry* result = nullptr;
  for (auto& entry : retainedPxcEntries) {
    if (entry.capacity < minimumCapacity) continue;
    if (!result || entry.lastUse < result->lastUse) result = &entry;
  }
  return result;
}

bool allocateRetainedPxcEntry(RetainedPxcEntry& entry, const size_t pixelBytes) {
  // Keep enough PSRAM for the next JPEG decoder as well as the normal EPUB
  // reserve; otherwise a retained PXC can starve a later chapter image.
  const size_t requiredPsram = pixelBytes + MemoryBudget::JPEG_DECODER_APPROX_BYTES;
  if (!MemoryBudget::canAllocatePsram(requiredPsram)) return false;
  entry.pixels = makePsramByteBufferNoThrow(pixelBytes);
  if (!entry.pixels) {
    LOG_ERR("IMG", "Failed to retain PXC in PSRAM: %u bytes", static_cast<unsigned>(pixelBytes));
    return false;
  }
  entry.capacity = pixelBytes;
  retainedPxcCapacity += pixelBytes;
  return true;
}

RetainedPxcEntry* prepareRetainedPxcEntry(const size_t pixelBytes) {
  if (!psramHeapAvailable() || pixelBytes > MAX_RETAINED_PXC_BYTES) return nullptr;

  RetainedPxcEntry* empty = nullptr;
  for (auto& candidate : retainedPxcEntries) {
    if (candidate.capacity == 0) {
      empty = &candidate;
      break;
    }
  }

  // Fill a budget-fitting empty slot before reusing another image's backing
  // buffer, so two alternating images remain resident.
  if (empty && pixelBytes <= MAX_RETAINED_PXC_BYTES - retainedPxcCapacity) {
    return allocateRetainedPxcEntry(*empty, pixelBytes) ? empty : nullptr;
  }

  // Reuse an LRU allocation when it is already large enough. This avoids heap
  // churn while evicting only cached content, not its PSRAM backing buffer.
  if (auto* reusable = leastRecentlyUsedEntry(pixelBytes)) {
    forgetRetainedPxcContent(*reusable);
    return reusable;
  }

  // Both slots are occupied by smaller buffers. Evict the LRU even when the
  // aggregate budget has room, so the new image can use its slot.
  if (!empty) {
    empty = leastRecentlyUsedEntry(1);
    if (!empty) return nullptr;
    clearRetainedPxcEntry(*empty);
  }

  // A larger image may need to evict both entries before its own fallible
  // PSRAM allocation fits the aggregate 128 KB budget.
  while (pixelBytes > MAX_RETAINED_PXC_BYTES - retainedPxcCapacity) {
    auto* victim = leastRecentlyUsedEntry(1);
    if (!victim) return nullptr;
    clearRetainedPxcEntry(*victim);
  }
  for (auto& candidate : retainedPxcEntries) {
    if (candidate.capacity == 0) {
      empty = &candidate;
      break;
    }
  }
  if (!empty) return nullptr;
  return allocateRetainedPxcEntry(*empty, pixelBytes) ? empty : nullptr;
}

bool renderCachedPixels(GfxRenderer& renderer, const uint8_t* pixels, const uint16_t cachedWidth,
                        const uint16_t cachedHeight, const int x, const int y, const bool imageGrayscale) {
  if (!pixels) return false;
  const auto clip = cachedImageClip(renderer, x, y, cachedWidth, cachedHeight);
  if (clip.empty()) return true;

  const int bytesPerRow = (cachedWidth + 3) / 4;
  DirectPixelWriter pw;
  pw.init(renderer, imageGrayscale, !imageGrayscale);
  for (int row = clip.y0; row < clip.y1; ++row) {
    const uint8_t* rowBuffer = pixels + static_cast<size_t>(row) * bytesPerRow;
    pw.beginRow(y + row);
    for (int col = clip.x0; col < clip.x1; ++col) {
      const int byteIdx = col >> 2;
      const int bitShift = 6 - (col & 3) * 2;
      pw.writePixel(x + col, (rowBuffer[byteIdx] >> bitShift) & 0x03);
    }
  }
  return true;
}

// A portrait page is painted in panel strips, and each strip is a few columns of
// the image: the row-major PXC has to be read whole for every one of them (14
// times for a full page). This sidecar holds the same pixels in blocks of
// COLUMN_BLOCK_PIXELS columns, so a strip reads only the blocks it covers.
//   512-byte header: magic, uint16_t width, uint16_t height
//   blocks from left to right, each COLUMN_BLOCK_BYTES per row, all rows
constexpr int COLUMN_BLOCK_PIXELS = 16;
constexpr size_t COLUMN_BLOCK_BYTES = COLUMN_BLOCK_PIXELS / 4;
constexpr size_t COLUMN_HEADER_BYTES = 512;  // keeps the payload on whole card sectors
constexpr size_t COLUMN_READ_BYTES = 4096;
constexpr uint32_t COLUMN_MAGIC = 0x31435850;  // "PXC1"

std::string columnCachePath(const std::string& cachePath) { return cachePath + ".col"; }

size_t columnCacheSize(const uint16_t width, const uint16_t height) {
  const size_t blocks = (width + COLUMN_BLOCK_PIXELS - 1U) / COLUMN_BLOCK_PIXELS;
  return COLUMN_HEADER_BYTES + blocks * COLUMN_BLOCK_BYTES * height;
}

void removeColumnCache(const std::string& cachePath) {
  const std::string path = columnCachePath(cachePath);
  if (Storage.exists(path.c_str())) Storage.remove(path.c_str());
}

bool openColumnCache(const std::string& cachePath, const uint16_t width, const uint16_t height, FsFile& file) {
  const std::string path = columnCachePath(cachePath);
  if (!Storage.exists(path.c_str()) || !Storage.openFileForRead("IMG", path, file)) return false;
  uint32_t magic = 0;
  uint16_t size[2] = {};
  if (file.size() == columnCacheSize(width, height) && file.read(&magic, 4) == 4 && file.read(size, 4) == 4 &&
      magic == COLUMN_MAGIC && size[0] == width && size[1] == height) {
    return true;
  }
  file.close();
  return false;
}

// Writes the sidecar from the open PXC. Several blocks are gathered per pass
// over the PXC, as many as memory allows; below 16 KB it would cost more
// reading than it saves.
bool buildColumnCache(FsFile& pxc, const std::string& cachePath, const uint16_t width, const uint16_t height) {
  const size_t rowBytes = (width + 3U) / 4U;
  const size_t blockBytes = COLUMN_BLOCK_BYTES * height;
  const int blocks = (width + COLUMN_BLOCK_PIXELS - 1) / COLUMN_BLOCK_PIXELS;

  std::unique_ptr<uint8_t, decltype(&free)> gather(nullptr, &free);
  size_t gatherBytes = 32 * 1024;
  for (; gatherBytes >= 16 * 1024; gatherBytes -= 8 * 1024) {
    if (!MemoryBudget::canAllocateInternal(gatherBytes + COLUMN_READ_BYTES, 24 * 1024)) continue;
    gather.reset(static_cast<uint8_t*>(malloc(gatherBytes)));
    if (gather) break;
  }
  const size_t rowsPerRead = COLUMN_READ_BYTES / rowBytes;
  std::unique_ptr<uint8_t, decltype(&free)> rows(static_cast<uint8_t*>(malloc(COLUMN_READ_BYTES)), &free);
  const int blocksPerPass = gather ? static_cast<int>(gatherBytes / blockBytes) : 0;
  if (!rows || rowsPerRead == 0 || blocksPerPass == 0) return false;

  FsFile out;
  if (!Storage.openFileForWrite("IMG", columnCachePath(cachePath), out)) return false;
  memset(rows.get(), 0, COLUMN_HEADER_BYTES);
  memcpy(rows.get(), &COLUMN_MAGIC, 4);
  memcpy(rows.get() + 4, &width, 2);
  memcpy(rows.get() + 6, &height, 2);
  bool ok = out.write(rows.get(), COLUMN_HEADER_BYTES) == COLUMN_HEADER_BYTES;

  for (int first = 0; ok && first < blocks; first += blocksPerPass) {
    const int count = std::min(blocksPerPass, blocks - first);
    memset(gather.get(), 0, count * blockBytes);
    ok = pxc.seek(4);
    for (size_t row = 0; ok && row < height; row += rowsPerRead) {
      const size_t rowCount = std::min(rowsPerRead, height - row);
      ok = pxc.read(rows.get(), rowCount * rowBytes) == static_cast<int>(rowCount * rowBytes);
      for (size_t r = 0; ok && r < rowCount; ++r) {
        const uint8_t* source = rows.get() + r * rowBytes;
        for (int b = 0; b < count; ++b) {
          const size_t offset = (first + b) * COLUMN_BLOCK_BYTES;
          memcpy(gather.get() + b * blockBytes + (row + r) * COLUMN_BLOCK_BYTES, source + offset,
                 std::min(COLUMN_BLOCK_BYTES, rowBytes - offset));
        }
      }
    }
    ok = ok && out.write(gather.get(), count * blockBytes) == count * blockBytes;
  }
  out.close();
  if (!ok) {
    LOG_ERR("IMG", "Column cache not written: %s", cachePath.c_str());
    removeColumnCache(cachePath);
  }
  return ok;
}

// Draws the clipped columns from the sidecar. False leaves the strip to the
// row-major path, which paints the same pixels again.
bool renderFromColumns(GfxRenderer& renderer, FsFile& file, const uint16_t height, const int x, const int y,
                       const CachedImageClip& clip, const bool imageGrayscale) {
  std::unique_ptr<uint8_t, decltype(&free)> buffer(static_cast<uint8_t*>(malloc(COLUMN_READ_BYTES)), &free);
  if (!buffer) return false;

  const size_t blockBytes = COLUMN_BLOCK_BYTES * height;
  const int firstBlock = clip.x0 / COLUMN_BLOCK_PIXELS;
  const int lastBlock = (clip.x1 - 1) / COLUMN_BLOCK_PIXELS;
  const size_t begin = COLUMN_HEADER_BYTES + firstBlock * blockBytes;
  const size_t end = COLUMN_HEADER_BYTES + (lastBlock + 1) * blockBytes;
  // Whole sectors from the start: the card layer then reads straight into the buffer.
  size_t position = begin & ~static_cast<size_t>(511);
  if (!file.seek(position)) return false;

  DirectPixelWriter pw;
  pw.init(renderer, imageGrayscale, !imageGrayscale);
  while (position < end) {
    const size_t bytes = std::min(COLUMN_READ_BYTES, end - position);
    if (file.read(buffer.get(), bytes) != static_cast<int>(bytes)) return false;
    // Block rows are 4 bytes in a file whose header and reads are multiples of 4,
    // so none is split between two reads.
    for (size_t i = position < begin ? begin - position : 0; i < bytes; i += COLUMN_BLOCK_BYTES) {
      const size_t cell = (position + i - COLUMN_HEADER_BYTES) / COLUMN_BLOCK_BYTES;
      const int row = static_cast<int>(cell % height);
      if (row < clip.y0 || row >= clip.y1) continue;
      const int left = static_cast<int>(cell / height) * COLUMN_BLOCK_PIXELS;
      pw.beginRow(y + row);
      const int to = std::min(clip.x1, left + COLUMN_BLOCK_PIXELS);
      for (int col = std::max(clip.x0, left); col < to; ++col) {
        const int inBlock = col - left;
        pw.writePixel(x + col, (buffer.get()[i + (inBlock >> 2)] >> (6 - (inBlock & 3) * 2)) & 0x03);
      }
    }
    position += bytes;
  }
  return true;
}

bool renderFromCache(GfxRenderer& renderer, const std::string& cachePath, int x, int y, int expectedWidth,
                     int expectedHeight, const bool imageGrayscale = true) {
  // Cache generation invalidates retained entries before overwriting a PXC
  // path, so repeated grayscale strips can avoid storage I/O entirely.
  if (auto* retained = findRetainedPxcEntry(cachePath, expectedWidth, expectedHeight)) {
    touchRetainedPxcEntry(*retained);
    return renderCachedPixels(renderer, retained->pixels.get(), retained->width, retained->height, x, y,
                              imageGrayscale);
  }

  FsFile cacheFile;
  if (!Storage.openFileForRead("IMG", cachePath, cacheFile)) {
    invalidateRetainedPxcPath(cachePath);
    return false;
  }

  uint16_t cachedWidth, cachedHeight;
  if (!readValidCacheHeader(cacheFile, expectedWidth, expectedHeight, cachedWidth, cachedHeight)) {
    LOG_ERR("IMG", "Invalid image cache: %s", cachePath.c_str());
    invalidateRetainedPxcPath(cachePath);
    cacheFile.close();
    return false;
  }

  const auto clip = cachedImageClip(renderer, x, y, cachedWidth, cachedHeight);
  if (clip.empty()) {
    cacheFile.close();
    return true;
  }

  const size_t bytesPerRow = (cachedWidth + 3U) / 4U;
  const size_t pixelBytes = bytesPerRow * cachedHeight;

  if (psramHeapAvailable() && pixelBytes <= MAX_RETAINED_PXC_BYTES) {
    RetainedPxcEntry* retained = prepareRetainedPxcEntry(pixelBytes);
    if (retained && cacheFile.seek(4) &&
        cacheFile.read(retained->pixels.get(), pixelBytes) == static_cast<int>(pixelBytes)) {
      retained->payloadBytes = pixelBytes;
      retained->width = cachedWidth;
      retained->height = cachedHeight;
      retained->path = cachePath;
      touchRetainedPxcEntry(*retained);
      cacheFile.close();
      LOG_INF("EPS", "Retained PXC in PSRAM: bytes=%u total=%u entries=2 dimensions=%ux%u",
              static_cast<unsigned>(pixelBytes), static_cast<unsigned>(retainedPxcCapacity), cachedWidth, cachedHeight);
      MemoryBudget::logEpubHeapPools("pxc retained");
      return renderCachedPixels(renderer, retained->pixels.get(), cachedWidth, cachedHeight, x, y, imageGrayscale);
    }
    // A short read must never leave an entry that could be mistaken for a
    // complete cache payload. Keep its allocation for a later retry.
    if (retained) forgetRetainedPxcContent(*retained);
    if (!cacheFile.seek(4)) {
      cacheFile.close();
      return false;
    }
  }

  const bool fewColumns = renderer.isStripTargetActive() && (clip.x1 - clip.x0) * 2 <= cachedWidth;
  if (fewColumns && pixelBytes >= 16 * 1024 && !psramHeapAvailable()) {
    FsFile columns;
    if (openColumnCache(cachePath, cachedWidth, cachedHeight, columns) ||
        (buildColumnCache(cacheFile, cachePath, cachedWidth, cachedHeight) &&
         openColumnCache(cachePath, cachedWidth, cachedHeight, columns))) {
      const bool drawn = renderFromColumns(renderer, columns, cachedHeight, x, y, clip, imageGrayscale);
      columns.close();
      if (drawn) {
        cacheFile.close();
        return true;
      }
    }
  }

  // Read several rows per SD access. A full-page image is re-rendered on every
  // grayscale strip pass (~14x per page), and a one-row-per-read loop here means
  // cachedHeight (~728) tiny reads through the storage mutex + SdFat each time —
  // the dominant cost of displaying an image page. Batching rows into a ~4KB
  // buffer cuts that to ~20 reads per pass without holding the whole image.
  const int bytesPerRowInt = (cachedWidth + 3) / 4;  // 2 bits per pixel, 4 pixels per byte
  const int rowsToRender = clip.y1 - clip.y0;
  int rowsPerRead = 4096 / bytesPerRowInt;
  if (rowsPerRead < 1) rowsPerRead = 1;
  if (rowsPerRead > rowsToRender) rowsPerRead = rowsToRender;
  uint8_t* readBuffer = (uint8_t*)malloc((size_t)rowsPerRead * bytesPerRowInt);
  if (!readBuffer) {
    // Fall back to a single-row buffer under memory pressure.
    rowsPerRead = 1;
    readBuffer = (uint8_t*)malloc(bytesPerRowInt);
  }
  if (!readBuffer) {
    LOG_ERR("IMG", "Failed to allocate row buffer");
    cacheFile.close();
    return false;
  }

  DirectPixelWriter pw;
  pw.init(renderer, imageGrayscale, !imageGrayscale);

  const size_t dataOffset = 4U + static_cast<size_t>(clip.y0) * static_cast<size_t>(bytesPerRowInt);
  if (!cacheFile.seek(dataOffset)) {
    LOG_ERR("IMG", "Cache seek error at row %d", clip.y0);
    free(readBuffer);
    cacheFile.close();
    return false;
  }

  int rowsInBuffer = 0;
  int bufferRow = 0;
  for (int row = clip.y0; row < clip.y1; row++) {
    if (bufferRow >= rowsInBuffer) {
      const int toRead = (clip.y1 - row < rowsPerRead) ? (clip.y1 - row) : rowsPerRead;
      const size_t bytes = (size_t)toRead * bytesPerRowInt;
      if (cacheFile.read(readBuffer, bytes) != static_cast<int>(bytes)) {
        LOG_ERR("IMG", "Cache read error at row %d", row);
        free(readBuffer);
        cacheFile.close();
        return false;
      }
      rowsInBuffer = toRead;
      bufferRow = 0;
    }

    const uint8_t* rowBuffer = readBuffer + (size_t)bufferRow * bytesPerRowInt;
    bufferRow++;

    const int destY = y + row;
    pw.beginRow(destY);
    // Clip before unpacking, including portrait strip columns. Row reads stay
    // sequential and batched; this reduces pixel work, not portrait SD bytes.
    for (int col = clip.x0; col < clip.x1; col++) {
      const int byteIdx = col >> 2;            // col / 4
      const int bitShift = 6 - (col & 3) * 2;  // MSB first within byte
      uint8_t pixelValue = (rowBuffer[byteIdx] >> bitShift) & 0x03;

      pw.writePixel(x + col, pixelValue);
    }
  }

  free(readBuffer);
  cacheFile.close();
  return true;
}

}  // namespace

bool ImageBlock::hasValidCache(const bool grayscale) const {
  const auto cachePath = getCachePath(imagePath, grayscale);
  FsFile cacheFile;
  if (!Storage.openFileForRead("IMG", cachePath, cacheFile)) {
    return false;
  }

  uint16_t cachedWidth, cachedHeight;
  const bool valid =
      readValidCacheHeader(cacheFile, cachePixels(width), cachePixels(height), cachedWidth, cachedHeight);
  cacheFile.close();
  return valid;
}

void ImageBlock::setCachePixelScale(const float scale) { cachePixelScale = scale > 0.0f ? scale : 1.0f; }

void ImageBlock::prepareCache(const bool grayscale) const {
  if (hasValidCache(grayscale)) {
    LOG_DBG("IMG", "Local image cache hit: %s", imagePath.c_str());
    return;
  }
  if (sourcePath.empty()) return;
  const std::string cache = getCachePath(imagePath, grayscale);
  // Seed/extract replaces this path's PXC payload. Invalidate before it is
  // regenerated so a retained previous payload cannot outlive that write.
  invalidateRetainedPxcPath(cache);
  removeColumnCache(cache);
  // Bundled optimizer pixels are already four-level output, not luminance.
  if (grayscale && seedCacheFn) {
    Storage.remove((cache + ".optimizer.tmp").c_str());
    // The sidecar holds final panel pixels: it fits only at the box's panel size.
    if (seedCacheFn(extractContext, sourcePath.c_str(), cachePixels(width), cachePixels(height), cache.c_str())) {
      return;
    }
  }
  // JPEG/PNG may decode straight from PSRAM in render(); GIF keeps its file path.
  if (loadFn && psramHeapAvailable() && ImageDecoderFactory::supportsMemorySource(imagePath)) return;
  if (extractFn && !Storage.exists(imagePath.c_str()) &&
      !extractFn(extractContext, sourcePath.c_str(), imagePath.c_str())) {
    LOG_ERR("IMG", "Image preflight extraction failed: %s", sourcePath.c_str());
  }
}

bool ImageBlock::needsDecode(const bool grayscale) const {
  return !imageFailedThisSession(imagePath, grayscale) && !hasValidCache(grayscale);
}

void ImageBlock::clearSessionRenderFailures() {
  failedImageCount = 0;
  releaseSessionPixelCache();
}

void ImageBlock::releaseSessionPixelCache() {
  retainedPxcCapacity = 0;
  retainedPxcUseClock = 0;
  for (auto& entry : retainedPxcEntries) {
    entry.pixels.reset();
    entry.capacity = 0;
    entry.payloadBytes = 0;
    entry.width = 0;
    entry.height = 0;
    entry.lastUse = 0;
    entry.path.clear();
  }
}

void ImageBlock::renderPlaceholder(GfxRenderer& renderer, const int x, const int y, const bool foregroundBlack) const {
  renderer.fillRect(x, y, width, height, foregroundBlack);
  if (width > 2 && height > 2) {
    renderer.fillRect(x + 1, y + 1, width - 2, height - 2, !foregroundBlack);
  }
}

bool ImageBlock::render(GfxRenderer& renderer, const int logicalX, const int logicalY, const bool foregroundBlack,
                        const bool imageGrayscale) {
  // The font-prewarm scan pass only accumulates glyphs; an image contributes
  // none, and its DirectPixelWriter output bypasses the renderer's scan-mode
  // suppression, so it would otherwise do a full (discarded) cache render every
  // page view. Skip it here. The image still draws in the real BW/grayscale
  // passes; on first view this just moves the one-time decode to the BW pass.
  FontCacheManager* fcm = renderer.getFontCacheManager();
  if (fcm && fcm->isScanning()) return true;

  // The decoders write panel pixels straight into the framebuffer, so decode at
  // the physical size of the laid-out box and draw it in physical coordinates.
  // Everything below (screen bounds, strip clipping, the PXC cache) is in
  // panel pixels too.
  int x = logicalX, y = logicalY, width = this->width, height = this->height;
  renderer.physicalRect(x, y, width, height);
  const GfxRenderer::PhysicalScope physical(renderer);
  const auto placeholder = [&]() {
    renderer.fillRect(x, y, width, height, foregroundBlack);
    if (width > 2 && height > 2) renderer.fillRect(x + 1, y + 1, width - 2, height - 2, !foregroundBlack);
  };

  const int screenWidth = renderer.getScreenWidth();
  const int screenHeight = renderer.getScreenHeight();

  if (width <= 0 || height <= 0) {
    LOG_ERR("IMG", "Invalid image size: %dx%d", width, height);
    return true;
  }

  // Reject only fully off-screen images. Decoders and cache rendering clip
  // partially visible images to the logical screen bounds.
  if (x >= screenWidth || y >= screenHeight || x + width <= 0 || y + height <= 0) {
    LOG_ERR("IMG", "Invalid render position: (%d,%d) size (%dx%d) screen (%dx%d)", x, y, width, height, screenWidth,
            screenHeight);
    return true;
  }
  const bool fullyOnScreen = x >= 0 && y >= 0 && x + width <= screenWidth && y + height <= screenHeight;

  // Tiled grayscale (#2190): skip the whole image when it doesn't touch the
  // active band. The per-pixel writer already clips off-band pixels, but without
  // this each of the ~7 bands per plane re-ran the full cache load / pixel walk
  // and discarded the result — the dominant cost of AA on image pages. The check
  // is orientation-aware and returns true when no strip is active, so the BW
  // pass and non-tiled controllers render the image exactly as before.
  if (!renderer.glyphIntersectsStrip(x, y, x + width - 1, y + height - 1)) {
    return true;
  }

  // Inverted pages have no grayscale overlay; use the monochrome cache.
  const bool grayscale = imageGrayscale && !renderer.isDisplayInverted();
  std::string cachePath = getCachePath(imagePath, grayscale);
  if (renderFromCache(renderer, cachePath, x, y, width, height, grayscale)) {
    renderer.preserveImagePolarity(x, y, width, height);
    return true;  // Successfully rendered from cache
  }

  if (imageFailedThisSession(imagePath, grayscale)) {
    placeholder();
    return true;
  }

  // A grayscale plane must replay the exact cached quantization used by BW.
  // Regenerating after a cache read failure can choose a different low-memory
  // fallback. Let the reader discard the whole gray pass instead.
  if (renderer.getRenderMode() != GfxRenderer::BW) {
    LOG_ERR("IMG", "Grayscale cache replay failed: %s", cachePath.c_str());
    return false;
  }

  // Retain only this image's compressed source until its decoder returns.
  HeapByteBuffer source;
  size_t sourceSize = 0;
  if (!sourcePath.empty() && !Storage.exists(imagePath.c_str())) {
    if (loadFn && ImageDecoderFactory::supportsMemorySource(imagePath))
      source = loadFn(extractContext, sourcePath.c_str(), sourceSize);
    if (!source && extractFn && !extractFn(extractContext, sourcePath.c_str(), imagePath.c_str())) {
      LOG_ERR("IMG", "Image extraction failed: %s", sourcePath.c_str());
      rememberImageFailure(imagePath, grayscale);
      placeholder();
      return true;
    }
  }
  if (!source) {
    FsFile file;
    const bool opened = Storage.openFileForRead("IMG", imagePath, file);
    const size_t fileSize = opened ? file.size() : 0;
    file.close();
    if (fileSize == 0) {
      LOG_ERR("IMG", "Missing or empty image: %s", imagePath.c_str());
      rememberImageFailure(imagePath, grayscale);
      placeholder();
      return true;
    }
  }

  RenderConfig config;
  config.sourceData = source.get();
  config.sourceSize = sourceSize;
  config.x = x;
  config.y = y;
  config.maxWidth = width;
  config.maxHeight = height;
  config.useGrayscale = grayscale;
  config.finalMonochrome = !grayscale;
  config.useDithering = true;
  config.performanceMode = false;
  config.useExactDimensions = true;  // Use pre-calculated dimensions to avoid rounding mismatches
  if (fullyOnScreen) {
    // The decoder will replace this PXC path. Drop any retained payload first
    // so the next grayscale pass cannot draw its previous generation.
    invalidateRetainedPxcPath(cachePath);
    removeColumnCache(cachePath);
    config.cachePath = cachePath;  // Enable caching during decode
  }

  ImageToFramebufferDecoder* decoder = ImageDecoderFactory::getDecoder(imagePath);
  if (!decoder) {
    LOG_ERR("IMG", "No decoder found for image: %s", imagePath.c_str());
    rememberImageFailure(imagePath, grayscale);
    placeholder();
    return true;
  }

  bool success = decoder->decodeToFramebuffer(imagePath, renderer, config);
  if (!success) {
    LOG_ERR("IMG", "Failed to decode image: %s", imagePath.c_str());
    rememberImageFailure(imagePath, grayscale);
    placeholder();
    return true;
  }

  renderer.preserveImagePolarity(x, y, width, height);
  return true;
}

bool ImageBlock::serialize(Print& file) {
  return serialization::tryWriteString(file, imagePath) && serialization::tryWriteString(file, sourcePath) &&
         serialization::tryWritePod(file, width) && serialization::tryWritePod(file, height);
}

std::unique_ptr<ImageBlock> ImageBlock::deserialize(FsFile& file) {
  std::string path;
  if (!serialization::tryReadString(file, path)) {
    LOG_ERR("IMG", "Deserialization failed: could not read image path");
    return nullptr;
  }
  std::string source;
  if (!serialization::tryReadString(file, source)) {
    LOG_ERR("IMG", "Deserialization failed: could not read image source path");
    return nullptr;
  }
  int16_t w, h;
  if (!serialization::tryReadPod(file, w) || !serialization::tryReadPod(file, h)) {
    LOG_ERR("IMG", "Deserialization failed: truncated image metadata");
    return nullptr;
  }

  auto* imageBlock = new (std::nothrow) ImageBlock(std::move(path), std::move(source), w, h);
  if (!imageBlock) {
    LOG_ERR("IMG", "Deserialization failed: could not allocate ImageBlock");
    return nullptr;
  }
  return std::unique_ptr<ImageBlock>(imageBlock);
}
