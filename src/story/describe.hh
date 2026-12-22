#pragma once
#include <string>

#include "game/state.hh"
#include "i18n/translator.hh"
#include "story/advisor.hh"
#include "story/catalog.hh"
#include "story/navigator.hh"

// Story data in the words of the chosen language.
namespace pukey::story {

[[nodiscard]] std::string name_of(const Soul& soul, const i18n::Translator& tr);
[[nodiscard]] std::string effect_of(const Soul& soul, const i18n::Translator& tr);
// Where the soul is found and what it takes to find it.
[[nodiscard]] std::string whereabouts_of(const Soul& soul, const i18n::Translator& tr);
[[nodiscard]] std::string name_of(const Collectible& item, const i18n::Translator& tr);

// "3 wins on level 1: 1 of 3"
[[nodiscard]] std::string describe(const Task& task, const i18n::Translator& tr);
[[nodiscard]] std::string describe(const Obstacle& obstacle, const i18n::Translator& tr);
// Which glass to take and why; empty when there is nothing to choose from.
[[nodiscard]] std::string explain(const Advice& advice, const game::Battle& battle, const i18n::Translator& tr);

}  // namespace pukey::story
