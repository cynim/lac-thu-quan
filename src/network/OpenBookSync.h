#pragma once

#include <string>

class GfxRenderer;
class MappedInputManager;

// "Check Position on Open": asks the sync server where this book was left on
// another reader, before the book is opened. A position further along is parked,
// and the reader offers it over the first page ("Continue from 45% (X4 Pro)?").
//
// It runs before the EPUB is loaded because Wi-Fi and TLS need the memory a book
// takes on a reader without PSRAM. Any key skips it, and it gives up by itself.
namespace OpenBookSync {
enum class Result {
  NotRun,   // off, or nothing to ask with: the screen was not touched
  Open,     // go on and open the book
  Restart,  // restart into the book: Wi-Fi left the memory in pieces too small to read with
};
Result run(const std::string& bookPath, GfxRenderer& renderer, MappedInputManager& input);
// The next book is being reopened by a restart, not by the user.
void skipNext();
}  // namespace OpenBookSync
