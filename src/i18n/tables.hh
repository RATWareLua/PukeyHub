#pragma once
#include <iterator>
#include <string_view>

#include "i18n/keys.hh"
#include "i18n/language.hh"

namespace pukey::i18n {

inline constexpr std::size_t kTextCount = std::size(kKeys);
extern const std::string_view kTexts[kLanguages][kTextCount];

}  // namespace pukey::i18n
