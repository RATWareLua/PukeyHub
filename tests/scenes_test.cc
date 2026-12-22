#include <algorithm>
#include <set>

#include "check.hh"
#include "story/graph.hh"
#include "ui/art.hh"
#include "ui/scenes.hh"

using namespace pukey;

namespace {

// A state of the game in which the player is at this node.
game::State state_at(const story::Node& node) {
  game::State s{.loaded = true, .place = game::Place::kSearchAfterWin, .level = 1};
  if (node.id == "cursed") s.souls["SOULS_UNIQUE_ICE01"] = 1;
  if (node.id == "ending4") {
    for (const std::string_view soul : game::kCursedSouls) s.souls.emplace(soul, 1);
  }
  if (node.id == "ending4") s.running_scripts = {"CS_EVENT_END02_00"};
  if (node.id == "kiss") {
    s.level = 3;
    s.unlocked_drinks = {70};
  }
  if (s.running_scripts.empty() && !node.script.empty()) s.running_scripts = {std::string(node.script)};
  return s;
}

void every_scene_can_be_reached() {
  for (const story::Node& node : story::nodes()) {
    const std::string_view shown = ui::scene_for(state_at(node)).node;
    if (shown != node.id) std::printf("node %s shows the scene %s\n", node.id.data(), shown.data());
    CHECK(shown == node.id);
  }
}

}  // namespace

// Every story node has a scene of its own, and all its pictures are loaded beforehand.
void test_scenes() {
  every_scene_can_be_reached();
  const auto needed = ui::art::needed({{1, 4}});
  const auto is_loaded = [&](const std::string& asset) { return std::ranges::find(needed, asset) != needed.end(); };
  for (const story::Node& node : story::nodes()) {
    if (ui::scene_of(node.id).node != node.id) std::printf("no scene for the node %s\n", node.id.data());
    CHECK(ui::scene_of(node.id).node == node.id);
  }
  for (const ui::Scene& scene : ui::scenes()) {
    CHECK(is_loaded(ui::mascot_of(scene, true).asset));
    CHECK(is_loaded(ui::mascot_of(scene, false).asset));
    CHECK(!scene.lines[0].empty());
    for (const ui::art::Soul soul : scene.souls) CHECK(soul == ui::art::Soul::kNone || is_loaded(ui::art::soul(soul)));
  }
  CHECK(std::set<std::string>(needed.begin(), needed.end()).size() == needed.size());
  CHECK(is_loaded(ui::art::trick_card(1, 4)));
}
