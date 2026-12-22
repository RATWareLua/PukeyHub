#include "game/scene_switch.hh"

#include "engine/call.hh"

namespace pukey::game {

using engine::Call;

void SceneSwitch::set_paused(bool paused) {
  if (paused == paused_) return;
  const engine::Address game = reader_.game_instance();
  if (game == 0) return;
  if (paused) {
    Call drawn = Call::on_library("GameplayStatics", "GetEnableWorldRendering");
    if (!drawn.with("WorldContextObject", game).run() || !drawn.result<bool>()) return;  // the game has turned it off itself
  }
  Call change = Call::on_library("GameplayStatics", "SetEnableWorldRendering");
  if (change.with("WorldContextObject", game).with("bEnable", !paused).run()) paused_ = paused;
}

}  // namespace pukey::game
