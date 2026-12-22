#include <set>
#include <string>
#include <utility>

#include "check.hh"
#include "story/catalog.hh"
#include "story/graph.hh"

using pukey::game::State;
using namespace pukey::story;

namespace {

bool route_contains(std::string_view target, std::string_view step, const State& state) {
  for (const Node* node : remaining_route(*find_node(target), state)) {
    if (node->id == step) return true;
  }
  return false;
}

void give_cursed_souls(State& s, int count) {
  s.souls.clear();
  for (int i = 0; i < count; ++i) s.souls.emplace(pukey::game::kCursedSouls[i], 1);
}

// Level 3, three wins, both keys.
State saved_game() {
  State s;
  s.loaded = true;
  s.level = 3;
  s.level_wins = 3;
  s.endings = {1};
  s.keys = {"KEY_GOLD", "KEY_SILVER"};
  s.keys_ever = {"KEY_SILVER", "KEY_GOLD"};
  s.tips = {"Memo000", "LustSoul", "Memo140"};
  s.nights = 1;
  return s;
}

void graph_is_consistent() {
  std::set<std::string_view> ids;
  std::set<std::pair<int, int>> cells;
  std::set<int> endings;
  for (const Node& node : nodes()) {
    CHECK(ids.insert(node.id).second);
    CHECK(cells.insert({node.column, node.row}).second);
    CHECK(node.done != nullptr);
    CHECK(!node.how.empty());
    if (node.ending != 0) CHECK(endings.insert(node.ending).second);
  }
  CHECK(endings.size() == 11);
  for (const Edge& edge : edges()) {
    const Node* from = find_node(edge.from);
    const Node* to = find_node(edge.to);
    CHECK(from != nullptr && to != nullptr);
    if (from != nullptr && to != nullptr) CHECK(from->column < to->column);  // arrows go right, so there are no cycles
  }
}

// An extra key moves the player to the next level at once, and a missing one breaks the scene.
void checkpoints_match_their_level() {
  using Kind = pukey::game::Checkpoint::Kind;
  for (const Node& node : nodes()) {
    const auto& point = node.checkpoint;
    if (point.kind == Kind::kNone) continue;
    const bool silver = pukey::game::contains(point.keys, "KEY_SILVER");
    const bool gold = pukey::game::contains(point.keys, "KEY_GOLD");
    CHECK(!(point.level == 1 && silver));
    CHECK(!(point.level == 2 && (gold || !silver)));
    CHECK(point.wins == 0 || point.level != 0);
    CHECK(point.level != 0 || point.keys.empty());
    if (point.kind == Kind::kSearchAfterLoss) CHECK(point.wins == 0);
    if (point.kind == Kind::kBattle) CHECK(point.wins < 3);  // with three the game would raise the level at once
    if (point.kind == Kind::kBattle) CHECK(point.script.empty());  // the buttons of the battle would stay on top of the scene
  }
}

void script_paths_match_the_game() {
  using pukey::game::script_path;
  CHECK(script_path("CS_EVENT_120_00") == "/Game/Bacchus/EventScript/Event/EVENT_120/CS_EVENT_120_00.CS_EVENT_120_00");
  CHECK(script_path("CS_EVENT_END05_00") ==
        "/Game/Bacchus/EventScript/Event/EVENT_END05/CS_EVENT_END05_00.CS_EVENT_END05_00");
  CHECK(script_path("CS_Search_BarDrink") == "/Game/Bacchus/EventScript/Search/CS_Search_BarDrink.CS_Search_BarDrink");
}

void fork_rules_follow_the_script() {
  State s = saved_game();
  CHECK(is_ready(*find_node("fork"), s));
  CHECK(is_ready(*find_node("ending3"), s));
  CHECK(!is_ready(*find_node("ending4"), s));
  CHECK(!is_ready(*find_node("recall"), s));
  s.souls["SOULS_UNIQUE_ICE01"] = 1;
  s.souls["SOULS_UNIQUE_ICE02"] = 1;
  CHECK(is_ready(*find_node("ending3"), s));  // two of the three change nothing: the door still leads to ending 3
  CHECK(!is_ready(*find_node("ending4"), s));
  s.souls["SOULS_UNIQUE_ICE03"] = 1;
  CHECK(!is_ready(*find_node("ending3"), s));
  CHECK(is_ready(*find_node("ending4"), s));
  s.endings.push_back(3);
  CHECK(is_ready(*find_node("recall"), s));
  s.endings_this_run.push_back(8);
  CHECK(!is_ready(*find_node("recall"), s));
  s.keys.push_back("KEY_GODDESS_FRAGMENT");
  CHECK(is_ready(*find_node("recall"), s));
}

// The door leads to ending 4 with all three Cursed Souls and to ending 3 otherwise, once per run each. So after ending 3
// the choice is gone until the third soul: this is where the game leaves the player without any hint.
void door_depends_on_all_three_souls() {
  for (const int souls : {0, 1, 2, 3}) {
    for (const bool had3 : {false, true}) {
      for (const bool had4 : {false, true}) {
        State s = saved_game();
        give_cursed_souls(s, souls);
        if (had3) s.endings_this_run.push_back(3);
        if (had4) s.endings_this_run.push_back(4);
        CHECK(is_ready(*find_node("ending3"), s) == (souls < 3 && !had3));
        CHECK(is_ready(*find_node("ending4"), s) == (souls == 3 && !had4));
      }
    }
  }
}

// The game over comes at a loss with an empty counter: a loss at one life only empties it.
void game_over_needs_an_empty_counter() {
  State s = saved_game();
  s.max_lives = 2;
  s.lives = 1;
  CHECK(!is_ready(*find_node("ending1"), s));
  s.lives = 0;
  CHECK(is_ready(*find_node("ending1"), s));
}

// A trip must bring exactly what the scene behind it checks.
void door_checkpoints_carry_the_right_souls() {
  const auto ending4 = find_node("ending4")->checkpoint;
  for (const std::string_view soul : pukey::game::kCursedSouls) CHECK(pukey::game::contains(ending4.souls, soul));
  const auto ending3 = find_node("ending3")->checkpoint;
  CHECK(ending3.souls.empty() && ending3.without_souls.size() == 1);  // the souls that do not matter stay
  CHECK(find_node("cursed")->checkpoint.kind == pukey::game::Checkpoint::Kind::kSearchAfterLoss);
}

// The game does not sell a soul twice. A trip to a mirror takes the soul back, otherwise the mirror would be empty.
void trips_to_a_mirror_find_a_soul_there() {
  const std::pair<std::string_view, std::string_view> kMirrors[] = {
      {"silver", "SOULS_SPECIAL_SILVER01"}, {"gold", "SOULS_SPECIAL_GOLD01"}, {"cursed", "SOULS_UNIQUE_ICE03"}};
  for (const auto& [node, soul] : kMirrors) {
    const auto& checkpoint = find_node(node)->checkpoint;
    CHECK(pukey::game::contains(checkpoint.without_souls, soul));
    CHECK(!checkpoint.then.empty());
  }
}

void third_painting_works_once() {
  State s = saved_game();
  s.paintings = {"FamRoomPainting", "ToiletPainting"};
  CHECK(is_ready(*find_node("ending7"), s));
  s.endings.push_back(7);
  CHECK(!is_ready(*find_node("ending7"), s));
}

void current_node_prefers_running_script() {
  State s = saved_game();
  CHECK(current_node(s) == find_node("keys"));
  s.running_scripts = {"CS_EVENT_120_00"};
  CHECK(current_node(s) == find_node("fork"));
  s.running_scripts = {"CS_Comic_Enter", "CS_EVENT_END02_00", "CS_EVENT_120_00", "CS_Serach_ConfirmFinishSearch"};
  CHECK(current_node(s) == find_node("ending3"));  // an ending started from the fork
  s.souls["SOULS_UNIQUE_ICE01"] = 1;
  CHECK(current_node(s) == find_node("ending3"));
  s.souls["SOULS_UNIQUE_ICE02"] = s.souls["SOULS_UNIQUE_ICE03"] = 1;
  CHECK(current_node(s) == find_node("ending4"));
  CHECK(current_node(State{}) == nullptr);
}

// Both keys are back, but Femme has gone to her room: the stool is closed, so the player is at her door, not at the keys.
void femme_in_her_room_changes_the_place() {
  State s = saved_game();
  s.fam_in_room = true;
  CHECK(current_node(s) == find_node("famroom"));
  CHECK(!is_ready(*find_node("fork"), s));
  s.level_wins = 1;
  s.keys.clear();
  CHECK(current_node(s) == find_node("famroom"));
  s.running_scripts = {"CS_EVENT_090_00", "CS_Search_FamRoomDoor"};
  CHECK(current_node(s) == find_node("night"));
  s.running_scripts = {"CS_EVENT_100_00", "CS_EVENT_090_00"};
  CHECK(current_node(s) == find_node("ending2"));
  s.running_scripts.clear();  // the night takes Femme off the list and leaves the player inside
  s.fam_in_room = false;
  s.player_in_fam_room = true;
  CHECK(current_node(s) == find_node("night"));
  CHECK(!is_ready(*find_node("fork"), s));
  CHECK(is_ready(*find_node("painting1"), s));
  s.running_scripts = {"CS_EVENT_090_01", "CS_Search_FamRoomExit"};
  CHECK(current_node(s) == find_node("back"));
}

void routes_skip_finished_steps() {
  const State s = saved_game();
  CHECK(!route_contains("ending9", "level2", s));
  CHECK(!route_contains("ending9", "night", s));
  CHECK(route_contains("ending9", "kiss", s));
  CHECK(route_contains("ending9", "fragment", s));
  CHECK(remaining_route(*find_node("ending9"), s).back() == find_node("ending9"));
  const auto next = prospects(s);
  CHECK(next.size() == 10);
  CHECK(next.front().steps_left <= next.back().steps_left);
}

void catalog_references_exist() {
  CHECK(souls().size() == 54);
  CHECK(tricks().size() == 10);
  for (const Soul& soul : souls()) {
    const bool about_trick = soul.boon == Boon::kDrink || soul.boon == Boon::kTrick || soul.boon == Boon::kOften;
    CHECK(about_trick == (find_trick(soul.trick) != nullptr));
    CHECK(soul.required_soul.empty() || find_soul(soul.required_soul) != nullptr);
    CHECK(soul.rank >= 0 && soul.rank <= 5);
  }
}

}  // namespace

void test_story() {
  graph_is_consistent();
  checkpoints_match_their_level();
  script_paths_match_the_game();
  fork_rules_follow_the_script();
  door_depends_on_all_three_souls();
  game_over_needs_an_empty_counter();
  door_checkpoints_carry_the_right_souls();
  trips_to_a_mirror_find_a_soul_there();
  third_painting_works_once();
  current_node_prefers_running_script();
  femme_in_her_room_changes_the_place();
  routes_skip_finished_steps();
  catalog_references_exist();
}
