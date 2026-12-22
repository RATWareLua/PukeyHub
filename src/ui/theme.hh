#pragma once
#include <imgui.h>

#include "story/mood.hh"

namespace pukey::ui {

// Colours and weather of the menu for the mood of the game.
struct Palette {
  ImVec4 accent;
  ImVec4 shade;
  float heat = 0;   // sparks
  float frost = 0;  // frost
  float mono = 0;   // loss of colour
};

inline constexpr ImVec4 kInkTint{16 / 255.0F, 11 / 255.0F, 16 / 255.0F, 1};  // ink of the menu

// In the bar and in battle the colour depends on the level too.
[[nodiscard]] Palette palette_for(story::Mood mood, int level = 1);
[[nodiscard]] Palette blend(const Palette& from, const Palette& to, float amount);
// The colour to write with over the colour of the mood so that the text can be read: white or ink.
[[nodiscard]] ImVec4 text_on(const ImVec4& accent);
// Contrast of two colours, 1 to 21.
[[nodiscard]] float contrast(const ImVec4& a, const ImVec4& b);

}  // namespace pukey::ui
