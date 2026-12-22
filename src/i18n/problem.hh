#pragma once
#include <string>
#include <utility>

#include "i18n/translator.hh"

namespace pukey::i18n {

// What went wrong. An empty text means that nothing did.
struct [[nodiscard]] Problem {
  Problem() = default;
  Problem(Text what, std::string details = {}) : text(what), detail(std::move(details)) {}

  Text text;
  std::string detail;  // for whoever fixes it: a code or a name, the same in every language

  explicit operator bool() const { return !text.empty(); }
  friend bool operator==(const Problem&, const Problem&) = default;
};

[[nodiscard]] std::string describe(const Problem& problem, const Translator& tr);

}  // namespace pukey::i18n
