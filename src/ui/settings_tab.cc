#include <format>

#include "ui/context.hh"
#include "ui/widgets.hh"

namespace pukey::ui {
namespace {

// Every language is called by its own name, so it can be found from any other.
bool language_choice(const Context& ui) {
  const float gap = ImGui::GetStyle().ItemSpacing.x;
  const float width = (ImGui::GetContentRegionAvail().x - gap * (i18n::kLanguages - 1)) / i18n::kLanguages;
  i18n::Language& chosen = ui.preferences.language;
  bool changed = false;
  for (const i18n::LanguageInfo& info : i18n::kLanguageList) {
    if (&info != std::begin(i18n::kLanguageList)) ImGui::SameLine();
    if (!ui.skin.choice(i18n::Translator(info.language)("language.name"), chosen == info.language, width)) continue;
    chosen = info.language;
    changed = true;
  }
  return changed;
}

}  // namespace

void draw_settings(const Context& ui, bool& choosing_key, const std::function<void()>& unload) {
  const Skin& skin = ui.skin;
  const i18n::Translator& tr = ui.tr;
  Preferences& own = ui.preferences;
  if (!ImGui::BeginTable("settings", 2, ImGuiTableFlags_SizingStretchSame)) return;
  bool changed = false;
  ImGui::TableNextRow();
  ImGui::TableNextColumn();
  skin.section(tr("settings.look"));
  changed |= skin.toggle(tr("settings.mood"), tr("settings.mood_about"), own.mood);
  changed |= skin.toggle(tr("settings.drunk"), tr("settings.drunk_about"), own.drunk);
  changed |= skin.toggle(tr("settings.motion"), tr("settings.motion_about"), own.motion);
  changed |= skin.toggle(tr("settings.details"), tr("settings.details_about"), own.details);
  changed |= skin.toggle(tr("settings.freeze"), tr("settings.freeze_about", ImGui::GetIO().Framerate), own.freeze);
  // The size changes when the slider is released: otherwise it would run away from the cursor.
  static_assert(kMinScale < kMaxScale);
  float& scale = *ImGui::GetStateStorage()->GetFloatRef(ImGui::GetID("scale"), own.scale);
  if (skin.slider(tr("settings.scale"), tr("settings.scale_about"), scale, kMinScale, kMaxScale, 0.05F,
                  std::format("{:.0f}%", scale * 100))) {
    own.scale = scale;
    changed = true;
  }
  skin.section(tr("page.saves"));
  changed |= skin.toggle(tr("settings.travel_slot"), tr("settings.travel_slot_about"), own.travel_slot);
  ImGui::TableNextColumn();
  skin.section(tr("settings.language"));
  changed |= language_choice(ui);
  skin.section(tr("settings.screen"));
  changed |= skin.toggle(tr("settings.goal"), tr("settings.goal_about"), own.goal_hud);
  changed |= skin.toggle(tr("settings.hint"), tr("settings.hint_about"), own.battle_hud);
  skin.section(tr("settings.story"));
  changed |= skin.toggle(tr("settings.reveal"), tr("settings.reveal_about"), own.reveal_all);
  skin.section(tr("settings.hub"));
  const std::string_view key = menu_key_name(own.menu_key);
  if (skin.option(tr("settings.key"), choosing_key ? tr("settings.key_press") : tr("settings.key_about"),
                  choosing_key ? "…" : key, choosing_key)) {
    choosing_key = !choosing_key;
  }
  wrapped(tr("settings.hub_about"), color::kMuted);
  if (skin.button(tr("settings.unload"), {skin.px(260), 0})) unload();
  ImGui::EndTable();
  if (changed) ui.save_preferences();
}

}  // namespace pukey::ui
