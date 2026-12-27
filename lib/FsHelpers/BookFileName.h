#pragma once

#include <Utf8.h>

#include <string>
#include <string_view>

// "Title - Author.epub", the way the Lac Thu Quan collection names its files.
// The names are kept with care, while the metadata inside many of the books
// reads "[Dich Full]", "AI Translator" or nothing at all.
namespace BookFileName {

// Splits at the last " - ". A note in brackets after the author belongs to the
// title: "Kiem Dao - Tieu Can Du (ban cu)" is "Kiem Dao (ban cu)" by Tieu Can Du.
// False, leaving both strings alone, when the name has another form.
inline bool split(const std::string_view path, std::string& title, std::string& author) {
  std::string_view name = path;
  const size_t slash = name.find_last_of('/');
  if (slash != std::string_view::npos) name.remove_prefix(slash + 1);
  const size_t dot = name.find_last_of('.');
  if (dot != std::string_view::npos && dot > 0) name = name.substr(0, dot);

  const auto trim = [](std::string_view text) {
    while (!text.empty() && text.front() == ' ') text.remove_prefix(1);
    while (!text.empty() && text.back() == ' ') text.remove_suffix(1);
    return text;
  };
  const size_t dash = name.rfind(" - ");
  if (dash == std::string_view::npos) return false;
  const std::string_view first = trim(name.substr(0, dash));
  std::string_view second = trim(name.substr(dash + 3));
  std::string_view note;
  const size_t bracket = second.rfind(" (");
  if (!second.empty() && second.back() == ')' && bracket != std::string_view::npos) {
    note = second.substr(bracket);
    second = trim(second.substr(0, bracket));
  }
  if (first.empty() || second.empty()) return false;
  std::string newTitle(first);
  newTitle.append(note);
  // Names copied from a Mac or some cloud drives keep letters and accents apart
  // (NFD), which the fonts cannot place.
  title = utf8ComposeNfc(newTitle);
  author = utf8ComposeNfc(std::string(second));
  return true;
}

}  // namespace BookFileName
