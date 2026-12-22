#pragma once
#include <filesystem>
#include <string>
#include <vector>

#include "game/state.hh"

namespace pukey::app {

// Story nodes the player has ever been to. Outlives a new game: kept in the folder of the hub.
class Visited {
 public:
  explicit Visited(std::filesystem::path file);
  void update(const game::State& state);
  [[nodiscard]] const std::vector<std::string>& ids() const noexcept { return ids_; }

 private:
  std::filesystem::path file_;
  std::vector<std::string> ids_;
};

}  // namespace pukey::app
