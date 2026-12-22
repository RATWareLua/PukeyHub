#include "story/stage.hh"

#include <algorithm>
#include <cstdlib>
#include <optional>

#include "story/mood.hh"

namespace pukey::story {
namespace {

struct Step {
  std::string_view name;
  Stage stage;
};
constexpr Step kSteps[] = {
    {"Start", Stage::kDeal},
    {"CustomDeck", Stage::kDeal},
    {"DrawCard", Stage::kDeal},
    {"PlayDrinkToBoard", Stage::kDeal},
    {"ReduceAlcohol", Stage::kDeal},
    {"ChoiseSkillItem", Stage::kTricks},
    {"SelectTrickCard", Stage::kTricks},
    {"CoinFlip", Stage::kCoin},
    {"SuggestChangeRules", Stage::kRules},
    {"ShuffleDrinksOnBoard", Stage::kShuffle},
    {"SelectGlassPlayer", Stage::kPickGlass},
    {"SelectGlassBartender", Stage::kFamPicks},
    {"SelectedGlassBoth", Stage::kCheers},
    {"1stCheers", Stage::kCheers},
    {"Cheer", Stage::kCheers},
    {"BustBartender", Stage::kFamDown},
    {"BustPlayer", Stage::kPlayerDown},
    {"GameOver", Stage::kPlayerDown},
    {"BustBoth", Stage::kBothDown},
};

// Empty: a battle is on, but its stage is unknown because the game is between two of them.
std::optional<Stage> stage_of(const game::State& state) {
  if (mood_of(state) == Mood::kTitle) return Stage::kTitle;
  if (mood_of(state) == Mood::kEnding) return Stage::kEnding;
  if (state.battle.active) {
    const auto step = std::ranges::find(kSteps, std::string_view(state.battle.step), &Step::name);
    return step == std::end(kSteps) ? std::nullopt : std::optional(step->stage);
  }
  if (state.place == game::Place::kSearchAfterWin) return Stage::kSearchWon;
  if (state.place == game::Place::kSearchAfterLoss) return Stage::kSearchLost;
  return Stage::kScene;
}

int belongings(const game::State& state) {
  int souls = 0;
  for (const auto& [name, count] : state.souls) souls += count;
  const std::size_t things = state.tips.size() + state.keys_ever.size() + state.unlocked_drinks.size() + state.paintings.size();
  return souls + static_cast<int>(things);
}

}  // namespace

bool in_battle(Stage stage) { return stage >= Stage::kDeal; }

bool is_players_turn(Stage stage) { return stage == Stage::kTricks || stage == Stage::kPickGlass; }

i18n::Text stage_hint(Stage stage) {
  switch (stage) {
    case Stage::kTitle:
    case Stage::kScene:
    case Stage::kEnding:
    case Stage::kSearchWon:
    case Stage::kSearchLost: return {};
    case Stage::kDeal: return "stage.deal";
    case Stage::kTricks: return "stage.tricks";
    case Stage::kCoin: return "stage.coin";
    case Stage::kRules: return "stage.rules";
    case Stage::kShuffle: return "stage.shuffle";
    case Stage::kPickGlass: return "stage.pick";
    case Stage::kFamPicks: return "stage.femme_picks";
    case Stage::kCheers: return "stage.cheers";
    case Stage::kFamDown: return "stage.femme_down";
    case Stage::kPlayerDown: return "stage.player_down";
    case Stage::kBothDown: return "stage.both_down";
  }
  return {};
}

std::vector<Event> EventReader::fresh(const std::vector<Event>& events) {
  std::vector<Event> result;
  std::ranges::copy_if(events, std::back_inserter(result), [&](const Event& event) { return event.number > seen_; });
  if (!events.empty()) seen_ = events.back().number;
  return result;
}

void StageMachine::tell(Happening what, int amount) {
  constexpr std::size_t kRemembered = 32;
  if (events_.size() == kRemembered) events_.erase(events_.begin());
  events_.push_back({++count_, what, amount});
}

void StageMachine::enter(Stage next) {
  if (next == stage_) return;
  stage_ = next;
  if (next == Stage::kPlayerDown || next == Stage::kBothDown) tell(Happening::kRoundLost);
}

// A new round counts the drinks from zero, so only turns of the same round are compared.
void StageMachine::compare_battle(const game::Battle& before, const game::Battle& now) {
  constexpr int kFullGauge = 3;
  if (!before.active || !now.active || now.turn < before.turn) return;
  if (const int more = now.player.alcohol - before.player.alcohol; more > 0) tell(Happening::kDrank, more);
  if (const int more = now.fam.alcohol - before.fam.alcohol; more > 0) tell(Happening::kFamDrank, more);
  if (now.fam_rule_gauge >= kFullGauge && before.fam_rule_gauge < kFullGauge) tell(Happening::kFamTrick);
}

void StageMachine::compare(const game::State& before, const game::State& now) {
  // Another save was loaded or a new game was started: the difference in numbers is not an event.
  if (!before.loaded || now.level < before.level || now.endings.size() < before.endings.size()) return;
  constexpr int kChallenge = 5;  // it has a save of its own, so entering it is not a level up
  if (now.level == kChallenge && before.level != kChallenge) return;
  if (now.coins != before.coins) tell(Happening::kCoins, now.coins - before.coins);
  if (now.max_lives == before.max_lives && now.lives != before.lives) {
    tell(now.lives < before.lives ? Happening::kLifeLost : Happening::kLifeBack, std::abs(now.lives - before.lives));
  }
  if (now.level > before.level) {
    tell(Happening::kLevelUp);
  } else if (now.level_wins > before.level_wins) {
    tell(Happening::kRoundWon);
  }
  if (const int more = belongings(now) - belongings(before); more > 0) tell(Happening::kFound, more);
  if (now.endings.size() > before.endings.size()) tell(Happening::kEndingReached);
  compare_battle(before.battle, now.battle);
}

void StageMachine::step(const game::State& now, double seconds) {
  constexpr double kLongestGap = 1.5;
  if (now.loaded) compare(before_, now);
  before_ = now;
  if (const auto next = stage_of(now)) {
    between_steps_ = 0;
    enter(*next);
    return;
  }
  between_steps_ += seconds;
  if (!in_battle(stage_) || between_steps_ > kLongestGap) enter(Stage::kDeal);
}

}  // namespace pukey::story
