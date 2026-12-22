#pragma once
#include <array>
#include <span>
#include <string>
#include <string_view>

#include "game/state.hh"
#include "i18n/text.hh"
#include "ui/art.hh"
#include "ui/scenery.hh"

namespace pukey::ui {

// What flies in the backdrop of the menu.
enum class Drift { kNone, kDust, kBubbles, kDrops, kSnow, kHearts, kPetals, kStars, kAsh, kCoins, kGlints, kEmbers, kCrossroads };

struct Mascot {
  std::string asset;
  float from_x = 0, from_y = 0, to_x = 1, to_y = 1;  // the part of the picture with the thing itself
};

inline constexpr std::size_t kSouls = 2;  // how many souls fly at once

// How the menu dresses for one place of the story: the thing in the corner, the little things around it, who drops
// in and what is said.
struct Scene {
  std::string_view node;  // id of the story node; empty: the main menu
  std::string_view item;  // picture of the thing unless it is a bottle
  int bottle = 0;         // id of a drink: a bottle instead of the thing, on the levels only during a battle
  Drift drift = Drift::kNone;
  Trim trim = Trim::kNone;
  std::array<art::Soul, kSouls> souls{};
  int eyes = 0;           // how many pairs of eyes look from the dark
  bool spiral = false;    // a spiral turns in the backdrop
  bool cold_fire = false; // the candles burn blue
  std::array<i18n::Text, 3> lines{};
};

[[nodiscard]] std::span<const Scene> scenes();
[[nodiscard]] const Scene& scene_of(std::string_view node);
// The scene for the place where the player is now.
[[nodiscard]] const Scene& scene_for(const game::State& state);
[[nodiscard]] Mascot mascot_of(const Scene& scene, bool in_battle);

}  // namespace pukey::ui
