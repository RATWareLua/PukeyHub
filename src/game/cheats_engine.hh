#pragma once
#include <string_view>
#include <vector>

#include "game/cheats.hh"
#include "game/glass_patch.hh"
#include "game/state_reader.hh"
#include "i18n/problem.hh"

namespace pukey::game {

// Keeps the chosen cheats going and puts everything back when they are switched off. Game thread only.
class CheatsEngine {
 public:
  explicit CheatsEngine(StateReader& reader) : reader_(reader) {}

  void set(const CheatSettings& wanted) { wanted_ = wanted; }
  // A one-time action.
  [[nodiscard]] i18n::Problem act(CheatAction action, const State& state);
  // Once a tick, with a fresh snapshot of the game.
  void step(const State& state);
  // Takes every cheat off; called before the hub is unloaded.
  void undo();

 private:
  [[nodiscard]] engine::Address drinker(const char* who);
  [[nodiscard]] std::vector<engine::Address> glasses();
  [[nodiscard]] i18n::Problem finish_round(std::string_view next_step);

  void keep_sober(const State& state);
  void restore_limit();
  void keep_lives(const State& state);
  void keep_search(const State& state);
  void keep_speed(float speed);
  void keep_winning(const State& state);
  void keep_tricks_open();

  StateReader& reader_;
  CheatSettings wanted_;
  CheatSettings active_;
  GlassPatch glass_patch_;
  engine::Handle sobered_;   // whose intoxication limit is raised
  int raised_limit_ = 0;     // by how much
  bool round_won_ = false;   // the win of this battle has been called already
};

}  // namespace pukey::game
