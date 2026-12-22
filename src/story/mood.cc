#include "story/mood.hh"

#include <algorithm>

#include "story/graph.hh"

namespace pukey::story {

Mood mood_of(const game::State& state) {
  constexpr int kHellLevel = 4;
  constexpr int kChallengeLevel = 5;
  if (!state.loaded || (state.place == game::Place::kUnknown && state.running_scripts.empty())) return Mood::kTitle;
  if (const Node* here = current_node(state); here != nullptr) {
    if (here->ending != 0) return Mood::kEnding;
    if (here->id == "night") return Mood::kNight;
  }
  if (state.place == game::Place::kSearchAfterLoss) return Mood::kToilet;
  if (state.level == kChallengeLevel) return Mood::kChallenge;
  if (state.level == kHellLevel) return Mood::kHell;
  if (state.place == game::Place::kBattle) return Mood::kBattle;
  return state.cursed_souls() > 0 ? Mood::kCursed : Mood::kBar;
}

// The thresholds come from GA_MainGame_UpdateDrunkEffect: the game changes the effect after 20 % and 60 % of the limit.
float drunkenness(const game::State& state) {
  constexpr float kTipsyFrom = 0.2F;
  constexpr float kDrunkFrom = 0.6F;
  constexpr float kTipsy = 0.45F;
  constexpr float kDrunk = 0.7F;
  const game::Drinker& player = state.battle.player;
  if (!state.battle.active || player.alcohol_max <= 0) return 0;
  const float share = std::clamp(static_cast<float>(player.alcohol) / static_cast<float>(player.alcohol_max), 0.0F, 1.0F);
  if (share <= kTipsyFrom) return 0;
  if (share <= kDrunkFrom) return kTipsy;
  return kDrunk + (1 - kDrunk) * (share - kDrunkFrom) / (1 - kDrunkFrom);
}

float haze(const game::State& state) {
  constexpr float kAfterLoss = 0.85F;
  constexpr float kEnding = 0.7F;
  constexpr float kNight = 0.5F;
  constexpr float kLastLife = 0.35F;
  const Mood mood = mood_of(state);
  if (mood == Mood::kToilet) return kAfterLoss;
  if (mood == Mood::kEnding) return kEnding;
  if (mood == Mood::kNight) return kNight;
  if (state.battle.active) return drunkenness(state);
  return state.loaded && state.lives <= 0 && state.max_lives > 0 ? kLastLife : 0;
}

}  // namespace pukey::story
