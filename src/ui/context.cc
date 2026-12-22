#include "ui/context.hh"

#include <format>

#include "story/describe.hh"
#include "ui/widgets.hh"

namespace pukey::ui {

void Context::set_target(const story::Node& node) const {
  preferences.target = node.id;
  save_preferences();
}

void Context::clear_target() const {
  preferences.target.clear();
  save_preferences();
}

ImU32 kind_tint(story::NodeKind kind) {
  switch (kind) {
    case story::NodeKind::kLevel: return color::kBlue;
    case story::NodeKind::kEvent: return color::kMuted;
    case story::NodeKind::kFork: return color::kWarn;
    case story::NodeKind::kBadEnding: return color::kBad;
    case story::NodeKind::kGoodEnding: return color::kGood;
    case story::NodeKind::kTrueEnding: return color::kGold;
  }
  return color::kText;
}

i18n::Text kind_name(story::NodeKind kind) {
  switch (kind) {
    case story::NodeKind::kLevel: return "kind.level";
    case story::NodeKind::kEvent: return "kind.event";
    case story::NodeKind::kFork: return "kind.fork";
    case story::NodeKind::kBadEnding: return "kind.bad";
    case story::NodeKind::kGoodEnding: return "kind.good";
    case story::NodeKind::kTrueEnding: return "kind.true";
  }
  return {};
}

void condition_line(const Context& ui, const story::Task& task) {
  const Mark mark = task.state == story::TaskState::kDone      ? Mark::kDone
                    : task.state == story::TaskState::kMissing ? Mark::kMissing
                                                               : Mark::kManual;
  ui.skin.mark(mark, story::describe(task, ui.tr));
}

void travel_button(const Context& ui, const story::Node& node, float width) {
  const i18n::Translator& tr = ui.tr;
  if (node.checkpoint.kind == game::Checkpoint::Kind::kNone) {
    wrapped(tr("travel.none"), color::kMuted);
    return;
  }
  const std::string popup = std::format("travel##{}", node.id);
  ImGui::BeginDisabled(!ui.view.state.loaded || ui.view.busy);
  if (ui.skin.button(tr("travel.here"), {width, 0})) ImGui::OpenPopup(popup.c_str());
  ImGui::EndDisabled();
  if (!ui.skin.dialog(popup.c_str(), 692)) return;
  ui.skin.title(tr("travel.ask", tr(node.title)), ui.skin.accent(), 26);
  wrapped(tr("travel.about"), color::kMuted);
  if (ui.preferences.travel_slot) {
    wrapped(tr("travel.copy", tr("slot.before_travel")), color::kMuted);
  } else {
    wrapped(tr("travel.no_copy"), color::kWarn);
  }
  if (ui.skin.button(tr("travel.go"), {ui.skin.px(190), 0}, ButtonLook::kPrimary)) {
    ui.send({.kind = Command::Kind::kTravel, .argument = std::string(node.id)});
    ImGui::CloseCurrentPopup();
  }
  ImGui::SameLine();
  if (ui.skin.button(tr("common.cancel"), {ui.skin.px(150), 0})) ImGui::CloseCurrentPopup();
  ImGui::EndPopup();
}

}  // namespace pukey::ui
