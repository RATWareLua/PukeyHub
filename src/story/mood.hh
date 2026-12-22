#pragma once
#include "game/state.hh"

namespace pukey::story {

// The mood of the place where the player is now. The menu picks its colours and effects by it.
enum class Mood { kTitle, kBar, kBattle, kToilet, kNight, kCursed, kHell, kChallenge, kEnding };

[[nodiscard]] Mood mood_of(const game::State& state);
// How much the player sways in battle, 0 to 1. The steps are those at which the game blurs the screen. Always 0 out of battle.
[[nodiscard]] float drunkenness(const game::State& state);
// How foggy the head is, 0 to 1: from drinks in battle; after a loss, at night and on the last life without a battle too.
[[nodiscard]] float haze(const game::State& state);

}  // namespace pukey::story
