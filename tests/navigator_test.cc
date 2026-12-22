#include <string>
#include <vector>

#include "check.hh"
#include "story/mood.hh"
#include "story/navigator.hh"

using pukey::game::Place;
using pukey::game::State;
using namespace pukey::story;

namespace {

State run_at_level(int level, int wins) {
  State s;
  s.loaded = true;
  s.place = Place::kSearchAfterWin;
  s.level = level;
  s.level_wins = wins;
  return s;
}

std::string route(std::string_view target, const State& state) {
  std::string line;
  for (const Step& step : make_plan(*find_node(target), state).steps) line.append(step.node->id).append(" ");
  return line;
}

void fresh_run_goes_through_every_level() {
  const State s = run_at_level(1, 1);
  CHECK(route("ending3", s) == "silver level2 gold level3 keys fork ending3 ");
  const Plan plan = make_plan(*find_node("ending3"), s);
  CHECK(!plan.obstacle);
  const Task* next = plan.next_task();
  CHECK(next != nullptr && next->text == pukey::i18n::Text("when.wins1") && next->count == 1 && next->goal == 3);
}

// Endings of earlier runs must not "close" the fork in a new one.
void old_endings_do_not_shorten_the_route() {
  State s = run_at_level(1, 0);
  s.endings = {3, 8, 9};
  CHECK(route("ending3", s) == "silver level2 gold level3 keys fork ending3 ");
}

void fork_comes_after_the_fragment() {
  State s = run_at_level(3, 3);
  s.keys = {"KEY_SILVER", "KEY_GOLD"};
  CHECK(route("ending9", s) == "famroom night kiss fragment fork recall level4 final ending9 ");
  s.fam_in_room = true;
  CHECK(route("ending9", s) == "night kiss fragment fork recall level4 final ending9 ");
}

// Every Cursed Soul takes a loss of its own, so the way goes through the restroom until all three are there.
void cursed_souls_take_a_loss_each() {
  State s = run_at_level(3, 3);
  s.keys = {"KEY_SILVER", "KEY_GOLD"};
  s.souls["SOULS_UNIQUE_ICE01"] = 1;
  CHECK(route("ending4", s) == "loss cursed fork ending4 ");
  s.place = Place::kSearchAfterLoss;
  CHECK(route("ending4", s) == "cursed fork ending4 ");
  const Plan plan = make_plan(*find_node("cursed"), s);
  CHECK(plan.steps.size() == 1);
  const auto& souls = plan.steps.front().tasks.back();
  CHECK(souls.count == 1 && souls.goal == 3 && souls.state == TaskState::kMissing);
  s.place = Place::kSearchAfterWin;
  s.souls["SOULS_UNIQUE_ICE02"] = s.souls["SOULS_UNIQUE_ICE03"] = 1;
  CHECK(route("ending4", s) == "fork ending4 ");
}

void every_night_needs_the_room_open() {
  State s = run_at_level(3, 1);
  s.nights = 1;
  CHECK(route("ending2", s) == "famroom ending2 ");
  s.fam_in_room = true;
  s.nights = 2;
  CHECK(route("ending2", s) == "ending2 ");
}

// Femme in the back room closes the stool: whatever takes it starts with calling her back.
void taken_room_comes_first() {
  State s = run_at_level(3, 3);
  s.keys = {"KEY_SILVER", "KEY_GOLD"};
  s.tips = {"LustSoul"};
  s.nights = 1;
  s.fam_in_room = true;
  CHECK(route("ending3", s) == "back fork ending3 ");
  CHECK(make_plan(*find_node("ending3"), s).next_task()->text == pukey::i18n::Text("when.call_back"));
  CHECK(route("back", s) == "back ");
  CHECK(route("kiss", s) == "kiss ");
  CHECK(route("fragment", s) == "kiss back fragment ");
  CHECK(route("painting1", s) == "night painting1 ");
  CHECK(route("loss", s) == "back loss ");
  s.level_wins = 1;
  s.keys.clear();
  CHECK(route("ending3", s) == "back keys fork ending3 ");
  s.nights = 0;
  s.tips.clear();
  CHECK(route("ending9", s) == "night keys kiss fragment fork recall level4 final ending9 ");
}

std::string arrows(std::string_view target, const State& state) {
  const Plan plan = make_plan(*find_node(target), state);
  std::string line;
  for (const Edge& edge : edges()) {
    if (plan.runs_along(edge, state)) line.append(edge.from).append(">").append(edge.to).append(" ");
  }
  return line;
}

// The map must not point from the keys straight to the fork while Femme is away: that is where the player got stuck.
void arrows_start_where_the_player_is() {
  State s = run_at_level(3, 3);
  s.keys = {"KEY_SILVER", "KEY_GOLD"};
  s.tips = {"LustSoul"};
  s.nights = 1;
  CHECK(arrows("ending3", s) == "keys>fork fork>ending3 ");
  s.fam_in_room = true;
  CHECK(arrows("ending3", s) == "back>fork fork>ending3 famroom>back ");
  s.fam_in_room = false;
  s.player_in_fam_room = true;
  CHECK(arrows("ending3", s) == "back>fork fork>ending3 night>back ");
  s.player_in_fam_room = false;
  CHECK(arrows("fragment", s) == "night>kiss kiss>fragment ");
}

void way_out_of_the_room() {
  State s = run_at_level(3, 1);
  s.tips = {"LustSoul"};
  s.nights = 1;
  s.player_in_fam_room = true;
  CHECK(route("painting1", s) == "painting1 ");
  CHECK(route("back", s) == "back ");
  CHECK(route("ending3", s) == "back keys fork ending3 ");
  CHECK(route("ending2", s) == "back famroom ending2 ");
  s.player_in_fam_room = false;
  CHECK(route("painting1", s) == "famroom night painting1 ");
  CHECK(route("back", s).empty());
}

void plan_reports_a_closed_path() {
  State s = run_at_level(4, 0);
  CHECK(make_plan(*find_node("ending3"), s).obstacle.kind == Obstacle::Kind::kLevelIsBehind);
  CHECK(!make_plan(*find_node("ending9"), s).obstacle);
  s = run_at_level(3, 3);
  s.souls["SOULS_UNIQUE_ICE01"] = 1;
  CHECK(!make_plan(*find_node("ending3"), s).obstacle);
  s.souls["SOULS_UNIQUE_ICE02"] = s.souls["SOULS_UNIQUE_ICE03"] = 1;
  CHECK(make_plan(*find_node("ending3"), s).obstacle.kind == Obstacle::Kind::kCursed);
  CHECK(!make_plan(*find_node("ending4"), s).obstacle);
}

void reached_target_leaves_nothing_to_do() {
  State s = run_at_level(3, 0);
  s.endings_this_run = {5};
  CHECK(make_plan(*find_node("ending5"), s).steps.empty());
  CHECK(make_plan(*find_node("level2"), s).next_task() == nullptr);
}

void every_plan_ends_at_its_target() {
  for (const State& s : {run_at_level(1, 0), run_at_level(3, 2), run_at_level(4, 1)}) {
    for (const Node& node : nodes()) {
      const Plan plan = make_plan(node, s);
      if (!plan.steps.empty()) CHECK(plan.steps.back().node == &node);
    }
  }
}

void mood_follows_the_place() {
  CHECK(mood_of(State{}) == Mood::kTitle);
  State s = run_at_level(3, 0);
  CHECK(mood_of(s) == Mood::kBar);
  s.max_lives = 3;
  s.lives = 3;
  CHECK(haze(s) == 0);
  s.lives = 1;
  CHECK(haze(s) == 0);  // a loss here is not the end yet
  s.lives = 0;
  CHECK(haze(s) > 0);
  s.souls["SOULS_UNIQUE_ICE01"] = 1;
  CHECK(mood_of(s) == Mood::kCursed);
  s.place = Place::kSearchAfterLoss;
  CHECK(mood_of(s) == Mood::kToilet);
  CHECK(haze(s) > 0.5F);
  s = run_at_level(4, 0);
  CHECK(mood_of(s) == Mood::kHell);
  s = run_at_level(2, 0);
  s.place = Place::kBattle;
  s.battle.active = true;
  s.battle.player = {4, 20};
  CHECK(mood_of(s) == Mood::kBattle);
  CHECK(drunkenness(s) == 0);  // exactly 20% does not count for the game yet
  s.battle.player.alcohol = 5;
  const float tipsy = drunkenness(s);
  CHECK(tipsy > 0);
  s.battle.player.alcohol = 13;
  CHECK(drunkenness(s) > tipsy);
  CHECK(haze(s) == drunkenness(s));
  s.battle.player.alcohol = 30;
  CHECK(drunkenness(s) == 1);
  s.running_scripts = {"CS_EVENT_END05_00"};
  CHECK(mood_of(s) == Mood::kEnding);
}

}  // namespace

void test_navigator() {
  fresh_run_goes_through_every_level();
  old_endings_do_not_shorten_the_route();
  fork_comes_after_the_fragment();
  cursed_souls_take_a_loss_each();
  every_night_needs_the_room_open();
  taken_room_comes_first();
  arrows_start_where_the_player_is();
  way_out_of_the_room();
  plan_reports_a_closed_path();
  reached_target_leaves_nothing_to_do();
  every_plan_ends_at_its_target();
  mood_follows_the_place();
}
