#include <format>

#include "story/describe.hh"
#include "ui/art.hh"
#include "ui/context.hh"
#include "ui/widgets.hh"

namespace pukey::ui {
namespace {

constexpr ImVec4 kPlayerDrink{1, 0.12F, 0.42F, 1};
constexpr ImVec4 kFamDrink{0.62F, 0.25F, 1, 1};

ImU32 outcome_tint(story::Outcome outcome) {
  switch (outcome) {
    case story::Outcome::kWin: return color::kGold;
    case story::Outcome::kSafe: return color::kGood;
    case story::Outcome::kRisky: return color::kWarn;
    case story::Outcome::kBust: return color::kBad;
  }
  return color::kText;
}

i18n::Text outcome_name(story::Outcome outcome) {
  switch (outcome) {
    case story::Outcome::kWin: return "outcome.win";
    case story::Outcome::kSafe: return "outcome.safe";
    case story::Outcome::kRisky: return "outcome.risky";
    case story::Outcome::kBust: return "outcome.bust";
  }
  return {};
}

// The bottle takes only the middle of the lower part of its picture.
void bottle(const Skin& skin, ImDrawList& draw, int drink_id, ImVec2 from, float height) {
  constexpr ImVec2 kCutFrom{0.32F, 0.02F};
  constexpr ImVec2 kCutTo{0.68F, 1};
  const float width = height * (kCutTo.x - kCutFrom.x) / (kCutTo.y - kCutFrom.y);
  skin.image(draw, art::bottle(drink_id), from, {from.x + width, from.y + height}, IM_COL32_WHITE, kCutFrom, kCutTo);
}

void glass_card(const Context& ui, const game::Battle& battle, const story::GlassAdvice& row, float width, bool best) {
  constexpr float kHeight = 262;
  const Skin& skin = ui.skin;
  const game::Glass& glass = battle.glasses[static_cast<std::size_t>(row.index)];
  const ImVec2 from = ImGui::GetCursorScreenPos();
  const ImVec2 to{from.x + width, from.y + skin.px(kHeight)};
  ImGui::Dummy({width, skin.px(kHeight)});
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const ImU32 tint = outcome_tint(row.outcome);
  skin.card(draw, from, to);
  if (best) draw.AddRect(from, to, tint, skin.px(8), skin.px(2.5F));
  bottle(skin, draw, glass.drink_id, {from.x + skin.px(12), from.y + skin.px(46)}, skin.px(200));
  const float left = from.x + skin.px(96);
  const float room = to.x - left - skin.px(8);
  skin.label(draw, Face::kBody, skin.px(17), {from.x + skin.px(18), from.y + skin.px(14)}, color::kMuted,
             ui.tr("battle.place", row.place));
  skin.label(draw, Face::kBody, skin.px(23), {left, from.y + skin.px(44)}, color::kText, glass.drink, room);
  skin.label(draw, Face::kHeading, skin.px(46), {left, from.y + skin.px(98)}, tint, std::format("{:+}", glass.player_gain));
  skin.label(draw, Face::kBody, skin.px(18), {left, from.y + skin.px(160)}, color::kMuted,
             ui.tr("battle.after", row.player_after, battle.player.alcohol_max), room);
  skin.label(draw, Face::kBody, skin.px(18), {left, from.y + skin.px(184)}, color::kMuted,
             ui.tr("battle.femme_gain", row.fam_expected), room);
  skin.label(draw, Face::kBody, skin.px(21), {left, from.y + skin.px(214)}, tint, ui.tr(outcome_name(row.outcome)),
             room);
}

void draw_glasses(const Context& ui, const game::Battle& battle, const story::Advice& advice) {
  constexpr int kInRow = 5;
  const float gap = ImGui::GetStyle().ItemSpacing.x;
  const float width = (ImGui::GetContentRegionAvail().x - gap * (kInRow - 1)) / kInRow;
  int place = 0;
  for (const story::GlassAdvice& row : advice.glasses) {
    if (place % kInRow != 0) ImGui::SameLine();
    glass_card(ui, battle, row, width, place == 0);
    ++place;
  }
}

}  // namespace

void draw_battle(const Context& ui) {
  const game::Battle& battle = ui.view.state.battle;
  const i18n::Translator& tr = ui.tr;
  bool hint = ui.preferences.battle_hud;
  if (ui.skin.toggle(tr("battle.hint"), tr("battle.hint_about"), hint)) {
    ui.preferences.battle_hud = hint;
    ui.save_preferences();
  }
  if (!battle.active) {
    ui.skin.title(tr("battle.none"), color::kMuted);
    wrapped(tr("battle.none_about"), color::kMuted);
    return;
  }
  ui.skin.gauge(tr("battle.you"), battle.player.alcohol, battle.player.alcohol_max, kPlayerDrink);
  ui.skin.gauge(tr("battle.femme"), battle.fam.alcohol, battle.fam.alcohol_max, kFamDrink);
  text(tr("battle.turn", battle.turn, battle.fam_rule_gauge), color::kMuted);
  for (const game::FamTrick& trick : battle.fam_tricks) text(tr("battle.femme_trick", trick.name), color::kWarn);
  const story::Advice advice = story::advise(battle);
  if (advice.glasses.empty()) {
    text(tr("battle.no_glasses"), color::kMuted);
    return;
  }
  ui.skin.section(tr("battle.which"));
  wrapped(story::explain(advice, battle, tr), outcome_tint(advice.glasses.front().outcome));
  draw_glasses(ui, battle, advice);
  wrapped(tr("battle.how"), color::kMuted);
}

namespace {

// The glass has been picked, it is too late for advice.
bool is_picked(story::Stage stage) { return stage >= story::Stage::kFamPicks; }

void battle_hint(const Context& ui) {
  const game::Battle& battle = ui.view.state.battle;
  if (!ui.preferences.battle_hud || !battle.active || battle.glasses.empty() || is_picked(ui.view.stage)) return;
  const story::Advice advice = story::advise(battle);
  if (advice.glasses.empty()) return;
  constexpr float kRowHeight = 46;
  const Skin& skin = ui.skin;
  ImDrawList& draw = *ImGui::GetBackgroundDrawList();
  const ImVec2 from{skin.px(22), ImGui::GetIO().DisplaySize.y * 0.3F};
  const ImVec2 to{from.x + skin.px(450),
                  from.y + skin.px(92 + kRowHeight * static_cast<float>(advice.glasses.size()))};
  skin.card(draw, from, to);
  skin.label(draw, Face::kBody, skin.px(22), {from.x + skin.px(24), from.y + skin.px(18)},
             outcome_tint(advice.glasses.front().outcome), story::explain(advice, battle, ui.tr),
             to.x - from.x - skin.px(48));
  float top = from.y + skin.px(74);
  for (const story::GlassAdvice& row : advice.glasses) {
    const game::Glass& glass = battle.glasses[static_cast<std::size_t>(row.index)];
    const ImU32 tint = outcome_tint(row.outcome);
    if (&row == &advice.glasses.front()) {
      draw.AddRectFilled({from.x + skin.px(8), top - skin.px(7)}, {to.x - skin.px(8), top + skin.px(37)}, skin.accent(0.28F));
    }
    skin.label(draw, Face::kBody, skin.px(22), {from.x + skin.px(24), top}, tint, std::format("{}. {}", row.place, glass.drink));
    skin.label(draw, Face::kHeading, skin.px(24), {from.x + skin.px(222), top}, tint, std::format("{:+}", glass.player_gain));
    skin.label(draw, Face::kBody, skin.px(20), {from.x + skin.px(284), top + skin.px(1)}, tint,
               std::format("{}/{}  {}", row.player_after, battle.player.alcohol_max, ui.tr(outcome_name(row.outcome))));
    top += skin.px(kRowHeight);
  }
}

void goal_hint(const Context& ui) {
  if (!ui.preferences.goal_hud || ui.plan.target == nullptr || ui.plan.steps.empty()) return;
  constexpr float kWidth = 450;
  const Skin& skin = ui.skin;
  ImDrawList& draw = *ImGui::GetBackgroundDrawList();
  const story::Node& next = *ui.plan.steps.front().node;
  const story::Task* task = ui.plan.next_task();
  const float room = skin.px(kWidth - 48);
  const std::string todo = task == nullptr ? std::string(ui.tr(next.how)) : story::describe(*task, ui.tr);
  const float todo_height = skin.measure(Face::kBody, skin.px(21), todo, room).y;
  const ImVec2 from{skin.px(22), skin.px(140)};  // the game keeps its battle board on the right
  const ImVec2 to{from.x + skin.px(kWidth), from.y + skin.px(100) + todo_height};
  skin.card(draw, from, to);
  const float left = from.x + skin.px(24);
  skin.label(draw, Face::kBody, skin.px(17), {left, from.y + skin.px(14)}, color::kMuted,
             ui.tr("goal.header", ui.tr(ui.plan.target->title), ui.plan.steps.size()), room);
  skin.label(draw, Face::kHeading, skin.px(24), {left, from.y + skin.px(38)}, skin.accent(), ui.tr(next.title), room);
  skin.label(draw, Face::kBody, skin.px(21), {left, from.y + skin.px(78)}, color::kText, todo, room);
}

}  // namespace

void draw_hud(const Context& ui) {
  if (!ui.view.state.loaded) return;
  battle_hint(ui);
  goal_hint(ui);
}

}  // namespace pukey::ui
