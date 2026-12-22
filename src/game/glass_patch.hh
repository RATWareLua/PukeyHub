#pragma once
#include <cstddef>
#include <map>
#include <vector>

#include "engine/object.hh"

namespace pukey::game {

// The strength on every glass instead of "?". Only the label of a glass changes: the "glass is open" flag
// itself stays as it was, so the rules of the game and Fam's moves are the same.
class GlassPatch {
 public:
  // Once per tick while the cheat is on: the player must not see stale numbers after a shuffle.
  void keep(const std::vector<engine::Address>& glasses);
  void undo(const std::vector<engine::Address>& glasses);

 private:
  [[nodiscard]] bool install(engine::Address function);

  engine::Handle function_;            // which copy of the function is already patched
  std::vector<std::size_t> places_;    // where; empty: there was nothing to patch
  std::map<engine::Address, int> ages_;  // how many ticks a glass has been on the table
};

}  // namespace pukey::game
