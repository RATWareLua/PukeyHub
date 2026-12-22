#include "ui/navigator_tab.hh"

#include <algorithm>
#include <format>

#include "story/describe.hh"
#include "ui/art.hh"
#include "ui/widgets.hh"

namespace pukey::ui {
namespace {

// The picture of a point: an ending is shown only after the player has seen or revealed it.
void draw_picture(const Context& ui, ImDrawList& draw, const story::Node& node, ImVec2 from, ImVec2 to) {
  const bool open = ui.is_open(node);
  const std::string asset = node.ending != 0 && open ? art::ending(node.ending) : std::string(art::kCardBack);
  if (!ui.skin.cover(draw, asset, from, to)) draw.AddRectFilled(from, to, IM_COL32(40, 22, 34, 255));
}

std::string progress_line(const Context& ui, const story::Node& node) {
  if (!ui.view.state.loaded) return std::string(ui.tr(kind_name(node.kind)));
  const story::Plan plan = story::make_plan(node, ui.view.state);
  if (plan.steps.empty()) return std::string(ui.tr("navigator.passed"));
  if (plan.obstacle) return std::string(ui.tr("navigator.closed"));
  return ui.tr("navigator.steps_left", plan.steps.size());
}

}  // namespace

bool NavigatorTab::draw_target(const Context& ui, const story::Node& node, bool selected) const {
  constexpr float kHeight = 86;
  const Skin& skin = ui.skin;
  const std::string id(node.id);
  const ImVec2 from = ImGui::GetCursorScreenPos();
  const ImVec2 to{from.x + ImGui::GetContentRegionAvail().x, from.y + skin.px(kHeight)};
  const bool clicked = ImGui::InvisibleButton(id.c_str(), {to.x - from.x, to.y - from.y});
  const float hover = Skin::animate(ImGui::GetItemID(), ImGui::IsItemHovered() || selected ? 1.0F : 0.0F);
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  if (!skin.image(draw, art::kRow, from, to, IM_COL32(255, 255, 255, 170))) {
    draw.AddRectFilled(from, to, IM_COL32(16, 11, 16, 200), skin.px(5));
  }
  if (hover > 0.01F) skin.stroke(draw, art::kRowHover, from, to, 0, hover);
  float left = from.x + skin.px(14);
  if (node.ending != 0) {
    const ImVec2 picture_to{left + skin.px(116), to.y - skin.px(10)};
    draw_picture(ui, draw, node, {left, from.y + skin.px(10)}, picture_to);
    left = picture_to.x + skin.px(14);
  }
  const bool target = ui.preferences.target == node.id;
  const float room = to.x - left - skin.px(10);
  const std::string title = ui.is_open(node) ? std::string(ui.tr(node.title))
                            : node.ending != 0 ? std::format("{}. ????", node.ending)
                                               : "????";
  skin.label(draw, Face::kBody, skin.px(21), {left, from.y + skin.px(14)}, target ? skin.accent() : color::kText, title, room);
  const std::string note = target ? std::format("{}  ·  {}", ui.tr("navigator.target_set"), progress_line(ui, node))
                                  : progress_line(ui, node);
  skin.label(draw, Face::kBody, skin.px(16), {left, from.y + skin.px(50)},
             node.done(ui.view.state) ? color::kGood : color::kMuted, note, room);
  return clicked;
}

void NavigatorTab::draw_targets(const Context& ui) {
  const float gap = ImGui::GetStyle().ItemSpacing.x;
  const float half = (ImGui::GetContentRegionAvail().x - gap) / 2;
  if (ui.skin.choice(ui.tr("navigator.endings"), endings_, half)) endings_ = true;
  ImGui::SameLine();
  if (ui.skin.choice(ui.tr("navigator.events"), !endings_, half)) endings_ = false;
  if (ImGui::BeginChild("targets")) {
    std::vector<const story::Node*> shown;
    for (const story::Node& node : story::nodes()) {
      if ((node.ending != 0) == endings_) shown.push_back(&node);
    }
    if (endings_) std::ranges::sort(shown, {}, &story::Node::ending);
    for (const story::Node* node : shown) {
      if (draw_target(ui, *node, selected_ == node->id)) selected_ = node->id;
    }
  }
  ImGui::EndChild();
}

void NavigatorTab::draw_hero(const Context& ui, const story::Node& node) const {
  constexpr float kHeight = 190;
  constexpr float kPictureWidth = 330;
  const Skin& skin = ui.skin;
  const ImVec2 from = ImGui::GetCursorScreenPos();
  const ImVec2 to{from.x + skin.px(kPictureWidth), from.y + skin.px(kHeight)};
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const float border = skin.px(10);
  draw_picture(ui, draw, node, {from.x + border, from.y + border}, {to.x - border, to.y - border});
  skin.picture_frame(draw, from, to, skin.px(26));
  ImGui::Dummy({to.x - from.x, to.y - from.y});
  ImGui::SameLine();
  ImGui::BeginGroup();
  skin.title(ui.name(node), kind_tint(node.kind), 32);
  text(ui.tr(kind_name(node.kind)), color::kMuted);
  if (ui.is_open(node)) {
    wrapped(ui.tr(node.summary));
  } else {
    wrapped(ui.tr("navigator.unseen"), color::kMuted);
  }
  ImGui::EndGroup();
}

void NavigatorTab::draw_steps(const Context& ui, const story::Plan& plan) const {
  const Skin& skin = ui.skin;
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  int number = 1;
  for (const story::Step& step : plan.steps) {
    const bool now = number == 1;
    const bool open = ui.is_open(*step.node);
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float indent = skin.px(74);
    skin.number(draw, number, {at.x + skin.px(number < 10 ? 18.0F : 4.0F), at.y}, skin.px(46));
    ImGui::Indent(indent);
    if (now) text(ui.tr("navigator.now"), skin.accent());
    skin.title(ui.name(*step.node), now ? skin.accent() : color::kText, 25);
    if (open) {
      wrapped(ui.tr(step.node->how), now ? color::kText : color::kMuted);
      for (const story::Task& task : step.tasks) condition_line(ui, task);
    }
    ImGui::Unindent(indent);
    ImGui::Dummy({0, skin.px(10)});
    const float bottom = ImGui::GetCursorScreenPos().y;
    if (step.node != plan.target) {
      const float x = at.x + skin.px(30);
      draw.AddLine({x, at.y + skin.px(54)}, {x, bottom - skin.px(8)}, skin.accent(now ? 0.8F : 0.3F), skin.px(3));
    }
    ++number;
  }
}

void NavigatorTab::draw_plan(const Context& ui, const story::Node& node) const {
  const Skin& skin = ui.skin;
  draw_hero(ui, node);
  const float width = skin.px(280);
  if (ui.preferences.target == node.id) {
    if (skin.button(ui.tr("navigator.clear"), {width, 0})) ui.clear_target();
  } else if (skin.button(ui.tr("navigator.set"), {width, 0}, ButtonLook::kPrimary)) {
    ui.set_target(node);
  }
  ImGui::SameLine();
  travel_button(ui, node, width);
  if (!ui.view.state.loaded) {
    wrapped(ui.tr("navigator.start"), color::kWarn);
    return;
  }
  const story::Plan plan = story::make_plan(node, ui.view.state);
  if (plan.steps.empty()) {
    skin.title(ui.tr("navigator.done"), color::kGood, 26);
    return;
  }
  if (plan.obstacle) {
    wrapped(std::format("{} {}", story::describe(plan.obstacle, ui.tr), ui.tr("navigator.workaround")), color::kWarn);
  }
  skin.section(ui.tr("navigator.order"));
  draw_steps(ui, plan);
}

void NavigatorTab::draw(const Context& ui) {
  constexpr float kListWidth = 440;
  if (selected_.empty()) {
    const story::Node* target = story::find_node(ui.preferences.target);
    selected_ = target != nullptr ? target->id : std::string_view("ending1");
    if (target != nullptr) endings_ = target->ending != 0;
  }
  if (ImGui::BeginChild("list", {ui.skin.px(kListWidth), 0})) draw_targets(ui);
  ImGui::EndChild();
  ImGui::SameLine(0, ui.skin.px(26));
  if (ImGui::BeginChild("plan")) draw_plan(ui, *story::find_node(selected_));
  ImGui::EndChild();
}

}  // namespace pukey::ui
