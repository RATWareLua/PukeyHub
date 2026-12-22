#include "ui/story_tab.hh"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <format>
#include <string>

#include "ui/map_layout.hh"
#include "ui/widgets.hh"

namespace pukey::ui {
namespace {

using map_layout::kCaptionPadding;
using map_layout::kNode;
using story::Node;

constexpr float kMinZoom = 0.35F;
constexpr float kMaxZoom = 1.6F;
constexpr float kDetailsWidth = 440;

ImU32 faded(ImU32 tint, unsigned alpha) { return (tint & ~IM_COL32_A_MASK) | (alpha << IM_COL32_A_SHIFT); }

// A pulsing frame and a label above the node: visible even at the smallest scale.
void draw_here_marker(ImDrawList* draw, std::string_view label, ImVec2 at, ImVec2 corner, float zoom) {
  constexpr float kPulseSpeed = 4;
  const float pulse = 0.5F + 0.5F * std::sin(static_cast<float>(ImGui::GetTime()) * kPulseSpeed);
  const float gap = (5 + 4 * pulse) * zoom;
  draw->AddRect({at.x - gap, at.y - gap}, {corner.x + gap, corner.y + gap}, color::kGood, 9 * zoom + gap, 3.0F);

  const float size = std::max(13.0F, 17 * zoom);  // the sign fits between two rows of the map
  const char* last = label.data() + label.size();
  const ImVec2 box = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0, label.data(), last);
  const float center = (at.x + corner.x) / 2;
  const float bottom = at.y - 13 * zoom;
  const ImVec2 from{center - box.x / 2 - 9, bottom - box.y - 4};
  draw->AddRectFilled(from, {center + box.x / 2 + 9, bottom}, color::kGood, 6);
  draw->AddTriangleFilled({center - 7, bottom}, {center + 7, bottom}, {center, bottom + 8}, color::kGood);
  draw->AddText(ImGui::GetFont(), size, {from.x + 9, from.y + 2}, IM_COL32(16, 30, 20, 255), label.data(), last);
}

// A flag on the node the navigator leads to.
void draw_target_flag(const Skin& skin, ImDrawList* draw, ImVec2 corner, float zoom) {
  const float height = std::max(20.0F, 34 * zoom);
  const ImVec2 foot{corner.x - 16 * zoom, corner.y + 4 * zoom};
  const ImVec2 top{foot.x, foot.y - height};
  draw->AddLine(foot, top, color::kText, std::max(1.5F, 2.5F * zoom));
  draw->AddTriangleFilled(top, {top.x + height * 0.75F, top.y + height * 0.24F}, {top.x, top.y + height * 0.48F},
                          skin.accent());
}

// Centered text on a plate; the edge of the plate has the color of the node the arrow leads to.
void draw_caption(ImDrawList* draw, ImVec2 center, std::string_view caption, float size, ImU32 tint) {
  ImFont& font = *ImGui::GetFont();
  const map_layout::Rows rows = map_layout::rows_of(font, caption, size);
  const auto width_of = [&](std::string_view row) {
    return font.CalcTextSizeA(size, FLT_MAX, 0, row.data(), row.data() + row.size()).x;
  };
  float widest = 0;
  for (std::size_t i = 0; i < rows.count; ++i) widest = std::max(widest, width_of(rows.text[i]));
  const ImVec2 half{widest / 2 + kCaptionPadding.x, static_cast<float>(rows.count) * size / 2 + kCaptionPadding.y};
  const ImVec2 from{center.x - half.x, center.y - half.y};
  const ImVec2 to{center.x + half.x, center.y + half.y};
  draw->AddRectFilled(from, to, IM_COL32(12, 8, 12, 245), 3);
  draw->AddRect(from, to, faded(tint, 170), 3);
  for (std::size_t i = 0; i < rows.count; ++i) {
    const std::string_view row = rows.text[i];
    draw->AddText(&font, size, {center.x - width_of(row) / 2, from.y + kCaptionPadding.y + static_cast<float>(i) * size},
                  color::kText, row.data(), row.data() + row.size());
  }
}

}  // namespace

ImVec2 StoryTab::on_screen(ImVec2 point, const Canvas& canvas) const {
  return {canvas.origin.x + pan_.x + point.x * zoom_, canvas.origin.y + pan_.y + point.y * zoom_};
}

