#pragma once
#include <vector>

#include "game/state.hh"

namespace pukey::story {

enum class Outcome { kSafe, kRisky, kBust, kWin };

struct GlassAdvice {
  int index = 0;          // position in Battle::glasses
  int place = 0;          // which one from the left among those still on the bar, from one
  Outcome outcome = Outcome::kSafe;
  int player_after = 0;
  double fam_expected = 0;     // Femme's average gain from the glasses left
  double fam_bust_chance = 0;  // share of the glasses left that make Femme lose
};

struct Advice {
  std::vector<GlassAdvice> glasses;  // the best first
};

// Assumes that Femme is equally likely to take any of the glasses left.
[[nodiscard]] Advice advise(const game::Battle& battle);

}  // namespace pukey::story
