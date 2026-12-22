#pragma once
#include "ui/context.hh"

namespace pukey::ui {

class NavigatorTab {
 public:
  void draw(const Context& ui);

 private:
  void draw_targets(const Context& ui);
  bool draw_target(const Context& ui, const story::Node& node, bool selected) const;
  void draw_plan(const Context& ui, const story::Node& node) const;
  void draw_hero(const Context& ui, const story::Node& node) const;
  void draw_steps(const Context& ui, const story::Plan& plan) const;

  std::string_view selected_;
  bool endings_ = true;  // endings or events in the list on the left
};

}  // namespace pukey::ui
