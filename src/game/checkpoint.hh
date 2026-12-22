#pragma once
#include <span>
#include <string>
#include <string_view>

#include "i18n/text.hh"

namespace pukey::game {

// A place in the playthrough the hub can move the game to.
struct Checkpoint {
  enum class Kind { kNone, kSearchAfterWin, kSearchAfterLoss, kBattle };
  Kind kind = Kind::kNone;
  int level = 0;  // 0: the level, the wins and the keys stay as they are
  // A minimum: extra wins on the same level are not taken away. A battle is different, there it is the exact
  // number: with three wins the game itself moves on to the next level when a battle starts.
  int wins = 0;
  // The silver and the golden key are given exactly as listed: an extra key would raise the level at once.
  // The Goddess Fragment is never taken away.
  std::span<const std::string_view> keys{};
  std::span<const std::string_view> souls{};
  std::span<const std::string_view> without_souls{};
  int nights = 0;
  bool fam_in_room = false;
  std::span<const std::string_view> paintings{};
  // The scene to start; empty: just be in this place. No scenes are started from a battle: the hand and the
  // buttons of the battle would stay on top of them.
  std::string_view script{};
  i18n::Text then{};  // what is left for the player to do
};

// "CS_EVENT_120_00" -> "/Game/Bacchus/EventScript/Event/EVENT_120/CS_EVENT_120_00.CS_EVENT_120_00"
[[nodiscard]] std::string script_path(std::string_view script);

}  // namespace pukey::game
