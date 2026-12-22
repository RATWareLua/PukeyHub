#pragma once
#include <string_view>
#include <vector>

#include "game/state.hh"
#include "i18n/text.hh"

namespace pukey::story {

// What the player is doing right now. Battle stages mirror the states of the game (GA_MainGameState_*).
enum class Stage {
  kTitle,       // main menu
  kScene,       // a story scene is playing
  kEnding,
  kSearchWon,   // the bar after a win
  kSearchLost,  // the restroom after a loss
  kDeal,        // start of a round: the hand, the glasses, the water
  kTricks,      // picking a trick
  kCoin,        // a coin in the air
  kRules,       // Femme is changing the rules
  kShuffle,
  kPickGlass,
  kFamPicks,
  kCheers,
  kFamDown,
  kPlayerDown,
  kBothDown,
};

// What has just happened. amount: by how much the number changed.
enum class Happening {
  kDrank, kFamDrank, kCoins, kLifeLost, kLifeBack, kRoundWon, kRoundLost, kLevelUp, kFound, kEndingReached, kFamTrick,
};
struct Event {
  int number = 0;  // grows with every event
  Happening what{};
  int amount = 0;
};

[[nodiscard]] bool in_battle(Stage stage);
[[nodiscard]] bool is_players_turn(Stage stage);
// What to show under the name of the place; empty outside a battle.
[[nodiscard]] i18n::Text stage_hint(Stage stage);

// Remembers which events have been shown.
class EventReader {
 public:
  [[nodiscard]] std::vector<Event> fresh(const std::vector<Event>& events);

 private:
  int seen_ = 0;
};

// Watches the snapshots of the game and turns them into stages and events. One call of step is one snapshot.
class StageMachine {
 public:
  void step(const game::State& now, double seconds);
  [[nodiscard]] Stage stage() const noexcept { return stage_; }
  // The latest events, the oldest first.
  [[nodiscard]] const std::vector<Event>& events() const noexcept { return events_; }

 private:
  void compare(const game::State& before, const game::State& now);
  void compare_battle(const game::Battle& before, const game::Battle& now);
  void enter(Stage next);
  void tell(Happening what, int amount = 1);

  game::State before_;
  Stage stage_ = Stage::kTitle;
  double between_steps_ = 0;  // for how many seconds the game has not told the battle stage
  std::vector<Event> events_;
  int count_ = 0;
};

}  // namespace pukey::story
