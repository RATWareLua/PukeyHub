#include "story/describe.hh"

#include <array>
#include <format>

namespace pukey::story {
namespace {

using i18n::Text;
using i18n::Translator;

std::string level_name(int level) { return level == kTopTrickLevel ? "MAX" : std::to_string(level); }

Text place_name(Found found) {
  switch (found) {
    case Found::kBar: return "found.bar";
    case Found::kBarMirror: return "found.bar_mirror";
    case Found::kRestroom: return "found.restroom";
  }
  return {};
}

}  // namespace

std::string name_of(const Soul& soul, const Translator& tr) {
  constexpr std::array<std::string_view, 6> kNumerals = {"", " I", " II", " III", " IV", " V"};
  return std::string(tr(soul.name)).append(kNumerals[static_cast<std::size_t>(soul.rank)]);
}

std::string effect_of(const Soul& soul, const Translator& tr) {
  const Trick* trick = find_trick(soul.trick);
  const std::string_view trick_name = trick == nullptr ? std::string_view{} : tr(trick->name);
  const std::string_view drink = trick == nullptr ? std::string_view{} : tr(trick->drink);
  switch (soul.boon) {
    case Boon::kKey: return std::string(tr("boon.key"));
    case Boon::kLimit: return tr("boon.limit", soul.amount);
    case Boon::kLimitAndChange: return tr("boon.limit_change", soul.amount);
    case Boon::kDrink: return tr("boon.drink", drink, trick_name);
    case Boon::kTrick: return tr("boon.trick", trick_name, level_name(soul.amount));
    case Boon::kBasics: return tr("boon.basics", level_name(soul.amount));
    case Boon::kOften: return tr("boon.often", drink);
    case Boon::kNextHand: return std::string(tr("boon.next_hand"));
    case Boon::kNextLimit: return tr("boon.next_limit", soul.amount);
    case Boon::kNextCoins: return std::string(tr("boon.next_coins"));
    case Boon::kNextChange: return std::string(tr("boon.next_change"));
  }
  return {};
}

std::string whereabouts_of(const Soul& soul, const Translator& tr) {
  std::string line(tr(place_name(soul.found)));
  const auto add = [&](std::string_view part) { line.append(", ").append(part); };
  if (soul.from_level != 0) add(tr("found.from_level", soul.from_level));
  if (soul.only_level != 0) add(tr("found.only_level", soul.only_level));
  if (!soul.condition.empty()) add(tr(soul.condition));
  if (const Soul* required = find_soul(soul.required_soul)) add(tr("found.after_soul", name_of(*required, tr)));
  return line;
}

std::string name_of(const Collectible& item, const Translator& tr) {
  constexpr std::string_view kPrefix = "Memo";
  if (item.name.empty()) return tr("note.numbered", item.id.substr(kPrefix.size()));
  return std::string(tr(item.name));
}

std::string describe(const Task& task, const Translator& tr) {
  if (task.goal > 0 && task.state != TaskState::kDone) {
    return tr("common.progress", tr(task.text), task.count, task.goal);
  }
  return std::string(tr(task.text));
}

std::string describe(const Obstacle& obstacle, const Translator& tr) {
  switch (obstacle.kind) {
    case Obstacle::Kind::kNone: return {};
    case Obstacle::Kind::kLevelIsBehind:
      return tr("navigator.level_behind", tr(obstacle.node->title), obstacle.node->only_level);
    case Obstacle::Kind::kCursed: return std::string(tr("navigator.cursed"));
  }
  return {};
}

std::string explain(const Advice& advice, const game::Battle& battle, const Translator& tr) {
  if (advice.glasses.empty()) return {};
  const GlassAdvice& best = advice.glasses.front();
  const game::Glass& glass = battle.glasses[static_cast<std::size_t>(best.index)];
  if (best.outcome == Outcome::kBust) return std::string(tr("advice.all_bust"));
  if (best.outcome == Outcome::kWin) return tr("advice.win", best.place, glass.drink);
  if (best.fam_bust_chance > 0) return tr("advice.chance", best.place, glass.drink, best.fam_bust_chance * 100);
  return tr("advice.plain", best.place, glass.drink, glass.player_gain, best.fam_expected);
}

}  // namespace pukey::story
