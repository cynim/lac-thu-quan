#include <HalStorage.h>
#include <PngToBmpConverter.h>
#include <gtest/gtest.h>

#include <fstream>
#include <iterator>

namespace {
// A light 40x120 picture with a dark square in the middle (x 10-29, y 60-79).
// Every row but the first is stored as its difference from the row above.
void convert(const int width, const int height) {
  std::ifstream input(std::string(PNG_FIXTURE_DIR) + "/up-filter-rgba.png", std::ios::binary);
  ASSERT_TRUE(input.is_open());
  Storage.reset();
  Storage.put("cover", {std::istreambuf_iterator<char>(input), {}});
  FsFile png, output;
  ASSERT_TRUE(Storage.openFileForRead("TEST", "cover", png));
  ASSERT_TRUE(Storage.openFileForWrite("TEST", "thumb", output));
  ASSERT_TRUE(PngToBmpConverter::pngFileTo1BitBmpStreamWithSize(png, output, width, height));
  output.close();
  png.close();
  ASSERT_EQ(Storage.bytes("thumb").size(), 62u + static_cast<size_t>((width + 31) / 32 * 4 * height));
}

bool isWhite(const int width, const int x, const int y) {
  return (Storage.bytes("thumb")[62 + y * ((width + 31) / 32 * 4) + x / 8] >> (7 - x % 8)) & 1;
}

// The rows that a crop leaves out still carry the picture that later rows build on.
TEST(PngThumbnail, RowsCutOffAtTheTopStillFeedTheNextRows) {
  convert(20, 40);  // shrunk to half, 20 source rows cut off above and below
  EXPECT_TRUE(isWhite(20, 1, 1));
  EXPECT_TRUE(isWhite(20, 18, 38));
  EXPECT_FALSE(isWhite(20, 10, 25));
}

TEST(PngThumbnail, EnlargesACroppedPicture) {
  convert(80, 160);  // doubled, 20 source rows cut off above and below
  EXPECT_TRUE(isWhite(80, 2, 2));
  EXPECT_TRUE(isWhite(80, 77, 157));
  EXPECT_FALSE(isWhite(80, 40, 100));
}

TEST(PngThumbnail, KeepsAPictureOfTheRightSize) {
  convert(40, 120);
  EXPECT_TRUE(isWhite(40, 2, 2));
  EXPECT_FALSE(isWhite(40, 20, 70));
}
}  // namespace
