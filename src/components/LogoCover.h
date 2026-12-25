#pragma once

class GfxRenderer;
struct Rect;

// The cover of a book that has none: the Lac Thu Quan seal on white. With a
// title, the title is set under the seal (for places that show covers alone).
void drawLogoCover(const GfxRenderer& renderer, const Rect& cover, const char* title = nullptr, bool border = true);
