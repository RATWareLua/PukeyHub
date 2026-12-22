#include "story/advisor.hh"

#include <algorithm>

namespace pukey::story {
namespace {

constexpr int kOverkill = 10;
constexpr double kBustPenalty = 1000;
constexpr double kWinReward = 100;
constexpr int kDangerZone = 3;

GlassAdvice evaluate(const game::Battle& battle, int index) {
  const auto& glasses = battle.glasses;
  GlassAdvice advice{.index = index};
  const int limit = battle.player.alcohol_max;
  advice.player_after = std::max(0, battle.player.alcohol + glasses[static_cast<std::size_t>(index)].player_gain);

  const int margin = battle.fam_overkill_only ? kOverkill : 1;
  int others = 0;
  int busts = 0;
  int gain = 0;
  for (std::size_t i = 0; i < glasses.size(); ++i) {
    if (glasses[i].taken || static_cast<int>(i) == index) continue;
    ++others;
    gain += glasses[i].fam_gain;
    if (battle.fam.alcohol + glasses[i].fam_gain >= battle.fam.alcohol_max + margin) ++busts;
  }
  if (others > 0) {
    advice.fam_expected = static_cast<double>(gain) / others;
    advice.fam_bust_chance = static_cast<double>(busts) / others;
  }
  if (advice.player_after > limit) advice.outcome = Outcome::kBust;
  else if (advice.fam_bust_chance >= 1) advice.outcome = Outcome::kWin;
  else if (advice.player_after > limit - kDangerZone) advice.outcome = Outcome::kRisky;
  return advice;
}

double score(const GlassAdvice& advice, const game::Battle& battle) {
  const double bust = advice.outcome == Outcome::kBust ? kBustPenalty : 0;
  return advice.fam_bust_chance * kWinReward + advice.fam_expected - bust -
         (advice.player_after - battle.player.alcohol);
}

}  // namespace

Advice advise(const game::Battle& battle) {
  Advice advice;
  for (std::size_t i = 0; i < battle.glasses.size(); ++i) {
    if (battle.glasses[i].taken) continue;
    advice.glasses.push_back(evaluate(battle, static_cast<int>(i)));
    advice.glasses.back().place = static_cast<int>(advice.glasses.size());
  }
  if (advice.glasses.empty()) return advice;
  std::ranges::stable_sort(advice.glasses, [&](const GlassAdvice& a, const GlassAdvice& b) {
    return score(a, battle) > score(b, battle);
  });
  return advice;
}

}  // namespace pukey::story
