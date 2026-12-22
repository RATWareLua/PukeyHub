#include "ui/widgets.hh"

namespace pukey::ui {

std::string describe_place(const game::State& state, const i18n::Translator& tr) {
  switch (state.place) {
    case game::Place::kBattle: return tr("place.battle", state.battle.turn);
    case game::Place::kSearchAfterWin: return tr("place.bar", state.searches_left);
    case game::Place::kSearchAfterLoss: return tr("place.restroom", state.searches_left);
    case game::Place::kUnknown: break;
  }
  return std::string(tr("place.other"));
}

void text(std::string_view line, ImU32 tint) {
  ImGui::PushStyleColor(ImGuiCol_Text, tint);
  ImGui::TextUnformatted(line.data(), line.data() + line.size());
  ImGui::PopStyleColor();
}

void wrapped(std::string_view line, ImU32 tint) {
  ImGui::PushTextWrapPos(0);
  text(line, tint);
  ImGui::PopTextWrapPos();
}

void tooltip(std::string_view line) {
  constexpr float kWidthInLines = 20;
  if (!ImGui::IsItemHovered() || !ImGui::BeginTooltip()) return;
  ImGui::PushTextWrapPos(kWidthInLines * ImGui::GetTextLineHeight());
  text(line);
  ImGui::PopTextWrapPos();
  ImGui::EndTooltip();
}

}  // namespace pukey::ui
