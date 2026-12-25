#include "NavHint.h"

#include <GfxRenderer.h>

#include <cstring>

#include "components/UiAppHelpers.h"
#include "components/icons/navIcons.h"

namespace {
struct ShortWord {
  const char* full;
  const char* brief;           // null: there is no good short word
  const freeink::Icon* icon;  // used when the text does not fit
};

// Matched by text: the same translation also names a setting or a menu row
// elsewhere, where there is room for all of it.
constexpr ShortWord kShortWords[] = {
    {"Trang trước", "Trước", nullptr},
    {"Trang sau", "Sau", nullptr},
    {"Tải xuống", "Tải", nullptr},
    {"Tiếp theo", "Tiếp", nullptr},
    {"Chỉnh sửa", "Sửa", nullptr},
    {"Xem trước", "Xem", nullptr},
    {"Xác nhận", "OK", nullptr},
    {"Thay đổi", "Đổi", nullptr},
    {"Tìm kiếm", "Tìm", nullptr},
    {"Bỏ qua sách", "Bỏ qua", nullptr},
    {"Ngắt kết nối ổ USB", "Ngắt", nullptr},
    {"Đăng nhập", nullptr, &icon_nav_sign_in_24},
    {"Cập nhật", nullptr, &icon_nav_update_24},
    {"Thư viện", nullptr, &icon_nav_library_24},
    {"Previous Page", "Prev", nullptr},
    {"Next Page", "Next", nullptr},
};

const ShortWord* findShortWord(const char* label) {
  for (const auto& word : kShortWords) {
    if (strcmp(word.full, label) == 0) return &word;
  }
  return nullptr;
}

constexpr char kBackArrow[] = "« ";
}  // namespace

const char* shortNavWord(const char* label) {
  if (label == nullptr) return "";
  const ShortWord* word = findShortWord(label);
  return word != nullptr && word->brief != nullptr ? word->brief : label;
}

NavHint fitNavHint(const GfxRenderer& renderer, const int font, const char* label, const int width) {
  NavHint hint;
  if (label == nullptr || *label == '\0') return hint;

  const size_t arrowLength = strlen(kBackArrow);
  const bool arrow = strncmp(label, kBackArrow, arrowLength) == 0;
  const char* core = arrow ? label + arrowLength : label;
  const char* brief = shortNavWord(core);
  const auto fits = [&](const std::string& text) { return renderer.getTextWidth(font, text.c_str()) <= width; };

  hint.text = arrow ? std::string(kBackArrow) + brief : std::string(brief);
  if (fits(hint.text)) return hint;
  if (arrow) {
    hint.text = brief;
    if (fits(hint.text)) return hint;
  }
  const ShortWord* word = findShortWord(core);
  if (word != nullptr && word->icon != nullptr) {
    hint.text.clear();
    hint.icon = word->icon;
    return hint;
  }
  hint.text = renderer.truncatedText(font, brief, width);
  return hint;
}

int NavHint::width(const GfxRenderer& renderer, const int font) const {
  if (icon != nullptr) return icon->w;
  return text.empty() ? 0 : renderer.getTextWidth(font, text.c_str());
}

void NavHint::draw(const GfxRenderer& renderer, const int font, const int x, const int y) const {
  if (icon != nullptr) {
    drawLucideIcon(renderer, *icon, x, y + (renderer.getLineHeight(font) - icon->h) / 2);
  } else if (!text.empty()) {
    renderer.drawText(font, x, y, text.c_str());
  }
}
