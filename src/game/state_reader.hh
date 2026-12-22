#pragma once
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "engine/object.hh"
#include "engine/record.hh"
#include "game/state.hh"
#include "game/world_moment.hh"

namespace pukey::game {

// Builds a snapshot of the game. All methods are for the game thread only.
class StateReader {
 public:
  [[nodiscard]] State read();
  [[nodiscard]] engine::Address world() const noexcept { return moment_.world; }
  [[nodiscard]] WorldMoment moment() const noexcept { return moment_; }
  // The game object outlives any world, so it serves between loadings too. 0: not found yet.
  [[nodiscard]] engine::Address game_instance() const { return engine::is_alive(game_instance_) ? game_instance_.object : 0; }
  // A subsystem of the current world or of the game; 0 if it does not exist yet.
  [[nodiscard]] engine::Address subsystem(std::string_view class_name);
  // The state the battle is in; 0: no battle, or the game is just moving on to the next state.
  [[nodiscard]] engine::Address active_battle_step();

 private:
  void refresh_world();
  void forget_world();
  [[nodiscard]] engine::Record collection();  // the save with everything collected for good
  void read_progress(State& state);
  void read_souls(State& state);
  void read_place(State& state);
  void read_scripts(State& state);
  void read_battle(State& state);
  [[nodiscard]] std::vector<engine::Address> left_to_right(std::vector<engine::Address> glasses) const;
  [[nodiscard]] const std::string& cached_text(engine::Address object, std::string_view field);

  engine::Handle game_instance_;
  WorldMoment moment_;
  engine::Address controller_ = 0;  // the player controller, it also leads to the camera
  std::map<std::string, engine::Handle, std::less<>> subsystems_;
  std::vector<engine::Handle> battle_steps_;
  int steps_age_ = 0;  // requests until the next search for the battle states
  std::map<std::string, std::string, std::less<>> texts_;  // the key is the asset name and the field
  // Names of the running scripts. The game holds a script asset by a weak reference, and the garbage collector may
  // take it in the middle of a scene, so the name is remembered when first seen.
  std::map<engine::Address, std::string> script_names_;
};

}  // namespace pukey::game
