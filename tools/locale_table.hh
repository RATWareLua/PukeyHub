#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace pukey::locales {

struct Entry {
  std::string key;
  std::string text;
  std::string values;  // placeholders in the order of their numbers: "{0}{1:.0f}"
  int line = 0;
};

struct Table {
  std::string file;
  std::vector<Entry> entries;  // sorted by key
};

// Problems are lines like "locales/uk.txt:12: error: …", so an editor can jump to them.
using Problems = std::vector<std::string>;

[[nodiscard]] Table parse(std::string_view file, std::string_view content, Problems& problems);
// Every language must have the same keys and the same values as the reference one.
void compare(const Table& reference, const Table& other, Problems& problems);

}  // namespace pukey::locales
