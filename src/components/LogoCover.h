#pragma once

class GfxRenderer;
struct Rect;

// The cover of a book that has none, like a title page: the title, the Lac Thu
// Quan seal in the middle, the author. Without a title, the seal alone.
void drawLogoCover(const GfxRenderer& renderer, const Rect& cover, const char* title = nullptr, bool border = true,
                   const char* author = nullptr);
