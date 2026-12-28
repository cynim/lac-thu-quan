"""Metalio E-Ink 4 Plus: three changes to the SDK's panel driver, made in the checked-out submodule.

The build lets small changes of the gray interface take the short black/white drive
(FREEINK_EPDIY_GRAY16_SMALL_CHANGE_DU). That drive knows black and white only, so:

- a change that touches a cover's grays keeps the whole-panel pass, or the cover would
  come out as black and white patches;
- only a change of an eighth of the screen or less takes it (a cursor step). Another page of
  a list changes more, and that drive left the page before showing through;
- after a short-drive frame over a book page the glass still counts as holding the page's
  deeper ink, so the next gray screen clears it as it does straight after a page.
"""

from pathlib import Path

MARK = "g_coverChange"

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
        "             changed <= total / 8 &&\n",
    ),
    (
        "                   (how == Draw::Du && !kGray16SmallChangeDu);\n",
        "                   (how == Draw::Du && (g_builtinInk || !kGray16SmallChangeDu));\n",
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
