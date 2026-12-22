#include "i18n/translator.hh"

#include "i18n/tables.hh"

namespace pukey::i18n {

std::string_view Translator::at(std::size_t index) const { return kTexts[static_cast<std::size_t>(language_)][index]; }

}  // namespace pukey::i18n
