#pragma once
#include <vector>

#include "game/state.hh"
#include "story/graph.hh"

// A step-by-step plan from the current place to the chosen point of the story.
namespace pukey::story {

enum class TaskState { kDone, kMissing, kManual };

struct Task {
  i18n::Text text;
  TaskState state = TaskState::kManual;
  int count = 0;  // for countable ones: how many there are and how many are needed
  int goal = 0;
};

struct Step {
  const Node* node = nullptr;
  std::vector<Task> tasks;
};

// Why the target is out of reach in this run.
struct Obstacle {
  enum class Kind { kNone, kLevelIsBehind, kCursed };
  Kind kind = Kind::kNone;
  const Node* node = nullptr;  // where the way is blocked

  explicit operator bool() const { return kind != Kind::kNone; }
};

struct Plan {
  const Node* target = nullptr;
  std::vector<Step> steps;  // in order, the last one is the target; empty: the target is already behind
  Obstacle obstacle;

  // What to do right now; nullptr: nothing.
  [[nodiscard]] const Task* next_task() const;
  [[nodiscard]] bool leads_through(const Node& node) const;
  // Whether the way from here to the target goes by this arrow. An arrow from a step long behind counts only when
  // nothing ahead leads to the same place.
  [[nodiscard]] bool runs_along(const Edge& edge, const game::State& state) const;
};

[[nodiscard]] std::vector<Task> tasks_of(const Node& node, const game::State& state);
[[nodiscard]] Plan make_plan(const Node& target, const game::State& state);

}  // namespace pukey::story
