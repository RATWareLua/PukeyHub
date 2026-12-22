#pragma once
#include <string_view>

#include "game/checkpoint.hh"
#include "game/state_reader.hh"
#include "i18n/problem.hh"

namespace pukey::game {

// Changes the game with its own functions. Every method is for the game thread only.
class Commander {
 public:
  explicit Commander(StateReader& reader) : reader_(reader) {}

  // Reads GameData.sav from the disk again and continues the game like the Continue button of the menu.
  [[nodiscard]] i18n::Problem reload_save();
  // The same, but the save in memory is first adjusted to the checkpoint. The file on the disk does not change.
  [[nodiscard]] i18n::Problem open(const Checkpoint& checkpoint);
  [[nodiscard]] i18n::Problem run_script(std::string_view script);

 private:
  [[nodiscard]] i18n::Problem activate(engine::Address save);
  [[nodiscard]] i18n::Problem continue_game();
  [[nodiscard]] i18n::Problem grant_items(engine::Address save, const Checkpoint& checkpoint);
  [[nodiscard]] i18n::Problem place_souls(engine::Address save, bool after_win);
  [[nodiscard]] i18n::Problem remember_last_battle(engine::Address snapshot);

  StateReader& reader_;
};

}  // namespace pukey::game
