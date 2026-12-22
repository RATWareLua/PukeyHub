#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
#include <utility>

#include "check.hh"
#include "i18n/tables.hh"
#include "i18n/translator.hh"
#include "story/describe.hh"
#include "locale_table.hh"

using pukey::i18n::Language;
using pukey::i18n::Translator;
using pukey::locales::Problems;
using pukey::locales::Table;

namespace {

std::string_view text_in(Language language, std::size_t index) {
  return pukey::i18n::kTexts[static_cast<std::size_t>(language)][index];
}

bool contains(std::string_view text, std::string_view part) { return text.find(part) != std::string_view::npos; }
bool contains_any(std::string_view text, std::initializer_list<std::string_view> parts) {
  return std::ranges::any_of(parts, [&](std::string_view part) { return contains(text, part); });
}

struct Letter {
  char32_t code;
  std::size_t bytes;
};
Letter first_letter(std::string_view text) {
  const auto byte = [&](std::size_t i) { return i < text.size() ? static_cast<unsigned char>(text[i]) : 0U; };
  if (byte(0) < 0x80) return {byte(0), 1};
  if (byte(0) < 0xE0) return {(byte(0) & 0x1FU) << 6 | (byte(1) & 0x3FU), 2};
  return {(byte(0) & 0x0FU) << 12 | (byte(1) & 0x3FU) << 6 | (byte(2) & 0x3FU), 3};
}

// What src/ui/fonts_generated.cc has. Anything else would show up as an empty box.
bool is_drawn(char32_t code) {
  constexpr std::pair<char32_t, char32_t> kRanges[] = {{0x20, 0x7E},     {0xA0, 0xAC},     {0xAE, 0xFF},
                                                       {0x400, 0x45F},   {0x490, 0x491},   {0x2013, 0x2014},
                                                       {0x2018, 0x201A}, {0x201C, 0x201E}, {0x2026, 0x2026},
                                                       {0x2116, 0x2116}, {0x2212, 0x2212}};
  return code == '\n' || std::ranges::any_of(kRanges, [&](const auto& range) { return code >= range.first && code <= range.second; });
}

void every_letter_is_in_the_fonts() {
  for (const auto& texts : pukey::i18n::kTexts) {
    for (std::string_view text : texts) {
      while (!text.empty()) {  // bound: every pass drops at least one byte
        const Letter letter = first_letter(text);
        if (!is_drawn(letter.code)) std::printf("no letter U+%04X: %s\n", static_cast<unsigned>(letter.code), text.data());
        CHECK(is_drawn(letter.code));
        text.remove_prefix(std::min(letter.bytes, text.size()));
      }
    }
  }
}

void every_text_fits_its_language() {
  for (std::size_t i = 1; i < pukey::i18n::kTextCount; ++i) {
    const std::string_view english = text_in(Language::kEnglish, i);
    const std::string_view ukrainian = text_in(Language::kUkrainian, i);
    const std::string_view german = text_in(Language::kSwissGerman, i);
    const bool fine = !contains_any(english, {"«", "»", "ä", "ö", "ü"}) &&
                      !contains_any(german, {"ß", "„", "“", "”"}) &&  // Swiss spelling and Swiss quotes
                      !contains_any(ukrainian, {"ы", "э", "ё", "ъ", "Ы", "Э", "Ё", "Ъ", "“", "”"});
    if (!fine) std::printf("wrong letters in %s\n", pukey::i18n::kKeys[i].name.data());
    CHECK(fine);
    CHECK(!english.empty() && !ukrainian.empty() && !german.empty());
  }
}

void values_take_their_places() {
  const Translator german(Language::kSwissGerman);
  CHECK(german("place.battle", 3) == "Kampf, Zug 3");
  CHECK(german("battle.femme_gain", 2.25) == "Femme +2.2" || german("battle.femme_gain", 2.25) == "Femme +2.3");
  CHECK(Translator{}(pukey::i18n::Text{}).empty());
}

void descriptions_are_complete() {
  using namespace pukey::story;
  for (const pukey::i18n::LanguageInfo& info : pukey::i18n::kLanguageList) {
    const Translator tr(info.language);
    std::set<std::string> names;
    for (const Soul& soul : souls()) {
      CHECK(names.insert(name_of(soul, tr)).second);  // no two souls are called the same
      const std::string effect = effect_of(soul, tr);
      CHECK(!effect.empty() && !contains_any(effect, {"“”", "«»", "{"}));
      CHECK(!whereabouts_of(soul, tr).empty());
    }
    for (const Collectible& item : memos()) CHECK(!name_of(item, tr).empty());
  }
  const Translator english;
  CHECK(name_of(*find_soul("SOULS_UNIQUE_ENVY02"), english) == "Envious Soul II");
  CHECK(whereabouts_of(*find_soul("SOULS_UNIQUE_ENVY02"), english) == "bar after a win, after “Envious Soul I”");
  CHECK(contains(effect_of(*find_soul("SOULS_UNIQUE_ENVY04"), english), "Lv. MAX"));
}

Problems problems_of(std::string_view reference, std::string_view other) {
  Problems problems;
  const Table first = pukey::locales::parse("en.txt", reference, problems);
  const Table second = pukey::locales::parse("uk.txt", other, problems);
  compare(first, second, problems);
  return problems;
}

// The tool has to stop the build instead of letting a broken translation through to the game.
void broken_translations_are_rejected() {
  constexpr std::string_view kGood = "# note\na.b = {} of {:.0f}\nc = plain\\ntext\n";
  CHECK(problems_of(kGood, kGood).empty());
  CHECK(problems_of(kGood, "c = x\r\na.b = {1:.0f} / {0}\r\n").empty());  // the order may change
  CHECK(problems_of(kGood, "a.b = {} of {:.0f}\n") == Problems{"uk.txt:1: error: c is missing"});
  CHECK(problems_of(kGood, "a.b = {} of {:.0f}\nc = x\nd = y\n") == Problems{"uk.txt:3: error: d is unknown to en.txt"});
  CHECK(problems_of(kGood, "a.b = {} of {}\nc = x\n").size() == 1);
  CHECK(problems_of(kGood, "a.b = {} of {:.0f}\nc = x {}\n").size() == 1);
  CHECK(problems_of(kGood, "a.b = {} of {:.0f}\nc = x\nc = y\n") == Problems{"uk.txt:3: error: c is already defined"});
  CHECK(!problems_of(kGood, "a.b = {} of {:.0f\nc = x\n").empty());
  CHECK(!problems_of(kGood, "a.b = {} of {1:.0f}\nc = x\n").empty());
  CHECK(!problems_of(kGood, "a.b = {} of {:.0f}\nc =\n").empty());
  CHECK(!problems_of(kGood, "a.b = {} of {:.0f}\nC = x\n").empty());
  Problems problems;
  CHECK(pukey::locales::parse("en.txt", kGood, problems).entries.back().text == "plain\ntext");
}

}  // namespace

void test_locales() {
  every_text_fits_its_language();
  every_letter_is_in_the_fonts();
  values_take_their_places();
  descriptions_are_complete();
  broken_translations_are_rejected();
}
