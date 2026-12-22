#include <algorithm>

#include "check.hh"
#include "story/stage.hh"

using namespace pukey;
using story::Happening;
using story::Stage;

namespace {

game::State in_battle_at(const char* step) {
  game::State s{.loaded = true, .place = game::Place::kBattle, .level = 1};
  s.lives = s.max_lives = 3;
  s.battle.active = true;
  s.battle.step = step;
  s.battle.turn = 1;
  return s;
}

int count_of(const story::StageMachine& machine, Happening what) {
  return static_cast<int>(std::ranges::count(machine.events(), what, &story::Event::what));
}

void battle_steps_become_stages() {
  story::StageMachine machine;
  machine.step(in_battle_at("SelectTrickCard"), 0.1);
  CHECK(machine.stage() == Stage::kTricks);
  CHECK(story::is_players_turn(machine.stage()));
  machine.step(in_battle_at("SelectGlassBartender"), 0.1);
  CHECK(machine.stage() == Stage::kFamPicks);
  machine.step({}, 0.1);
  CHECK(machine.stage() == Stage::kTitle);
}

void gap_between_steps_keeps_the_stage() {
  story::StageMachine machine;
  machine.step(in_battle_at("SelectGlassPlayer"), 0.1);
  machine.step(in_battle_at(""), 0.1);
  CHECK(machine.stage() == Stage::kPickGlass);
  for (int i = 0; i < 20; ++i) machine.step(in_battle_at(""), 0.1);
  CHECK(machine.stage() == Stage::kDeal);
}

void changes_become_events() {
  story::StageMachine machine;
  game::State s = in_battle_at("Cheer");
  machine.step(s, 0.1);
  CHECK(machine.events().empty());
  s.battle.player.alcohol = 5;
  s.battle.fam.alcohol = 9;
  s.coins += 8;
  machine.step(s, 0.1);
  machine.step(s, 0.1);
  CHECK(count_of(machine, Happening::kDrank) == 1);
  CHECK(count_of(machine, Happening::kFamDrank) == 1);
  CHECK(machine.events().front().what == Happening::kCoins && machine.events().front().amount == 8);
  s.lives = 2;
  s.tips = {"Memo000"};
  s.level_wins = 1;
  machine.step(s, 0.1);
  CHECK(count_of(machine, Happening::kLifeLost) == 1);
  CHECK(count_of(machine, Happening::kFound) == 1);
  CHECK(count_of(machine, Happening::kRoundWon) == 1);
}

// Drinks in a new round and another save are not events.
void new_round_and_new_save_are_quiet() {
  story::StageMachine machine;
  game::State s = in_battle_at("Cheer");
  s.battle.turn = 5;
  s.battle.player.alcohol = 3;
  machine.step(s, 0.1);
  s.battle.turn = 1;
  s.battle.player.alcohol = 7;
  machine.step(s, 0.1);
  CHECK(machine.events().empty());
  s.level = 0;
  s.coins = 500;
  machine.step(s, 0.1);
  CHECK(machine.events().empty());
  s.level = 5;  // the Challenge
  s.coins = 0;
  machine.step(s, 0.1);
  CHECK(machine.events().empty());
  s.endings = {11};
  machine.step(s, 0.1);
  CHECK(count_of(machine, Happening::kEndingReached) == 1);
}

void reader_shows_each_event_once() {
  story::StageMachine machine;
  story::EventReader reader;
  game::State s = in_battle_at("Cheer");
  machine.step(s, 0.1);
  for (int i = 0; i < 50; ++i) {
    ++s.coins;
    machine.step(s, 0.1);
  }
  CHECK(machine.events().size() == 32);
  CHECK(reader.fresh(machine.events()).size() == 32);
  CHECK(reader.fresh(machine.events()).empty());
  ++s.coins;
  machine.step(s, 0.1);
  CHECK(reader.fresh(machine.events()).size() == 1);
}

}  // namespace

void test_stage() {
  battle_steps_become_stages();
  gap_between_steps_keeps_the_stage();
  changes_become_events();
  new_round_and_new_save_are_quiet();
  reader_shows_each_event_once();
}
