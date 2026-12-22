#pragma once
#include <string>

#include "game/cheats.hh"
#include "i18n/language.hh"
#include "ui/menu_key.hh"

namespace pukey::ui {

// Everything the player has set in the hub. Kept between launches.
struct Preferences {
  i18n::Language language = i18n::Language::kEnglish;
  int menu_key = kInsertKey;  // opens and closes the menu, one of kMenuKeys
  std::string target;        // the story node the navigator leads to; empty: no target
  bool goal_hud = true;      // the navigator goal on the screen while the menu is closed
  bool battle_hud = true;    // the battle hint while the menu is closed
  bool mood = true;          // the colors of the menu follow the game
  bool drunk = true;         // the menu sways when the player is drunk
  bool details = true;       // candles, souls, drops and lines of the companion
  bool motion = true;        // living backdrop and moving pictures
  bool freeze = true;        // the last frame of the game stays under the open menu, and the menu runs faster
  bool travel_slot = true;   // the save is copied to a new slot before every travel
  bool reveal_all = false;   // show names and conditions of what the player has not seen yet
  float scale = 1;
  game::CheatSettings cheats{};

  friend bool operator==(const Preferences&, const Preferences&) = default;
};

inline constexpr float kMinScale = 0.8F;
inline constexpr float kMaxScale = 1.3F;

}  // namespace pukey::ui
