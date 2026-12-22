#pragma once
#include <string>
#include <type_traits>

#include "i18n/language.hh"
#include "i18n/text.hh"

namespace pukey::i18n {

// tr("cheats.win") is a text, tr("stage.turn", 3) is a text with values.
class Translator {
 public:
  constexpr Translator() = default;
  constexpr explicit Translator(Language language) : language_(language) {}

  [[nodiscard]] Language language() const { return language_; }
  [[nodiscard]] std::string_view operator()(Text text) const { return at(text.index()); }
  // The tables hold string literals, so every text ends with a zero.
  [[nodiscard]] const char* c_str(Text text) const { return at(text.index()).data(); }

  template <class... Args>
    requires(sizeof...(Args) > 0)
  [[nodiscard]] std::string operator()(Pattern<std::type_identity_t<Args>...> pattern, Args&&... args) const {
    return std::vformat(at(pattern.index()), std::make_format_args(args...));
  }

 private:
  [[nodiscard]] std::string_view at(std::size_t index) const;

  Language language_ = Language::kEnglish;
};

}  // namespace pukey::i18n