void StoryTab::focus(const Node& node) {
  const ImVec2 corner = map_layout::corner_of(node);
  pan_ = {view_size_.x * 0.35F - corner.x * zoom_, view_size_.y * 0.45F - corner.y * zoom_};
}

// The graph can be dragged both by an empty spot and by the node under the cursor.
void StoryTab::drag_with_item() {
  if (!ImGui::IsItemActive() || !ImGui::IsMouseDragging(ImGuiMouseButton_Left)) return;
  pan_.x += ImGui::GetIO().MouseDelta.x;
  pan_.y += ImGui::GetIO().MouseDelta.y;
}

void StoryTab::handle_navigation(const ImVec2& origin) {
  const ImGuiIO& io = ImGui::GetIO();
  drag_with_item();
  if (!ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenOverlappedByItem) || io.MouseWheel == 0) return;
  const float before = zoom_;
  zoom_ = std::clamp(zoom_ * std::pow(1.12F, io.MouseWheel), kMinZoom, kMaxZoom);
  const float ratio = zoom_ / before;
  const ImVec2 mouse{io.MousePos.x - origin.x, io.MousePos.y - origin.y};
  pan_ = {mouse.x - (mouse.x - pan_.x) * ratio, mouse.y - (mouse.y - pan_.y) * ratio};
}

void StoryTab::draw_edges(const Canvas& canvas, const Context& ui) const {
  const View& view = ui.view;
  for (const story::Edge& edge : story::edges()) {
    const Node& from = *story::find_node(edge.from);
    const Node& to = *story::find_node(edge.to);
    const map_layout::Curve curve = map_layout::curve_of(edge);
    const ImVec2 end = on_screen(curve.end, canvas);
    const bool passed = from.done(view.state) && to.done(view.state);
    const bool highlighted = selected_ == edge.from || selected_ == edge.to;
    const bool on_route = ui.plan.runs_along(edge, view.state);
    const ImU32 tint = highlighted ? color::kText
                       : on_route  ? ui.skin.accent()
                       : passed    ? color::kGood
                                   : faded(color::kMuted, 90);
    canvas.draw->AddBezierCubic(on_screen(curve.start, canvas), on_screen(curve.start_pull, canvas),
                                on_screen(curve.end_pull, canvas), end, tint,
                                on_route ? 5.0F : highlighted ? 3.0F : 2.0F);
    const float arrow = 7 * zoom_;
    canvas.draw->AddTriangleFilled(end, {end.x - arrow, end.y - arrow * 0.7F}, {end.x - arrow, end.y + arrow * 0.7F},
                                   tint);
  }
}

// Every caption lies on its own arrow (map_layout::caption_of). When the map is too small to read them they
// are hidden: the panel on the right lists the same conditions.
void StoryTab::draw_edge_labels(const Canvas& canvas, const Context& ui) const {
  constexpr float kSmallestText = 11;
  const float size = map_layout::kCaptionText * zoom_;
  if (size < kSmallestText) return;
  const Node* here = story::current_node(ui.view.state);
  const std::string_view shown = selected_.empty() && here != nullptr ? here->id : selected_;
  for (const story::Edge& edge : story::edges()) {
    const Node& to = *story::find_node(edge.to);
    if ((shown != edge.from && shown != edge.to) || !ui.is_open(to)) continue;
    draw_caption(canvas.draw, on_screen(map_layout::caption_of(edge), canvas), ui.tr(edge.label), size,
                 kind_tint(to.kind));
  }
}

