#include <windows.h>

#include "platform/user_language.hh"

namespace pukey::platform {

i18n::Language user_language() {
  switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_UKRAINIAN: return i18n::Language::kUkrainian;
    case LANG_GERMAN: return i18n::Language::kSwissGerman;
    default: return i18n::Language::kEnglish;
  }
}

}  // namespace pukey::platform
