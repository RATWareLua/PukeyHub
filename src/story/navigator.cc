#include "story/navigator.hh"

#include <algorithm>

namespace pukey::story {
namespace {

Obstacle obstacle_on(const Node& node, const game::State& state) {
  if (node.only_level != 0 && state.level > node.only_level) return {Obstacle::Kind::kLevelIsBehind, &node};
  if (node.id == "ending3" && state.has_all_cursed_souls()) return {Obstacle::Kind::kCursed, &node};
  return {};
}

}  // namespace

std::vector<Task> tasks_of(const Node& node, const game::State& state) {
  std::vector<Task> tasks;
  tasks.reserve(node.conditions.size());
  for (const Condition& condition : node.conditions) {
    Task task{condition.text};
    if (condition.met != nullptr) task.state = condition.met(state) ? TaskState::kDone : TaskState::kMissing;
    if (condition.count != nullptr) {
      task.count = std::min(condition.count(state), condition.goal);
      task.goal = condition.goal;
    }
    tasks.push_back(task);
  }
  return tasks;
}

const Task* Plan::next_task() const {
  if (steps.empty()) return nullptr;
  const auto& tasks = steps.front().tasks;
  for (const TaskState wanted : {TaskState::kMissing, TaskState::kManual}) {
    const auto found = std::ranges::find(tasks, wanted, &Task::state);
    if (found != tasks.end()) return &*found;
  }
  return nullptr;
}

bool Plan::leads_through(const Node& node) const {
  return std::ranges::any_of(steps, [&](const Step& step) { return step.node == &node; });
}

bool Plan::runs_along(const Edge& edge, const game::State& state) const {
  if (!leads_through(*find_node(edge.to))) return false;
  const Node* here = current_node(state);
  const auto is_ahead = [&](const Edge& other) {
    const Node* from = find_node(other.from);
    return from == here || leads_through(*from);
  };
  if (is_ahead(edge)) return true;
  if (edge.optional || !find_node(edge.from)->done(state)) return false;
  return std::ranges::none_of(edges(), [&](const Edge& other) { return other.to == edge.to && is_ahead(other); });
}

Plan make_plan(const Node& target, const game::State& state) {
  Plan plan{.target = &target};
  if (!state.loaded || is_passed(target, state)) return plan;
  for (const Node* node : remaining_route(target, state)) {
    plan.steps.push_back({node, tasks_of(*node, state)});
    if (!plan.obstacle) plan.obstacle = obstacle_on(*node, state);
  }
  return plan;
}

}  // namespace pukey::story
