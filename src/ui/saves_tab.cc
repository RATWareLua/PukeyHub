#include <imgui.h>

#include "ui/context.hh"
#include "ui/widgets.hh"

namespace pukey::ui {
namespace {

constexpr float kRestoreWidth = 180;
constexpr float kDeleteWidth = 130;

void slot_actions(const Context& ui, const saves::Slot& slot) {
  ImGui::BeginDisabled(ui.view.busy);
  if (ui.skin.button(ui.tr("saves.restore"), {ui.skin.px(kRestoreWidth), 0}, ButtonLook::kPrimary)) {
    ui.send({.kind = Command::Kind::kRestoreSlot, .argument = slot.name});
  }
  ImGui::SameLine();
  if (ui.skin.button(ui.tr("saves.delete"), {ui.skin.px(kDeleteWidth), 0})) ImGui::OpenPopup("delete");
  ImGui::EndDisabled();
  if (!ui.skin.dialog("delete", 520)) return;
  ui.skin.title(ui.tr("saves.ask"), ui.skin.accent(), 26);
  wrapped(ui.tr("saves.ask_about", slot.name), color::kMuted);
  if (ui.skin.button(ui.tr("saves.delete"), {ui.skin.px(150), 0}, ButtonLook::kPrimary)) {
    ui.send({.kind = Command::Kind::kDeleteSlot, .argument = slot.name});
    ImGui::CloseCurrentPopup();
  }
  ImGui::SameLine();
  if (ui.skin.button(ui.tr("common.cancel"), {ui.skin.px(150), 0})) ImGui::CloseCurrentPopup();
  ImGui::EndPopup();
}

void slot_card(const Context& ui, const saves::Slot& slot) {
  constexpr float kHeight = 82;
  constexpr float kActionsWidth = kRestoreWidth + kDeleteWidth + 34;
  const Skin& skin = ui.skin;
  const ImVec2 at = ImGui::GetCursorScreenPos();
  const ImVec2 to{at.x + ImGui::GetContentRegionAvail().x, at.y + skin.px(kHeight)};
  ImGui::Dummy({to.x - at.x, to.y - at.y});
  const ImVec2 next = ImGui::GetCursorScreenPos();
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  skin.card(draw, at, to);
  skin.label(draw, Face::kBody, skin.px(24), {at.x + skin.px(26), at.y + skin.px(12)}, color::kText, slot.name);
  skin.label(draw, Face::kBody, skin.px(18), {at.x + skin.px(26), at.y + skin.px(45)}, color::kMuted, slot.saved_at);
  ImGui::SetCursorScreenPos({to.x - skin.px(kActionsWidth), at.y + skin.px((kHeight - 48) / 2)});
  slot_actions(ui, slot);
  ImGui::SetCursorScreenPos(next);
}

}  // namespace

void draw_saves(const Context& ui, std::string& name) {
  const Skin& skin = ui.skin;
  skin.section(ui.tr("saves.new"));
  wrapped(ui.tr("saves.about", ui.tr("slot.before_rollback")), color::kMuted);
  skin.input("##name", ui.tr.c_str("saves.name"), name, skin.px(460));
  ImGui::SameLine();
  ImGui::BeginDisabled(name.empty() || ui.view.busy);
  if (skin.button(ui.tr("saves.save"), {skin.px(170), 0}, ButtonLook::kPrimary)) {
    ui.send({.kind = Command::Kind::kSaveSlot, .argument = name});
    name.clear();
  }
  ImGui::EndDisabled();
  skin.section(ui.tr("saves.slots", ui.view.slots.size()));
  for (const saves::Slot& slot : ui.view.slots) {
    ImGui::PushID(slot.name.c_str());
    slot_card(ui, slot);
    ImGui::PopID();
  }
  ImGui::Dummy({0, 0});  // after placing things by hand the window needs an ordinary item
}

}  // namespace pukey::ui