void StoryTab::draw_node(const Canvas& canvas, const Node& node, const Context& ui) {
  const View& view = ui.view;
  const ImVec2 at = on_screen(map_layout::corner_of(node), canvas);
  const ImVec2 size{kNode.x * zoom_, kNode.y * zoom_};
  const ImVec2 corner{at.x + size.x, at.y + size.y};
  const float rounding = 5 * zoom_;
  const bool open = ui.is_open(node);
  const bool done = node.done(view.state);
  const bool current = story::current_node(view.state) == &node;
  const ImU32 tint = open ? kind_tint(node.kind) : color::kMuted;

  const std::string id(node.id);
  ImGui::SetCursorScreenPos(at);
  const bool released = ImGui::InvisibleButton(id.c_str(), size);
  const float threshold = ImGui::GetIO().MouseDragThreshold;
  const bool was_dragged = ImGui::GetIO().MouseDragMaxDistanceSqr[ImGuiMouseButton_Left] >= threshold * threshold;
  if (released && !was_dragged) selected_ = node.id;
  drag_with_item();
  const bool hovered = ImGui::IsItemHovered();

  canvas.draw->AddRectFilled(at, corner, done ? IM_COL32(14, 40, 30, 245) : IM_COL32(20, 13, 20, 245), rounding);
  canvas.draw->AddRectFilled(at, {at.x + 6 * zoom_, corner.y}, tint, rounding, ImDrawFlags_RoundCornersLeft);
  const bool selected = selected_ == node.id;
  // ImGui 1.93.1 fills the whole frame when it is nearly as thick as its rounding.
  const bool on_route = ui.plan.leads_through(node);
  const float outline = std::min(selected || on_route ? 3.0F : 1.5F, std::max(rounding - 1, 0.5F));
  canvas.draw->AddRect(at, corner,
                       selected || hovered ? color::kText
                       : on_route          ? ui.skin.accent()
                                           : faded(tint, open ? 200 : 90),
                       rounding, outline);
  if (ui.preferences.target == node.id) draw_target_flag(ui.skin, canvas.draw, {corner.x, at.y}, zoom_);
  if (current) {
    draw_here_marker(canvas.draw, ui.tr("map.here"), at, corner, zoom_);
  }

  ImFont* font = ImGui::GetFont();
  const float title_size = 20 * zoom_;
  const std::string_view title = open ? ui.tr(node.title) : std::string_view("????");
  const ImVec4 clip(at.x, at.y, corner.x, corner.y);
  canvas.draw->AddText(font, title_size, {at.x + 14 * zoom_, at.y + 6 * zoom_}, open ? color::kText : color::kMuted,
                       title.data(), title.data() + title.size(), size.x - 22 * zoom_, &clip);
  const bool available = open && view.state.loaded && story::is_ready(node, view.state);
  const std::string_view note = ui.tr(current     ? i18n::Text("map.here_note")
                                      : done      ? i18n::Text("map.passed")
                                      : available ? i18n::Text("map.available")
                                                  : kind_name(node.kind));
  canvas.draw->AddText(font, 16 * zoom_, {at.x + 14 * zoom_, corner.y - 24 * zoom_},
                       current || done ? color::kGood : color::kMuted, note.data(), note.data() + note.size(), 0, &clip);
}

void StoryTab::draw_graph(const Context& ui) {
  const View& view = ui.view;
  view_size_ = ImGui::GetContentRegionAvail();
  const Canvas canvas{ImGui::GetCursorScreenPos(), ImGui::GetWindowDrawList()};
  if (!focused_once_ && view.state.loaded) {
    if (const Node* node = story::current_node(view.state); node != nullptr) focus(*node);
    focused_once_ = true;
  }
  ImGui::SetNextItemAllowOverlap();
  ImGui::InvisibleButton("canvas", view_size_);
  handle_navigation(canvas.origin);
  draw_edges(canvas, ui);
  draw_edge_labels(canvas, ui);
  for (const Node& node : story::nodes()) draw_node(canvas, node, ui);
  const ImVec2 corner{canvas.origin.x + view_size_.x, canvas.origin.y + view_size_.y};
  ui.skin.picture_frame(*canvas.draw, canvas.origin, corner, ui.skin.px(34));
}

void StoryTab::draw_toolbar(const Context& ui) {
  bool& all = ui.preferences.reveal_all;
  if (ui.skin.choice(ui.tr(all ? i18n::Text("map.hide_spoilers") : i18n::Text("settings.reveal")), false, ui.skin.px(220))) {
    all = !all;
    ui.save_preferences();
  }
  ImGui::SameLine();
  if (ui.skin.choice(ui.tr("map.to_here"), false, ui.skin.px(220))) {
    if (const Node* node = story::current_node(ui.view.state); node != nullptr) {
      selected_ = {};
      focus(*node);
    }
  }
  ImGui::SameLine();
  ImGui::SetCursorPosY(ImGui::GetCursorPosY() + ui.skin.px(9));
  text(ui.tr("map.help"), color::kMuted);
}

