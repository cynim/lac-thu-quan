#pragma once

#include <Icon.h>

#include <string>

class GfxRenderer;

// What a button hint shows once it has been made to fit its box: a short text,
// or an icon where no short word says it.
struct NavHint {
  std::string text;
  const freeink::Icon* icon = nullptr;

  bool empty() const { return text.empty() && icon == nullptr; }
  int width(const GfxRenderer& renderer, int font) const;
  // `y` and `height` are the text line; an icon is centred on it.
  void draw(const GfxRenderer& renderer, int font, int x, int y) const;
};

// The hint for `label` (which may be null) in a box with `width` pixels to
// spare. Never wider than that.
NavHint fitNavHint(const GfxRenderer& renderer, int font, const char* label, int width);

// The short form of a navigation word ("Trang sau" -> "Sau"), or `label` itself.
const char* shortNavWord(const char* label);
