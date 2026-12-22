#include "check.hh"
#include "story/advisor.hh"

using namespace pukey;

namespace {

game::Glass glass(int gain, bool taken = false) {
  return {.drink = "x", .alcohol = gain, .player_gain = gain, .fam_gain = gain, .taken = taken};
}

game::Battle battle(int player, int player_max, int fam, int fam_max) {
  game::Battle b;
  b.active = true;
  b.player = {player, player_max};
  b.fam = {fam, fam_max};
  return b;
}

}  // namespace

void test_advisor() {
  CHECK(story::advise(game::Battle{}).glasses.empty());

  auto b = battle(0, 14, 0, 30);
  b.glasses = {glass(9), glass(1), glass(5)};
  CHECK(story::advise(b).glasses.front().index == 1);
  CHECK(story::advise(b).glasses.front().place == 2);

  b.glasses = {glass(9), glass(4, true), glass(1)};  // a taken glass is no longer on the bar
  CHECK(story::advise(b).glasses.front().index == 2);
  CHECK(story::advise(b).glasses.front().place == 2);

  b = battle(10, 14, 28, 30);
  b.glasses = {glass(9), glass(1), glass(5)};
  auto advice = story::advise(b);
  CHECK(advice.glasses.front().index == 1);
  CHECK(advice.glasses.front().outcome == story::Outcome::kWin);
  CHECK(advice.glasses.back().outcome == story::Outcome::kBust);

  b.fam_overkill_only = true;
  CHECK(story::advise(b).glasses.front().fam_bust_chance == 0);

  b = battle(14, 14, 0, 30);
  b.glasses = {glass(1), glass(-3, true)};
  advice = story::advise(b);
  CHECK(advice.glasses.size() == 1);
  CHECK(advice.glasses.front().outcome == story::Outcome::kBust);
}
