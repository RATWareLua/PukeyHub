#pragma once
#include <imgui.h>

#include <string_view>

#include "story/graph.hh"
#include "ui/context.hh"

namespace pukey::ui {

class StoryTab {
 public:
  void draw(const Context& ui);

 private:
  struct Canvas {
    ImVec2 origin;
    ImDrawList* draw;
  };

  [[nodiscard]] ImVec2 on_screen(ImVec2 point, const Canvas& canvas) const;
  void draw_toolbar(const Context& ui);
  void draw_graph(const Context& ui);
  void draw_edges(const Canvas& canvas, const Context& ui) const;
  void draw_edge_labels(const Canvas& canvas, const Context& ui) const;
  void draw_node(const Canvas& canvas, const story::Node& node, const Context& ui);
  void draw_details(const Context& ui);
  static void draw_target_button(const story::Node& node, const Context& ui);
  void draw_now(const Context& ui);
  void draw_next_step(const story::Edge& edge, const Context& ui);
  void draw_prospects(const Context& ui);
  void handle_navigation(const ImVec2& origin);
  void focus(const story::Node& node);
  void drag_with_item();

  std::string_view selected_;
  ImVec2 pan_{30, 30};
  ImVec2 view_size_{};
  float zoom_ = 0.8F;
  bool focused_once_ = false;
};

}  // namespace pukey::ui
