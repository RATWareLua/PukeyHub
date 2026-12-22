#pragma once
#include <cstddef>
#include <optional>
#include <string_view>

namespace pukey::i18n {

// The order is the same as the order of the files in CMakeLists.txt.
enum class Language { kEnglish, kUkrainian, kSwissGerman };
inline constexpr std::size_t kLanguages = 3;

struct LanguageInfo {
  Language language;
  std::string_view code;  // as in the name of the locale file and in the settings
};
inline constexpr LanguageInfo kLanguageList[kLanguages] = {
    {Language::kEnglish, "en"}, {Language::kUkrainian, "uk"}, {Language::kSwissGerman, "de-CH"}};

[[nodiscard]] constexpr std::string_view code_of(Language language) {
  return kLanguageList[static_cast<std::size_t>(language)].code;
}
[[nodiscard]] constexpr std::optional<Language> language_with(std::string_view code) {
  for (const LanguageInfo& info : kLanguageList) {
    if (info.code == code) return info.language;
  }
  return std::nullopt;
}

}  // namespace pukey::i18n
