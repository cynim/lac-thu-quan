"""Metalio E-Ink 4 Plus: six changes to the SDK's panel driver, made in the checked-out submodule.

The build lets small changes of the gray interface take the short black/white drive
(FREEINK_EPDIY_GRAY16_SMALL_CHANGE_DU). That drive knows black and white only, so:

- a change that touches a cover's grays keeps the whole-panel pass, or the cover would
  come out as black and white patches;
- after a short-drive frame over a book page the glass still counts as holding the page's
  deeper ink, so the next gray screen clears it as it does straight after a page.

A page of text also gets a shorter table (swiftText). In the trimmed table black and white
finish within 18 phases, but a gray letter edge that lands on old ink is wiped to white and
drawn again, 28 phases, and the whole page waits for it. Those edges are two or three pushes
away from black, so they are now moved straight there, as the vendor's DU table already does
for the way back. Unchanged white is left alone, which also ends the faint flash of the paper
at every turn; the page redrawn every few turns still refreshes it.

The short drive tops up unchanged black and white too. A progress bar redrawn a hundred times
then pushed the whole screen one way with nothing back, and the panel kept a negative of that
screen (12/2026). So the short table obeys FREEINK_EPDIY_TUNED_TOPUP_GAP_MS as well
(shortDuPlain), and epdiyDeepClean() runs balanced black/white cycles to clear such a trace.
"""

from pathlib import Path

MARK = "g_coverChange"

SWIFT = r"""// The start-aligned table with direct steps between ink and the two edge levels of
// anti-aliased text (kGrayDark 3, kGrayLight 5). See scripts/patch_epdiy_driver.py.
const EpdWaveform* swiftText(const EpdWaveform* base) {
  static bool tried = false;
  static EpdWaveformPhases phases = {};
  static const EpdWaveformPhases* ranges[] = {&phases};
  static EpdWaveformMode mode = {};
  static const EpdWaveformMode* modes[] = {&mode};
  static EpdWaveform swift = {};
  if (tried) return phases.luts ? &swift : nullptr;
  tried = true;
  const EpdWaveformPhases* from = nullptr;
  for (int i = 0; base && i < base->num_modes; ++i) {
    if (base->mode_data[i]->type != MODE_GC16) continue;
    mode = *base->mode_data[i];
    from = mode.range_data[0];
  }
  if (!from || from->phases < 20) return nullptr;
  const size_t bytes = static_cast<size_t>(from->phases) * 16 * 4;
  auto* table = static_cast<uint8_t*>(heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM));
  if (!table) return nullptr;
  memcpy(table, from->luts, bytes);
  // Pushes from phase 0: 1 toward black, 2 toward white.
  const auto direct = [&](int to, int old, int action, int count) {
    const int shift = 6 - 2 * (old % 4);
    for (int f = 0; f < from->phases; ++f) {
      uint8_t& cell = table[f * 64 + to * 4 + old / 4];
      cell = static_cast<uint8_t>((cell & ~(3 << shift)) | ((f < count ? action : 0) << shift));
    }
  };
  direct(0, 3, 1, 3);
  direct(0, 5, 1, 4);
  direct(3, 0, 2, 2);
  direct(5, 0, 2, 3);
  direct(3, 5, 1, 1);
  direct(5, 3, 2, 1);
  direct(15, 3, 2, 17);
  direct(15, 5, 2, 17);
  direct(0, 0, 1, 1);
  // Undriven white darkens a little each frame, so it keeps its two top-ups, first.
  direct(15, 15, 2, 2);
  phases = *from;
  phases.luts = table;
  mode.temp_ranges = 1;
  mode.range_data = ranges;
  swift = *base;
  swift.num_modes = 1;
  swift.mode_data = modes;
  return &swift;
}

"""

PLAIN_DU = r"""// The short table without its top-up of unchanged black and white, for a frame that
// follows another within kTopUpGapUs. See scripts/patch_epdiy_driver.py.
const EpdWaveform* shortDuPlain(const EpdWaveform* base) {
  static uint8_t table[8 * 16 * 4];
  static EpdWaveformPhases phases = {};
  static const EpdWaveformPhases* ranges[] = {&phases};
  static EpdWaveformMode mode = {};
  static const EpdWaveformMode* modes[] = {&mode};
  static EpdWaveform plain = {};
  if (phases.luts) return &plain;
  const EpdWaveformPhases* from = base->mode_data[0]->range_data[0];
  if (from->phases != 8) return base;
  memcpy(table, from->luts, sizeof(table));
  for (int f = 0; f < 8; ++f) {
    table[f * 64] &= static_cast<uint8_t>(~(3 << 6));       // black stays black
    table[f * 64 + 15 * 4 + 3] &= static_cast<uint8_t>(~3);  // white stays white
  }
  mode = *base->mode_data[0];
  mode.temp_ranges = 1;
  mode.range_data = ranges;
  plain = *base;
  plain.num_modes = 1;
  plain.mode_data = modes;
  phases = *from;
  phases.luts = table;
  return &plain;
}

"""

