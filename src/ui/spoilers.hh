#pragma once
#include <set>
#include <string>
#include <string_view>

#include "story/graph.hh"
#include "ui/view.hh"

namespace pukey::ui {

// What the player has seen or asked to reveal. Everything else is called "????".
class Spoilers {
 public:
  void reveal(const story::Node& node) { revealed_.insert(node.id); }
  [[nodiscard]] bool is_open(const story::Node& node, const View& view, bool reveal_all) const {
    return reveal_all || revealed_.contains(node.id) || node.done(view.state) ||
           game::contains(view.visited, std::string(node.id));
  }

 private:
  std::set<std::string_view> revealed_;
};

}  // namespace pukey::ui
