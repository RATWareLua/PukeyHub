#include <format>

#include "ui/context.hh"
#include "ui/widgets.hh"

namespace pukey::ui {
namespace {

void draw_battle_cheats(const Context& ui) {
  const Skin& skin = ui.skin;
  const i18n::Translator& tr = ui.tr;
  game::CheatSettings& cheats = ui.preferences.cheats;
  bool changed = false;
  skin.section(tr("cheats.bar"));
  changed |= skin.toggle(tr("cheats.sober"), tr("cheats.sober_about"), cheats.sober);
  changed |= skin.toggle(tr("cheats.auto_win"), tr("cheats.auto_win_about"), cheats.auto_win);
  changed |= skin.toggle(tr("cheats.glasses"), tr("cheats.glasses_about"), cheats.open_glasses);
  changed |= skin.toggle(tr("cheats.calm"), tr("cheats.calm_about"), cheats.calm_fam);
  changed |= skin.toggle(tr("cheats.seals"), tr("cheats.seals_about"), cheats.no_seals);
  if (changed) ui.save_preferences();
}

void draw_run_cheats(const Context& ui) {
  const Skin& skin = ui.skin;
  const i18n::Translator& tr = ui.tr;
  game::CheatSettings& cheats = ui.preferences.cheats;
  bool changed = false;
  skin.section(tr("cheats.run"));
  changed |= skin.toggle(tr("cheats.coins"), tr("cheats.coins_about"), cheats.endless_coins);
  changed |= skin.toggle(tr("cheats.lives"), tr("cheats.lives_about"), cheats.endless_lives);
  changed |= skin.toggle(tr("cheats.searches"), tr("cheats.searches_about"), cheats.endless_searches);
  changed |= skin.slider(tr("cheats.speed"), tr("cheats.speed_about"), cheats.speed, game::kMinSpeed, game::kMaxSpeed, 0.5F,
                         std::format("×{:.1f}", cheats.speed));
  if (changed) ui.save_preferences();
}

void draw_actions(const Context& ui) {
  const Skin& skin = ui.skin;
  const auto act = [&](i18n::Text label, game::CheatAction action, bool allowed, float width, ButtonLook look) {
    ImGui::BeginDisabled(!allowed);
    if (skin.button(ui.tr(label), {width, skin.px(54)}, look)) {
      ui.send({.kind = Command::Kind::kCheatAction, .action = action});
    }
    ImGui::EndDisabled();
  };
  using enum game::CheatAction;
  const bool fighting = ui.view.state.battle.active;
  const float gap = ImGui::GetStyle().ItemSpacing.x;
  skin.section(ui.tr("cheats.now"));
  const float third = (ImGui::GetContentRegionAvail().x - 2 * gap) / 3;
  act("cheats.win", kWinRound, fighting, third, ButtonLook::kPrimary);
  ImGui::SameLine();
  act("cheats.overkill", kWinOverkill, fighting, third, ButtonLook::kPlain);
  ImGui::SameLine();
  act("cheats.lose", kLoseRound, fighting, third, ButtonLook::kPlain);
  const float half = (ImGui::GetContentRegionAvail().x - gap) / 2;
  act("cheats.add_coins", kAddCoins, true, half, ButtonLook::kPlain);
  ImGui::SameLine();
  act("cheats.refill", kRefillLives, true, half, ButtonLook::kPlain);
}

}  // namespace

void draw_cheats(const Context& ui) {
  wrapped(ui.tr("cheats.warning"), color::kMuted);
  if (ImGui::BeginTable("cheats", 2, ImGuiTableFlags_SizingStretchSame)) {
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    draw_battle_cheats(ui);
    ImGui::TableNextColumn();
    draw_run_cheats(ui);
    draw_actions(ui);
    ImGui::EndTable();
  }
}

}  // namespace pukey::ui
