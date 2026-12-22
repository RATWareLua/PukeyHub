#include "locale_table.hh"

#include <algorithm>
#include <array>
#include <format>
#include <optional>

namespace pukey::locales {
namespace {

constexpr std::size_t kMaxValues = 8;

void report(Problems& problems, std::string_view file, int line, std::string_view what) {
  problems.push_back(std::format("{}:{}: error: {}", file, line, what));
}

std::string_view trim(std::string_view text) {
  constexpr std::string_view kSpace = " \t\r";
  const std::size_t from = text.find_first_not_of(kSpace);
  return from == std::string_view::npos ? std::string_view{} : text.substr(from, text.find_last_not_of(kSpace) - from + 1);
}

bool is_key(std::string_view key) {
  const auto allowed = [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_'; };
  return !key.empty() && std::ranges::all_of(key, allowed);
}

std::string with_line_breaks(std::string_view text) {
  std::string result;
  for (std::size_t i = 0; i < text.size(); ++i) {
    const bool is_break = text.substr(i, 2) == "\\n";
    result.push_back(is_break ? '\n' : text[i]);
    if (is_break) ++i;  // the escape takes two characters
  }
  return result;
}

// Reads the placeholders the way std::format does. nullopt: the text cannot be formatted.
std::optional<std::string> values_of(std::string_view text) {
  std::array<std::string, kMaxValues> specs;
  std::array<bool, kMaxValues> used{};
  std::size_t next = 0;
  bool numbered = false;
  bool counted = false;
  for (std::size_t at = text.find_first_of("{}"); at != std::string_view::npos; at = text.find_first_of("{}", at)) {
    if (at + 1 < text.size() && text[at + 1] == text[at]) {  // a doubled brace stands for itself
      at += 2;
      continue;
    }
    const std::size_t end = text.find('}', at);
    if (text[at] == '}' || end == std::string_view::npos) return std::nullopt;
    const std::string_view inside = text.substr(at + 1, end - at - 1);
    const std::string_view number = inside.substr(0, inside.find(':'));
    const bool one_digit = number.size() == 1 && number[0] >= '0' && number[0] <= '9';
    if (!number.empty() && !one_digit) return std::nullopt;
    (number.empty() ? counted : numbered) = true;
    const std::size_t index = number.empty() ? next++ : static_cast<std::size_t>(number[0] - '0');
    if (index >= kMaxValues || (counted && numbered)) return std::nullopt;
    const std::string spec(inside.substr(number.size()));
    if (used[index] && specs[index] != spec) return std::nullopt;
    used[index] = true;
    specs[index] = spec;
    at = end + 1;
  }
  std::string values;
  for (std::size_t i = 0; i < kMaxValues; ++i) {
    if (used[i]) values += std::format("{{{}{}}}", i, specs[i]);
  }
  return values;
}

}  // namespace

Table parse(std::string_view file, std::string_view content, Problems& problems) {
  Table table{.file = std::string(file)};
  int line_number = 0;
  while (!content.empty()) {  // bound: every pass drops at least one character
    const std::size_t end = content.find('\n');
    const std::string_view line = trim(content.substr(0, end));
    content.remove_prefix(end == std::string_view::npos ? content.size() : end + 1);
    ++line_number;
    if (line.empty() || line.front() == '#') continue;
    const std::size_t split = line.find('=');
    const std::string_view key = trim(line.substr(0, split));
    const std::string_view text = split == std::string_view::npos ? std::string_view{} : trim(line.substr(split + 1));
    if (!is_key(key) || text.empty()) {
      report(problems, file, line_number, "expected \"key = text\"");
      continue;
    }
    const std::optional<std::string> values = values_of(text);
    if (!values) report(problems, file, line_number, std::format("{}: broken {{…}} in the text", key));
    table.entries.push_back({std::string(key), with_line_breaks(text), values.value_or(""), line_number});
  }
  std::ranges::stable_sort(table.entries, {}, &Entry::key);
  for (std::size_t i = 1; i < table.entries.size(); ++i) {
    const Entry& entry = table.entries[i];
    if (entry.key == table.entries[i - 1].key) report(problems, file, entry.line, std::format("{} is already defined", entry.key));
  }
  return table;
}

void compare(const Table& reference, const Table& other, Problems& problems) {
  const auto find = [](const Table& table, std::string_view key) -> const Entry* {
    const auto found = std::ranges::lower_bound(table.entries, key, {}, &Entry::key);
    return found == table.entries.end() || found->key != key ? nullptr : &*found;
  };
  for (const Entry& entry : reference.entries) {
    const Entry* same = find(other, entry.key);
    if (same == nullptr) {
      report(problems, other.file, 1, std::format("{} is missing", entry.key));
    } else if (same->values != entry.values) {
      report(problems, other.file, same->line,
             std::format("{} has values \"{}\", but {} has \"{}\"", entry.key, same->values, reference.file, entry.values));
    }
  }
  for (const Entry& entry : other.entries) {
    if (find(reference, entry.key) == nullptr) {
      report(problems, other.file, entry.line, std::format("{} is unknown to {}", entry.key, reference.file));
    }
  }
}

}  // namespace pukey::locales
