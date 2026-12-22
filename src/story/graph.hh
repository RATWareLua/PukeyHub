#pragma once
#include <span>
#include <string_view>
#include <vector>

#include "game/checkpoint.hh"
#include "game/state.hh"
#include "i18n/text.hh"

// The story graph, restored from the event scripts and the rules of the game.
namespace pukey::story {

enum class NodeKind { kLevel, kEvent, kFork, kBadEnding, kGoodEnding, kTrueEnding };

using Check = bool (*)(const game::State&);
using Count = int (*)(const game::State&);

struct Condition {
  i18n::Text text;
  Check met = nullptr;    // nullptr: something the player does or sheer luck, the state cannot tell
  Count count = nullptr;  // for countable conditions: how many of the goal are there
  int goal = 0;
};

struct Node {
  std::string_view id;
  i18n::Text title;
  NodeKind kind;
  int column;
  int row;
  i18n::Text summary;
  i18n::Text how;
  std::span<const Condition> conditions;
  Check done;
  std::string_view script;  // name of the script: while it runs, the player is here
  game::Checkpoint checkpoint;
  int ending = 0;
  int only_level = 0;  // the event happens on this level only; 0: on any
};

struct Edge {
  std::string_view from;
  std::string_view to;
  i18n::Text label;
  bool optional = false;  // one more way to get there, not something that has to be done first
};

[[nodiscard]] std::span<const Node> nodes();
[[nodiscard]] std::span<const Edge> edges();
[[nodiscard]] const Node* find_node(std::string_view id);

[[nodiscard]] bool is_met(const Condition& condition, const game::State& state);
[[nodiscard]] bool is_ready(const Node& node, const game::State& state);
// Node::done means "has ever been here", this one means "the step is behind in the current run".
[[nodiscard]] bool is_passed(const Node& node, const game::State& state);
// Where the player is now: by the running script, otherwise by the level and the place.
[[nodiscard]] const Node* current_node(const game::State& state);
// Everything left to do on the way to the node, in order; the node itself comes last.
[[nodiscard]] std::vector<const Node*> remaining_route(const Node& target, const game::State& state);

struct Prospect {
  const Node* ending;
  int steps_left;
};
// Endings not reached yet, the nearest first.
[[nodiscard]] std::vector<Prospect> prospects(const game::State& state);

}  // namespace pukey::story
