#pragma once
#include <Memory.h>

#include <cstddef>
#include <cstdint>
#include <memory>

// Full decode of the brightness channel of a progressive JPEG (SOF2). JPEGDEC
// reads only the first scan of these, one value per 8x8 block, which turns a
// small book cover into a few blurred spots.
//
// Every coefficient of the channel stays in memory until the last scan is read:
// two bytes per pixel, in PSRAM where the board has it. load() says no without
// room for that, and the caller keeps the coarse decode.
class ProgressiveLuma {
 public:
  using ReadFn = int (*)(void* source, uint8_t* out, int length);  // bytes read, 0 at the end

  // Reads the whole file from its first byte. False for anything that is not a
  // progressive JPEG with a full-resolution first channel, or without memory.
  bool load(ReadFn read, void* source);
  int width() const { return width_; }
  int height() const { return height_; }

  // The picture reduced by 1, 2, 4 or 8, top to bottom in bands of 8 / denominator
  // rows: band(context, pixels, y, rows), each row scaledWidth(denominator) long.
  int scaledWidth(int denominator) const { return (width_ + denominator - 1) / denominator; }
  int scaledHeight(int denominator) const { return (height_ + denominator - 1) / denominator; }
  using BandFn = bool (*)(void* context, uint8_t* pixels, int y, int rows);
  bool draw(int denominator, BandFn band, void* context) const;

 private:
  struct Huffman {
    int32_t maxCode[18];
    int32_t valueOffset[17];
    uint8_t values[256];
    uint16_t quick[256];  // length << 8 | value for codes of up to 8 bits
    bool valid;
  };
  struct Component {
    uint8_t id, h, v, quant, dc, ac;
    int prediction;
  };
  struct Work {  // freed once the coefficients are complete
    Huffman dc[4], ac[4];
    uint8_t input[1024];
  };

  int nextByte();
  int nextWord();
  void fill();
  int nextBit() { return takeBits(1); }
  int takeBits(int count);
  int symbol(const Huffman& table);
  static int extend(int value, int count) { return value < (1 << (count - 1)) ? value - (1 << count) + 1 : value; }
  bool readTables(int length);
  bool readHuffman(int length);
  bool readFrame();
  bool readScan();
  bool restart();
  void decodeBlock(int16_t* block, Component& component);
  void acFirst(int16_t* block, const Huffman& table);
  void acRefine(int16_t* block, const Huffman& table);
  int16_t* blockAt(int x, int y) { return reinterpret_cast<int16_t*>(rows_[y].get()) + x * 64; }

  std::unique_ptr<Work> work_;
  std::unique_ptr<HeapByteBuffer[]> rows_;
  int width_ = 0, height_ = 0;
  int blocksWide_ = 0, blocksHigh_ = 0;  // padded to whole MCUs
  uint16_t quant_[4][64] = {};
  Component components_[4] = {};
  int componentCount_ = 0;
  int restartInterval_ = 0;

  ReadFn read_ = nullptr;
  void* source_ = nullptr;
  int inputSize_ = 0, inputAt_ = 0;
  bool ended_ = false;
  uint32_t bitBuffer_ = 0;
  int bitCount_ = 0;
  int marker_ = 0;  // met inside a scan: the bits after it are zeros
  int spectralStart_ = 0, spectralEnd_ = 0, high_ = 0, low_ = 0;
  int endOfBandRun_ = 0;
};
