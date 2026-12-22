#pragma once
#include <cstdint>
#include <format>
#include <iterator>
#include <string_view>

#include "i18n/keys.hh"

namespace pukey::i18n {
namespace detail {

// Not constexpr and defined nowhere: a call during compilation stops the build and shows the name.
void there_is_no_such_key_in_en_txt();
void this_text_needs_values();
void this_text_takes_no_values();

// Called only by the compiler.
consteval std::uint16_t index_of(std::string_view key) {
  std::size_t from = 0;
  std::size_t to = std::size(kKeys);
  while (from < to) {  // bound: the range is halved, at most log2 of the number of keys
    const std::size_t middle = from + (to - from) / 2;
    if (kKeys[middle].name < key) {
      from = middle + 1;
    } else {
      to = middle;
    }
  }
  if (from == std::size(kKeys) || kKeys[from].name != key) there_is_no_such_key_in_en_txt();
  return static_cast<std::uint16_t>(from);
}

}  // namespace detail

// A text without its language: goes through data and logic, becomes words only on the screen.
class Text {
 public:
  constexpr Text() = default;
  consteval Text(const char* key) : index_(detail::index_of(key)) {
    if (!kKeys[index_].values.empty()) detail::this_text_needs_values();
  }

  [[nodiscard]] constexpr bool empty() const { return index_ == 0; }
  [[nodiscard]] constexpr std::string_view key() const { return kKeys[index_].name; }
  [[nodiscard]] constexpr std::size_t index() const { return index_; }
  friend constexpr bool operator==(Text, Text) = default;

 private:
  std::uint16_t index_ = 0;
};

// A text with {} in it. The compiler checks that the values fit.
template <class... Args>
class Pattern {
 public:
  consteval Pattern(const char* key) : index_(detail::index_of(key)) {
    static_cast<void>(std::format_string<Args...>(kKeys[index_].values));
    if (kKeys[index_].values.empty()) detail::this_text_takes_no_values();
  }

  [[nodiscard]] constexpr std::size_t index() const { return index_; }

 private:
  std::uint16_t index_ = 0;
};

}  // namespace pukey::i18n