void StoryTab::draw_prospects(const Context& ui) {
  if (!ui.view.state.loaded) return;
  ui.skin.section(ui.tr("map.nearest"));
  for (const story::Prospect& prospect : story::prospects(ui.view.state)) {
    const Node& node = *prospect.ending;
    const std::string label = ui.tr("map.prospect", ui.name(node), prospect.steps_left);
    if (ui.skin.link(std::format("{}###p{}", label, node.ending), kind_tint(node.kind))) {
      selected_ = node.id;
      focus(node);
    }
  }
}

void StoryTab::draw_next_step(const story::Edge& edge, const Context& ui) {
  const Node& to = *story::find_node(edge.to);
  const bool open = ui.is_open(to);
  if (ui.skin.link(std::format("{}###next{}", ui.name(to), edge.to), kind_tint(to.kind))) selected_ = to.id;
  const float indent = ui.skin.px(20);
  ImGui::Indent(indent);
  if (!open) {
    text(ui.tr("map.click_to_reveal"), color::kMuted);
  } else {
    if (to.done(ui.view.state)) text(ui.tr("map.already"), color::kGood);
    for (const story::Task& task : story::tasks_of(to, ui.view.state)) condition_line(ui, task);
  }
  ImGui::Unindent(indent);
}

void StoryTab::draw_now(const Context& ui) {
  const Node* here = story::current_node(ui.view.state);
  if (here == nullptr) {
    wrapped(ui.tr("map.start"), color::kMuted);
    return;
  }
  ui.skin.title(ui.tr(here->title), color::kGood, 28);
  text(describe_place(ui.view.state, ui.tr), color::kMuted);
  wrapped(ui.tr(here->summary));
  ui.skin.section(ui.tr("map.next"));
  for (const story::Edge& edge : story::edges()) {
    if (edge.from == here->id) draw_next_step(edge, ui);
  }
}

void StoryTab::draw_target_button(const Node& node, const Context& ui) {
  if (ui.preferences.target == node.id) {
    if (ui.skin.button(ui.tr("navigator.clear"), {-1, 0})) ui.clear_target();
  } else if (ui.skin.button(ui.tr("navigator.set"), {-1, 0}, ButtonLook::kPrimary)) {
    ui.set_target(node);
  }
}

void StoryTab::draw_details(const Context& ui) {
  const Node* node = story::find_node(selected_);
  if (node == nullptr) {
    draw_now(ui);
    draw_prospects(ui);
    return;
  }
  if (ui.skin.choice(ui.tr("map.where"), false, -1)) selected_ = {};
  if (!ui.is_open(*node)) {
    ui.skin.title("????", color::kMuted, 28);
    wrapped(ui.tr("map.unseen"));
    if (ui.skin.button(ui.tr("map.reveal"), {-1, 0}, ButtonLook::kPrimary)) ui.spoilers.reveal(*node);
    draw_prospects(ui);
    return;
  }
  ui.skin.title(ui.tr(node->title), kind_tint(node->kind), 28);
  text(ui.tr(kind_name(node->kind)), color::kMuted);
  wrapped(ui.tr(node->summary));
  draw_target_button(*node, ui);
  travel_button(ui, *node, -1);
  ui.skin.section(ui.tr("map.todo"));
  wrapped(ui.tr(node->how));
  for (const story::Task& task : story::tasks_of(*node, ui.view.state)) condition_line(ui, task);
  ui.skin.section(ui.tr("map.leads"));
  bool any = false;
  for (const story::Edge& edge : story::edges()) {
    if (edge.from != node->id) continue;
    any = true;
    const Node& to = *story::find_node(edge.to);
    wrapped(std::format("{} — {}", ui.is_open(to) ? ui.tr(edge.label) : "????", ui.name(to)), kind_tint(to.kind));
  }
  if (!any) text(ui.tr("map.end"), color::kMuted);
  draw_prospects(ui);
}

void StoryTab::draw(const Context& ui) {
  draw_toolbar(ui);
  const float details = ui.skin.px(kDetailsWidth);
  const float graph_width = std::max(200.0F, ImGui::GetContentRegionAvail().x - details - ui.skin.px(20));
  if (ImGui::BeginChild("graph", {graph_width, 0}, ImGuiChildFlags_None,
                        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
    draw_graph(ui);
  }
  ImGui::EndChild();
  ImGui::SameLine(0, ui.skin.px(20));
  if (ImGui::BeginChild("details")) draw_details(ui);
  ImGui::EndChild();
}

}  // namespace pukey::ui
