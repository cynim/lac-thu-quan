#include "InterfaceFont.h"

#include "AppCapabilities.h"
#if CROSSINK_SCALABLE_FONTS
#include <GfxRenderer.h>
#include <HalScalableFont.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>

#include <memory>

#include "components/themes/device/DeviceDashboardFonts.h"
#include "fontIds.h"

namespace {
constexpr const char* RegularPath = "/.fonts-ui/Regular.ttf";
constexpr const char* BoldPath = "/.fonts-ui/Bold.ttf";
// Small enough to stay in PSRAM: an interface face must not hold a card file open.
constexpr size_t MaxFaceBytes = 256 * 1024;
// Registered with the renderer for good, so never released.
std::unique_ptr<HalScalableFont> regularFace, boldFace;

std::unique_ptr<HalScalableFont> openFace(const char* path) {
  if (!Storage.exists(path)) return nullptr;
  auto face = makeUniqueNoThrow<HalScalableFont>();
  if (!face || !face->openFile(path, MaxFaceBytes)) {
    LOG_ERR("UIFONT", "Cannot use %s (limit %u bytes)", path, unsigned(MaxFaceBytes));
    return nullptr;
  }
  return face;
}
}  // namespace

void loadCardInterfaceFont(GfxRenderer& renderer, const bool nativeUiFaces) {
  if (regularFace) return;
  ScalableFontAccess access;
  regularFace = openFace(RegularPath);
  if (!regularFace) return;
  boldFace = openFace(BoldPath);

  const float scale = nativeUiFaces ? 1.5f : GfxRenderer::boardUiScale();
  const struct {
    int id;
    uint8_t points;
    bool heavy;
  } faces[] = {
      {SMALL_FONT_ID, static_cast<uint8_t>(8 * scale + 0.5f), false},
      {UI_10_FONT_ID, static_cast<uint8_t>(10 * scale + 0.5f), false},
      {UI_12_FONT_ID, static_cast<uint8_t>(12 * scale + 0.5f), false},
      {DASH_CLOCK_FONT_ID, static_cast<uint8_t>(nativeUiFaces ? 36 : 24), true},
      {DASH_LUNAR_FONT_ID, static_cast<uint8_t>(nativeUiFaces ? 9 : 6), false},  // 6 pt is below the outline range
  };
  for (const auto& face : faces) {
    const EpdFont* bold = boldFace ? boldFace->atSize(face.points) : nullptr;
    const EpdFont* regular = face.heavy && bold ? bold : regularFace->atSize(face.points);
    if (regular) renderer.replacePrimaryFont(face.id, regular, bold);
  }
  LOG_INF("UIFONT", "Interface font from the card (%s)", boldFace ? "regular and bold" : "regular");
}
#else
void loadCardInterfaceFont(GfxRenderer&, bool) {}
#endif
