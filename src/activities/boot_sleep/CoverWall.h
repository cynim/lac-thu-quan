#pragma once

#include <functional>
#include <string>

class GfxRenderer;
struct Rect;
struct RecentBook;

// Lock screen "Tường bìa": the covers of the last books, the current one large,
// with the date and the current progress. Every cover is kept on the card at the
// size it is drawn at, so locking only copies small files to the screen. Missing
// ones are made while Home is idle.
namespace CoverWall {
bool isSelected();
// Make the covers that are missing for the current list, one at a time, until
// `stop` returns true (asked before each). True when none is left to make, so
// with a `stop` that always is true it only tells whether any is missing.
bool prepare(const GfxRenderer& renderer, const std::function<bool()>& stop);
// Make one book's cover at the size of `tile` if the card does not hold it yet.
// True when it was made.
bool makeMissingCover(const GfxRenderer& renderer, const RecentBook& book, const Rect& tile);
// Fill the frame buffer. `chapter` may be empty.
void draw(GfxRenderer& renderer, const std::string& currentPath, const std::string& chapter);
// Whether draw() has room to show the chapter.
bool showsChapter(const GfxRenderer& renderer);
}  // namespace CoverWall