DEEP_CLEAN = r"""// Balanced black/white cycles over the whole panel: each pushes every pixel as long one way
// as the other, which works out charge left by many one-way frames. The next frame is then
// drawn on every pixel.
bool epdiyDeepClean(const int cycles) {
  if (!g_started) return false;
  waitPass();
  dropAhead();
  if (g_powerLock) xSemaphoreTake(g_powerLock, portMAX_DELAY);
  if (g_powerOffTimer) esp_timer_stop(g_powerOffTimer);
  g_asleep = false;
  g_prePoweredUs = 0;
  if (!g_powered) {
    epd_poweron();
    g_powered = true;
  }
  bool ok = metalioplus::panelPowerGood();
  for (int i = 0; ok && i < cycles; ++i) {
    ok = epd_clear_once_checked() == EPD_DRAW_SUCCESS;
    vTaskDelay(pdMS_TO_TICKS(20));
  }
  powerOffLocked();
  g_firstFrameAllPixels = true;
  g_glassMatchesFront = false;
  if (g_powerLock) xSemaphoreGive(g_powerLock);
  return ok;
}

"""

EDITS = [
    (
        "uint32_t mapGray16Image(const uint8_t* levels, bool& approx, bool inverted = false) {\n",
        "// A changed pixel holds or takes a level that is neither black, white nor one of\n"
        "// the interface's two edge levels (inks 9 and 12): a cover's gray.\n"
        "bool g_coverChange = false;\n"
        "inline bool coverLevel(const uint8_t level) {\n"
        "  return level != 0 && level != 15 && level != 15 - 9 && level != 15 - 12;\n"
        "}\n\n"
        "uint32_t mapGray16Image(const uint8_t* levels, bool& approx, bool inverted = false) {\n"
        "  g_coverChange = false;\n",
    ),
    (
        "          approx = approx || ((n & 0x0F) > 0 && (n & 0x0F) < 15) || ((n >> 4) > 0 && (n >> 4) < 15);\n",
        "          approx = approx || ((n & 0x0F) > 0 && (n & 0x0F) < 15) || ((n >> 4) > 0 && (n >> 4) < 15);\n"
        "          const uint8_t o = static_cast<uint8_t>(frontWords[i] >> (b * 8));\n"
        "          g_coverChange = g_coverChange || (((n ^ o) & 0x0F) && (coverLevel(n & 0x0F) || coverLevel(o & 0x0F))) ||\n"
        "                          (((n ^ o) & 0xF0) && (coverLevel(n >> 4) || coverLevel(o >> 4)));\n",
    ),
    (
        "  } else if (kGray16SmallChangeDu && kSmallChangeDivisor != 0 && fast && changed > 0 &&\n",
        "  } else if (kGray16SmallChangeDu && !g_coverChange && kSmallChangeDivisor != 0 && fast && changed > 0 &&\n"
    ),
    (
        "bool drawFront(Draw how, const bool grayApprox = false) {\n",
        SWIFT + PLAIN_DU + "bool drawFront(Draw how, const bool grayApprox = false) {\n",
    ),
    (
        "  if (startAligned) waveform = fastStart;\n",
        "  if (startAligned) waveform = wipeAsked == 0 && swiftText(fastStart) ? swiftText(fastStart) : fastStart;\n",
    ),
    (
        "                   (how == Draw::Du && !kGray16SmallChangeDu);\n",
        "                   (how == Draw::Du && (g_builtinInk || !kGray16SmallChangeDu));\n",
    ),
    (
        "  if (how == Draw::Du) waveform = shortDu;\n",
        "  bool duTopUp = false;\n"
        "  if (how == Draw::Du) {\n"
        "    duTopUp = kTopUpGapUs == 0 || g_lastTopUpUs == 0 || startUs - g_lastTopUpUs >= kTopUpGapUs;\n"
        "    waveform = duTopUp ? shortDu : shortDuPlain(shortDu);\n"
        "  }\n",
    ),
    (
        "  if (tunedTable && !withoutTopUp && err == EPD_DRAW_SUCCESS) g_lastTopUpUs = drawnUs;\n",
        "  if (((tunedTable && !withoutTopUp) || duTopUp) && err == EPD_DRAW_SUCCESS) g_lastTopUpUs = drawnUs;\n",
    ),
    (
        "PanelDriver& epdiyDriver() {\n",
        DEEP_CLEAN + "PanelDriver& epdiyDriver() {\n",
    ),
]


def patch(root):
    path = Path(root) / "freeink-sdk/libs/display/FreeInkDisplay/src/driver/EpdiyDriver.cpp"
    source = path.read_text(encoding="utf-8")
    if MARK in source:
        return
    for before, after in EDITS:
        if source.count(before) != 1:
            raise RuntimeError("Review scripts/patch_epdiy_driver.py for this SDK revision")
        source = source.replace(before, after)
    path.write_text(source, encoding="utf-8")
    print("Patched EpdiyDriver.cpp for the gray interface")


try:
    Import("env")  # noqa: F821
    patch(env["PROJECT_DIR"])  # noqa: F821
except NameError:
    if __name__ == "__main__":
        patch(Path(__file__).resolve().parent.parent)
