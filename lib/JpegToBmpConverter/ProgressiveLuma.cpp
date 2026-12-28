#include "ProgressiveLuma.h"

#include <Logging.h>

#include <algorithm>
#include <cstring>

namespace {
constexpr uint8_t kZigzag[64] = {0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,  12, 19, 26, 33, 40, 48,
                                 41, 34, 27, 20, 13, 6,  7,  14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23,
                                 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

// cos((2x + 1) u pi / 16) * c(u) / 2, 13 fractional bits.
constexpr int16_t kCos[8][8] = {
    {2896, 4017, 3784, 3406, 2896, 2276, 1567, 799},     {2896, 3406, 1567, -799, -2896, -4017, -3784, -2276},
    {2896, 2276, -1567, -4017, -2896, 799, 3784, 3406},  {2896, 799, -3784, -2276, 2896, 3406, -1567, -4017},
    {2896, -799, -3784, 2276, 2896, -3406, -1567, 4017}, {2896, -2276, -1567, 4017, -2896, -799, 3784, -3406},
    {2896, -3406, 1567, 799, -2896, 4017, -3784, 2276},  {2896, -4017, 3784, -3406, 2896, -2276, 1567, -799}};

// Left free beside the coefficients: the caller's scaler, dither rows and file buffers.
constexpr size_t kPsramReserve = 512 * 1024;
constexpr size_t kInternalReserve = 56 * 1024;

void inverseTransform(const int16_t* block, const uint16_t* quant, uint8_t out[64]) {
  int32_t columns[64];
  uint8_t rowsUsed = 0;
  for (int v = 0; v < 8; ++v) {
    int32_t row[8];
    int last = -1;
    for (int u = 0; u < 8; ++u) {
      row[u] = static_cast<int32_t>(block[v * 8 + u]) * quant[v * 8 + u];
      if (row[u]) last = u;
    }
    if (last < 0) continue;
    rowsUsed |= 1 << v;
    for (int x = 0; x < 8; ++x) {
      int32_t sum = 0;
      for (int u = 0; u <= last; ++u) sum += row[u] * kCos[x][u];
      columns[v * 8 + x] = (sum + (1 << 8)) >> 9;  // 4 fractional bits left
    }
  }
  for (int y = 0; y < 8; ++y) {
    for (int x = 0; x < 8; ++x) {
      int32_t sum = 0;
      for (int v = 0; v < 8; ++v) {
        if (rowsUsed & (1 << v)) sum += columns[v * 8 + x] * kCos[y][v];
      }
      out[y * 8 + x] = static_cast<uint8_t>(std::clamp<int32_t>(((sum + (1 << 16)) >> 17) + 128, 0, 255));
    }
  }
}
}  // namespace

int ProgressiveLuma::nextByte() {
  if (inputAt_ >= inputSize_) {
    inputSize_ = ended_ ? 0 : read_(source_, work_->input, sizeof(work_->input));
    inputAt_ = 0;
    if (inputSize_ <= 0) {
      inputSize_ = 0;
      ended_ = true;
      return -1;
    }
  }
  return work_->input[inputAt_++];
}

int ProgressiveLuma::nextWord() {
  const int high = nextByte();
  const int low = nextByte();
  return high < 0 || low < 0 ? -1 : high << 8 | low;
}

void ProgressiveLuma::fill() {
  while (bitCount_ <= 24) {
    int next = 0;
    if (!marker_) {
      next = nextByte();
      if (next < 0) {
        marker_ = 0xD9;
        next = 0;
      } else if (next == 0xFF) {
        int code = nextByte();
        while (code == 0xFF) code = nextByte();
        if (code != 0) {
          marker_ = code < 0 ? 0xD9 : code;
          next = 0;
        }
      }
    }
    bitBuffer_ |= static_cast<uint32_t>(next) << (24 - bitCount_);
    bitCount_ += 8;
  }
}

int ProgressiveLuma::takeBits(const int count) {
  if (count == 0) return 0;
  if (bitCount_ < count) fill();
  const int value = static_cast<int>(bitBuffer_ >> (32 - count));
  bitBuffer_ <<= count;
  bitCount_ -= count;
  return value;
}

int ProgressiveLuma::symbol(const Huffman& table) {
  if (bitCount_ < 16) fill();
  const uint16_t quick = table.quick[bitBuffer_ >> 24];
  if (quick) {
    takeBits(quick >> 8);
    return quick & 0xFF;
  }
  for (int length = 9; length <= 16; ++length) {
    const int32_t code = static_cast<int32_t>(bitBuffer_ >> (32 - length));
    if (code <= table.maxCode[length]) {
      takeBits(length);
      return table.values[(code + table.valueOffset[length]) & 0xFF];
    }
  }
  takeBits(16);  // no such code: damaged data
  return 0;
}

bool ProgressiveLuma::readTables(int length) {
  while (length > 0) {
    const int info = nextByte();
    if (info < 0 || (info & 15) > 3) return false;
    const bool wide = info >> 4;
    for (int i = 0; i < 64; ++i) {
      const int value = wide ? nextWord() : nextByte();
      if (value < 0) return false;
      quant_[info & 3][kZigzag[i]] = static_cast<uint16_t>(value);
    }
    length -= wide ? 129 : 65;
  }
  return length == 0;
}

bool ProgressiveLuma::readHuffman(int length) {
  while (length > 0) {
    const int info = nextByte();
    if (info < 0 || (info & 15) > 3 || (info >> 4) > 1) return false;
    Huffman& table = (info >> 4 ? work_->ac : work_->dc)[info & 3];
    memset(&table, 0, sizeof(table));
    uint8_t counts[17] = {};
    int total = 0;
    for (int i = 1; i <= 16; ++i) {
      const int count = nextByte();
      if (count < 0) return false;
      counts[i] = static_cast<uint8_t>(count);
      total += count;
    }
    if (total > 256) return false;
    for (int i = 0; i < total; ++i) {
      const int value = nextByte();
      if (value < 0) return false;
      table.values[i] = static_cast<uint8_t>(value);
    }
    int code = 0, index = 0;
    for (int bitsUsed = 1; bitsUsed <= 16; ++bitsUsed) {
      if (code + counts[bitsUsed] > (1 << bitsUsed)) return false;
      table.valueOffset[bitsUsed] = index - code;
      for (int i = 0; i < counts[bitsUsed]; ++i, ++code, ++index) {
        if (bitsUsed > 8) continue;
        const int first = code << (8 - bitsUsed);
        for (int j = 0; j < 1 << (8 - bitsUsed); ++j) {
          table.quick[first + j] = static_cast<uint16_t>(bitsUsed << 8 | table.values[index]);
        }
      }
      table.maxCode[bitsUsed] = counts[bitsUsed] ? code - 1 : -1;
      code <<= 1;
    }
    table.valid = true;
    length -= 17 + total;
  }
  return length == 0;
}

bool ProgressiveLuma::readFrame() {
  if (rows_ || nextByte() != 8) return false;
  height_ = nextWord();
  width_ = nextWord();
  componentCount_ = nextByte();
  if (width_ <= 0 || height_ <= 0 || width_ > 4096 || height_ > 4096) return false;
  if (componentCount_ < 1 || componentCount_ > 4) return false;
  int maxH = 1, maxV = 1;
  for (int i = 0; i < componentCount_; ++i) {
    Component& c = components_[i];
    const int id = nextByte(), sampling = nextByte(), quant = nextByte();
    if (quant < 0 || quant > 3) return false;
    c.id = static_cast<uint8_t>(id);
    c.h = static_cast<uint8_t>(sampling >> 4);
    c.v = static_cast<uint8_t>(sampling & 15);
    c.quant = static_cast<uint8_t>(quant);
    if (c.h < 1 || c.h > 4 || c.v < 1 || c.v > 4) return false;
    maxH = std::max<int>(maxH, c.h);
    maxV = std::max<int>(maxV, c.v);
  }
  if (components_[0].h != maxH || components_[0].v != maxV) return false;
  blocksWide_ = (width_ + 8 * maxH - 1) / (8 * maxH) * maxH;
  blocksHigh_ = (height_ + 8 * maxV - 1) / (8 * maxV) * maxV;

  const size_t rowBytes = static_cast<size_t>(blocksWide_) * 64 * sizeof(int16_t);
  const size_t total = rowBytes * blocksHigh_;
  const bool psram = psramHeapAvailable();
  const auto heap = byteHeapSnapshot(psram ? MemoryPool::Psram : MemoryPool::Internal);
  const size_t reserve = psram ? kPsramReserve : kInternalReserve;
  if (heap.free < reserve || heap.free - reserve < total || heap.largest < rowBytes) {
    LOG_INF("JPG", "Progressive %dx%d needs %u bytes, %u free: coarse decode", width_, height_,
            static_cast<unsigned>(total), static_cast<unsigned>(heap.free));
    return false;
  }
  rows_ = makeUniqueNoThrow<HeapByteBuffer[]>(blocksHigh_);
  if (!rows_) return false;
  for (int y = 0; y < blocksHigh_; ++y) {
    rows_[y] = psram ? makePsramByteBufferNoThrow(rowBytes) : makeHeapByteBufferNoThrow(rowBytes);
    if (!rows_[y]) return false;
    memset(rows_[y].get(), 0, rowBytes);
  }
  return true;
}

void ProgressiveLuma::acFirst(int16_t* block, const Huffman& table) {
  if (endOfBandRun_ > 0) {
    --endOfBandRun_;
    return;
  }
  for (int k = spectralStart_; k <= spectralEnd_; ++k) {
    const int code = symbol(table);
    const int run = code >> 4, size = code & 15;
    if (size) {
      k += run;
      const int value = extend(takeBits(size), size) * (1 << low_);
      if (k > spectralEnd_) return;
      if (block) block[kZigzag[k]] = static_cast<int16_t>(value);
    } else if (run == 15) {
      k += 15;
    } else {
      endOfBandRun_ = (1 << run) - 1 + takeBits(run);
      return;
    }
  }
}

void ProgressiveLuma::acRefine(int16_t* block, const Huffman& table) {
  const int16_t step = static_cast<int16_t>(1 << low_);
  const auto refine = [&](int16_t& value) {
    if (nextBit() && (value & step) == 0) value = static_cast<int16_t>(value + (value > 0 ? step : -step));
  };
  int k = spectralStart_;
  if (endOfBandRun_ == 0) {
    while (k <= spectralEnd_) {
      const int code = symbol(table);
      int run = code >> 4;
      int16_t fresh = 0;
      if (code & 15) {
        fresh = nextBit() ? step : static_cast<int16_t>(-step);
      } else if (run < 15) {
        endOfBandRun_ = (1 << run) + takeBits(run);
        break;
      }
      for (; k <= spectralEnd_; ++k) {
        int16_t& value = block[kZigzag[k]];
        if (value) {
          refine(value);
        } else if (run-- == 0) {
          value = fresh;
          ++k;
          break;
        }
      }
      if (marker_ && bitCount_ <= 0) return;
    }
  }
  if (endOfBandRun_ > 0) {
    for (; k <= spectralEnd_; ++k) {
      int16_t& value = block[kZigzag[k]];
      if (value) refine(value);
    }
    --endOfBandRun_;
  }
}

void ProgressiveLuma::decodeBlock(int16_t* block, Component& component) {
  if (spectralStart_ > 0) {
    if (high_ == 0) {
      acFirst(block, work_->ac[component.ac]);
    } else {
      acRefine(block, work_->ac[component.ac]);
    }
    return;
  }
  if (high_ == 0) {
    const int size = symbol(work_->dc[component.dc]) & 15;
    if (size) component.prediction += extend(takeBits(size), size);
    if (block) block[0] = static_cast<int16_t>(component.prediction * (1 << low_));
  } else if (nextBit() && block) {
    block[0] = static_cast<int16_t>(block[0] | 1 << low_);
  }
}

bool ProgressiveLuma::restart() {
  bitBuffer_ = 0;
  bitCount_ = 0;
  while (!marker_) {
    int next = nextByte();
    if (next < 0) return false;
    if (next != 0xFF) continue;
    while (next == 0xFF) next = nextByte();
    if (next < 0) return false;
    marker_ = next;
  }
  if (marker_ < 0xD0 || marker_ > 0xD7) return false;
  marker_ = 0;
  endOfBandRun_ = 0;
  for (auto& c : components_) c.prediction = 0;
  return true;
}

bool ProgressiveLuma::readScan() {
  const int count = nextByte();
  if (!rows_ || count < 1 || count > componentCount_) return false;
  int chosen[4] = {};
  bool luma = false;
  for (int i = 0; i < count; ++i) {
    const int id = nextByte(), tables = nextByte();
    if (tables < 0) return false;
    int index = 0;
    while (index < componentCount_ && components_[index].id != id) ++index;
    if (index == componentCount_ || (tables >> 4) > 3 || (tables & 15) > 3) return false;
    components_[index].dc = static_cast<uint8_t>(tables >> 4);
    components_[index].ac = static_cast<uint8_t>(tables & 15);
    components_[index].prediction = 0;
    chosen[i] = index;
    luma |= index == 0;
  }
  spectralStart_ = nextByte();
  spectralEnd_ = nextByte();
  const int approximation = nextByte();
  if (approximation < 0 || spectralStart_ > 63 || spectralEnd_ > 63 || spectralEnd_ < spectralStart_) return false;
  high_ = approximation >> 4;
  low_ = approximation & 15;
  if (low_ > 13 || (spectralStart_ > 0 && count != 1) || (spectralStart_ == 0 && spectralEnd_ != 0)) return false;
  bitBuffer_ = 0;
  bitCount_ = 0;
  marker_ = 0;
  endOfBandRun_ = 0;
  if (!luma) return true;  // color: the caller looks for the next marker
  for (int i = 0; i < count; ++i) {
    const Component& c = components_[chosen[i]];
    if (spectralStart_ > 0 ? !work_->ac[c.ac].valid : high_ == 0 && !work_->dc[c.dc].valid) return false;
  }

  int left = restartInterval_;
  const auto unitDone = [&](const bool last) {
    if (!restartInterval_ || --left > 0 || last) return true;
    left = restartInterval_;
    return restart();
  };
  if (count == 1) {  // one channel: its own blocks, without the padding
    const int wide = (width_ + 7) / 8, high = (height_ + 7) / 8;
    for (int y = 0; y < high; ++y) {
      for (int x = 0; x < wide; ++x) {
        decodeBlock(blockAt(x, y), components_[0]);
        if (!unitDone(y == high - 1 && x == wide - 1)) return true;  // cut short: keep what is there
      }
    }
    return true;
  }
  const int h = components_[0].h, v = components_[0].v;
  for (int my = 0; my < blocksHigh_ / v; ++my) {
    for (int mx = 0; mx < blocksWide_ / h; ++mx) {
      for (int i = 0; i < count; ++i) {
        Component& c = components_[chosen[i]];
        for (int by = 0; by < c.v; ++by) {
          for (int bx = 0; bx < c.h; ++bx) {
            decodeBlock(chosen[i] == 0 ? blockAt(mx * h + bx, my * v + by) : nullptr, c);
          }
        }
      }
      if (!unitDone(my == blocksHigh_ / v - 1 && mx == blocksWide_ / h - 1)) return true;
    }
  }
  return true;
}

bool ProgressiveLuma::load(const ReadFn read, void* source) {
  read_ = read;
  source_ = source;
  work_ = makeUniqueNoThrow<Work>();
  if (!work_) return false;
  memset(work_.get(), 0, sizeof(Work));
  bool scanned = false;
  bool ok = nextByte() == 0xFF && nextByte() == 0xD8;
  while (ok) {
    int code = marker_;
    marker_ = 0;
    // The next marker; after a scan that was not read this passes over its data.
    while (code == 0 || (code >= 0xD0 && code <= 0xD7)) {
      int next = nextByte();
      while (next >= 0 && next != 0xFF) next = nextByte();
      while (next == 0xFF) next = nextByte();
      code = next;
      if (next < 0) break;
    }
    if (code < 0 || code == 0xD9) break;
    if (code == 0xD8 || code == 0x01) continue;
    int length = nextWord() - 2;
    if (length < 0) break;
    if (code == 0xDB) {
      ok = readTables(length);
    } else if (code == 0xC4) {
      ok = readHuffman(length);
    } else if (code == 0xC2) {
      ok = readFrame();
    } else if (code == 0xDD) {
      restartInterval_ = nextWord();
      ok = restartInterval_ >= 0;
    } else if (code == 0xDA) {
      ok = readScan();
      scanned |= ok;
    } else if (code >= 0xC0 && code <= 0xCF) {
      ok = false;  // another kind of JPEG
    } else {
      while (length-- > 0 && nextByte() >= 0) {
      }
    }
  }
  work_.reset();
  if (!scanned) rows_.reset();
  return scanned;  // a damaged end still leaves the scans before it
}

bool ProgressiveLuma::draw(const int denominator, const BandFn band, void* context) const {
  if (!rows_ || (denominator != 1 && denominator != 2 && denominator != 4 && denominator != 8)) return false;
  const int cell = 8 / denominator;
  const int stride = scaledWidth(denominator), outHeight = scaledHeight(denominator);
  const int wide = (width_ + 7) / 8, high = (height_ + 7) / 8;
  auto pixels = makeHeapByteBufferNoThrow(static_cast<size_t>(stride) * cell);
  if (!pixels) return false;
  const uint16_t* quant = quant_[components_[0].quant];
  for (int by = 0; by < high; ++by) {
    const auto* blocks = reinterpret_cast<const int16_t*>(rows_[by].get());
    for (int bx = 0; bx < wide; ++bx) {
      uint8_t block[64];
      inverseTransform(blocks + bx * 64, quant, block);
      for (int y = 0; y < cell; ++y) {
        for (int x = 0; x < cell && bx * cell + x < stride; ++x) {
          int sum = 0;
          for (int sy = 0; sy < denominator; ++sy) {
            for (int sx = 0; sx < denominator; ++sx) sum += block[(y * denominator + sy) * 8 + x * denominator + sx];
          }
          pixels[y * stride + bx * cell + x] = static_cast<uint8_t>(sum / (denominator * denominator));
        }
      }
    }
    const int y = by * cell;
    if (y < outHeight && !band(context, pixels.get(), y, std::min(cell, outHeight - y))) return false;
  }
  return true;
}
