#include "ui/theme.hh"

#include <algorithm>
#include <cmath>

namespace pukey::ui {
namespace {

constexpr ImVec4 rgb(int r, int g, int b) {
  constexpr float kScale = 1.0F / 255;
  return {static_cast<float>(r) * kScale, static_cast<float>(g) * kScale, static_cast<float>(b) * kScale, 1};
}

float mix(float a, float b, float t) { return a + (b - a) * t; }
ImVec4 mix(const ImVec4& a, const ImVec4& b, float t) {
  return {mix(a.x, b.x, t), mix(a.y, b.y, t), mix(a.z, b.z, t), mix(a.w, b.w, t)};
}

// Lightness as the eye sees it: green is much lighter than red of the same strength.
float luminance(const ImVec4& tint) {
  constexpr float kGamma = 2.2F;
  return 0.2126F * std::pow(tint.x, kGamma) + 0.7152F * std::pow(tint.y, kGamma) + 0.0722F * std::pow(tint.z, kGamma);
}

}  // namespace

float contrast(const ImVec4& a, const ImVec4& b) {
  constexpr float kGlare = 0.05F;  // glare of the screen, as in the WCAG rules
  const auto [darker, lighter] = std::minmax({luminance(a), luminance(b)});
  return (lighter + kGlare) / (darker + kGlare);
}

ImVec4 text_on(const ImVec4& accent) {
  constexpr float kDarkTextFrom = 0.25F;
  return luminance(accent) > kDarkTextFrom ? kInkTint : ImVec4(1, 1, 1, 1);
}

// Pink and green come from the game itself, the rest from the places where the scene happens.
Palette palette_for(story::Mood mood, int level) {
  switch (mood) {
    case story::Mood::kTitle: return {rgb(255, 0, 89), rgb(22, 8, 18)};
    case story::Mood::kBar:
      if (level == 2) return {rgb(236, 40, 214), rgb(20, 7, 26)};
      if (level == 3) return {rgb(255, 84, 84), rgb(24, 9, 10)};
      return {rgb(255, 0, 89), rgb(18, 9, 20)};
    case story::Mood::kBattle:
      if (level == 2) return {rgb(255, 30, 140), rgb(28, 5, 20), 0.35F};
      if (level == 3) return {rgb(232, 16, 36), rgb(24, 3, 5), 0.6F};
      return {rgb(255, 22, 60), rgb(26, 5, 12), 0.35F};
    case story::Mood::kToilet: return {rgb(0, 214, 130), rgb(4, 20, 18)};
    case story::Mood::kNight: return {rgb(150, 84, 255), rgb(12, 8, 32)};
    case story::Mood::kCursed: return {rgb(74, 176, 255), rgb(6, 16, 30), 0, 1};
    case story::Mood::kHell: return {rgb(255, 74, 20), rgb(32, 6, 2), 1};
    case story::Mood::kChallenge: return {rgb(255, 184, 40), rgb(26, 16, 4), 0.5F};
    case story::Mood::kEnding: return {rgb(222, 214, 222), rgb(12, 11, 13), 0, 0, 1};
  }
  return {};
}

Palette blend(const Palette& from, const Palette& to, float amount) {
  return {mix(from.accent, to.accent, amount), mix(from.shade, to.shade, amount), mix(from.heat, to.heat, amount),
          mix(from.frost, to.frost, amount), mix(from.mono, to.mono, amount)};
}

}  // namespace pukey::ui
