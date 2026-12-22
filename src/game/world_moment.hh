#pragma once
#include <cstdint>

namespace pukey::game {

// A moment in the life of a world of the game. The address alone does not tell the worlds apart: the memory of the old
// one may go to the new one. But the clock of every world starts from zero.
struct WorldMoment {
  std::uintptr_t world = 0;  // 0: there is no world, the game is loading one
  double age = 0;            // in seconds
};

[[nodiscard]] constexpr bool is_another_world(WorldMoment before, WorldMoment now) {
  return now.world != 0 && (now.world != before.world || now.age < before.age);
}

}  // namespace pukey::game
