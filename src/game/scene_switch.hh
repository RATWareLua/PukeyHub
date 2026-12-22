#pragma once
#include "game/state_reader.hh"

namespace pukey::game {

// Stops drawing the scene while the menu covers all of it with the frozen last frame: the scene is nearly
// all the GPU works on. Logic, sound and the interface of the game go on as usual. Game thread only.
class SceneSwitch {
 public:
  explicit SceneSwitch(StateReader& reader) : reader_(reader) {}
  void set_paused(bool paused);

 private:
  StateReader& reader_;
  bool paused_ = false;  // we stopped it, so we turn it back on
};

}  // namespace pukey::game
