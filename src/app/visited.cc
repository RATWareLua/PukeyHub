#include "app/visited.hh"

#include <fstream>

#include "story/graph.hh"

namespace pukey::app {

Visited::Visited(std::filesystem::path file) : file_(std::move(file)) {
  constexpr int kMaxLines = 256;
  std::ifstream input(file_);
  std::string line;
  for (int i = 0; i < kMaxLines && std::getline(input, line); ++i) {
    if (story::find_node(line) != nullptr && !game::contains(ids_, line)) ids_.push_back(line);
  }
}

void Visited::update(const game::State& state) {
  const std::size_t before = ids_.size();
  const story::Node* current = story::current_node(state);
  for (const story::Node& node : story::nodes()) {
    const std::string id(node.id);
    if ((&node == current || node.done(state)) && !game::contains(ids_, id)) ids_.push_back(id);
  }
  if (ids_.size() == before) return;
  std::ofstream output(file_, std::ios::trunc);
  for (const std::string& id : ids_) output << id << '\n';
}

}  // namespace pukey::app
