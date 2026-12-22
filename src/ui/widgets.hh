#pragma once
#include <imgui.h>

#include <string>
#include <string_view>

#include "game/state.hh"
#include "i18n/translator.hh"

namespace pukey::ui {

// Colors with a meaning. The color of the mood is Skin::accent.
namespace color {
inline constexpr ImU32 kText = IM_COL32(244, 239, 232, 255);
inline constexpr ImU32 kMuted = IM_COL32(172, 160, 168, 255);
inline constexpr ImU32 kGood = IM_COL32(0, 232, 140, 255);
inline constexpr ImU32 kBad = IM_COL32(255, 92, 78, 255);
inline constexpr ImU32 kWarn = IM_COL32(255, 186, 84, 255);
inline constexpr ImU32 kGold = IM_COL32(255, 212, 104, 255);
inline constexpr ImU32 kBlue = IM_COL32(128, 178, 255, 255);
}  // namespace color

// "exploring the bar, searches left: 3"
[[nodiscard]] std::string describe_place(const game::State& state, const i18n::Translator& tr);
void text(std::string_view line, ImU32 tint = color::kText);
void wrapped(std::string_view line, ImU32 tint = color::kText);
void tooltip(std::string_view line);

}  // namespace pukey::ui
