#include "check.hh"
#include "game/world_moment.hh"

using pukey::game::is_another_world;
using pukey::game::WorldMoment;

namespace {

constexpr std::uintptr_t kHere = 0x1000;
constexpr std::uintptr_t kElsewhere = 0x2000;

void new_world_is_noticed() {
  CHECK(is_another_world(WorldMoment{kHere, 90}, WorldMoment{kElsewhere, 0.1}));
  CHECK(is_another_world(WorldMoment{kHere, 90}, WorldMoment{kHere, 0.1}));  // the old memory went to the new world
}

void same_world_is_not_an_arrival() {
  CHECK(!is_another_world(WorldMoment{kHere, 90}, WorldMoment{kHere, 90.1}));
  CHECK(!is_another_world(WorldMoment{kHere, 90}, WorldMoment{kHere, 90}));  // the game is paused
  CHECK(!is_another_world(WorldMoment{kHere, 90}, WorldMoment{0, 0}));       // between the worlds there is none
}

}  // namespace

void test_world_moment() {
  new_world_is_noticed();
  same_world_is_not_an_arrival();
}
