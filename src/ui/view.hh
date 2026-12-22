#pragma once
#include <functional>
#include <string>
#include <vector>

#include "game/cheats.hh"
#include "game/state.hh"
#include "saves/slots.hh"
#include "story/stage.hh"
#include "ui/preferences.hh"

namespace pukey::ui {

// Everything the interface needs for a frame. Put together by the game thread.
struct View {
  game::State state;
  story::Stage stage = story::Stage::kTitle;
  std::vector<story::Event> events;  // the latest events, the oldest first
  std::vector<saves::Slot> slots;
  std::vector<std::string> visited;  // nodes the player has ever been to
  std::string status;                // result of the last command, in the chosen language
  int status_number = 0;             // grows with every message: the same one twice in a row is news too
  bool busy = false;                 // automatic travel is under way
};

struct Command {
  enum class Kind { kTravel, kSaveSlot, kRestoreSlot, kDeleteSlot, kCheatAction, kPreferences };
  Kind kind = Kind::kTravel;
  std::string argument;
  game::CheatAction action{};
  Preferences preferences{};
};
using Send = std::function<void(Command)>;

}  // namespace pukey::ui
