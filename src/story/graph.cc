#include "story/graph.hh"

#include <algorithm>
#include <limits>

namespace pukey::story {
namespace {

using game::kCursedSouls;
using game::Place;
using game::State;
using enum NodeKind;
using Spot = game::Checkpoint::Kind;

constexpr std::string_view kSilver = "KEY_SILVER";
constexpr std::string_view kGold = "KEY_GOLD";
constexpr std::string_view kFragment = "KEY_GODDESS_FRAGMENT";

constexpr std::string_view kBothKeys[] = {kSilver, kGold};
constexpr std::string_view kSilverOnly[] = {kSilver};
constexpr std::string_view kGoldOnly[] = {kGold};
constexpr std::string_view kAllKeys[] = {kSilver, kGold, kFragment};
constexpr std::string_view kSilverSoul[] = {"SOULS_SPECIAL_SILVER01"};
constexpr std::string_view kGoldSoul[] = {"SOULS_SPECIAL_GOLD01"};
constexpr std::string_view kLastCursedSoul[] = {"SOULS_UNIQUE_ICE03"};
constexpr std::string_view kLustSoul[] = {"SOULS_UNIQUE_LUST01"};
constexpr std::string_view kFirstPainting[] = {"FamRoomPainting"};
constexpr std::string_view kTwoPaintings[] = {"FamRoomPainting", "ToiletPainting"};

template <int Id>
bool ending(const State& s) { return s.has_ending(Id); }
template <int Id>
bool ending_free(const State& s) { return !s.has_ending_this_run(Id); }
template <int Level>
bool on_level(const State& s) { return s.level == Level; }
template <int Level>
bool level_reached(const State& s) { return s.level >= Level; }
template <int Wins>
bool wins(const State& s) { return s.level_wins >= Wins; }
int level_wins(const State& s) { return s.level_wins; }
int coins(const State& s) { return s.coins; }
int nights(const State& s) { return s.nights; }
bool has_silver(const State& s) { return s.has_key(kSilver); }
bool has_gold(const State& s) { return s.has_key(kGold); }
bool has_both_keys(const State& s) { return has_silver(s) && has_gold(s); }
bool has_fragment(const State& s) { return s.has_key(kFragment); }
int cursed_souls(const State& s) { return s.cursed_souls(); }
bool cursed(const State& s) { return s.has_all_cursed_souls(); }
bool not_cursed(const State& s) { return !cursed(s); }
bool fam_room_open(const State& s) { return s.fam_in_room; }
bool inside_fam_room(const State& s) { return s.player_in_fam_room; }
bool knows_lust(const State& s) { return s.has_tip("LustSoul"); }
bool has_kiss(const State& s) { return s.has_drink(70); }
bool toilet(const State& s) { return s.place == Place::kSearchAfterLoss; }
bool knows_first_painting(const State& s) { return s.has_painting("FamRoomPainting"); }
bool knows_second_painting(const State& s) { return s.has_painting("ToiletPainting"); }

// The rules of CS_EVENT_120_00. The door is offered when the ending behind it has not been reached in this run: ending 4
// with all three Cursed Souls, ending 3 otherwise. Closing Hell has a rule of its own.
bool lock_offered(const State& s) { return has_fragment(s) || (s.has_ending(3) && ending_free<8>(s)); }

constexpr Condition kSilverConditions[] = {
    {"when.level1", on_level<1>},
    {"when.wins1", wins<3>, level_wins, 3},
    {"when.drink_silver"},
};
constexpr Condition kLevel2Conditions[] = {
    {"when.silver_in_hand", has_silver},
    {"when.next_battle"},
};
constexpr Condition kGoldConditions[] = {
    {"when.level2", on_level<2>},
    {"when.wins2", wins<3>, level_wins, 3},
    {"when.drink_gold"},
};
constexpr Condition kLevel3Conditions[] = {
    {"when.gold_in_hand", has_gold},
    {"when.next_battle"},
};
constexpr Condition kKeysBackConditions[] = {
    {"when.level3", on_level<3>},
    {"when.wins3", wins<3>, level_wins, 3},
};
constexpr Condition kForkConditions[] = {
    {"when.level3", on_level<3>},
    {"when.silver_in_hand", has_silver},
    {"when.gold_in_hand", has_gold},
    {"when.femme_not_away", [](const State& s) { return !s.fam_in_room && !s.player_in_fam_room; }},
    {"when.stool"},
};
constexpr Condition kEnding3Conditions[] = {
    {"when.both_keys", has_both_keys},
    {"when.not_cursed", not_cursed},
    {"when.no_ending3", ending_free<3>},
    {"when.choose_door"},
};
constexpr Condition kEnding4Conditions[] = {
    {"when.both_keys", has_both_keys},
    {"when.cursed", cursed, cursed_souls, 3},
    {"when.no_ending4", ending_free<4>},
    {"when.choose_door"},
};
constexpr Condition kRecallConditions[] = {
    {"when.both_keys", has_both_keys},
    {"when.close_offered", lock_offered},
    {"when.choose_close"},
};
constexpr Condition kEnding8Conditions[] = {
    {"when.close_at_fork", lock_offered},
    {"when.fear"},
};
constexpr Condition kLevel4Conditions[] = {
    {"when.both_keys", has_both_keys},
    {"when.fragment", has_fragment},
    {"when.swallow"},
};
constexpr Condition kFinalChoiceConditions[] = {
    {"when.level4", on_level<4>},
    {"when.wins4", wins<3>, level_wins, 3},
};
constexpr Condition kEnding9Conditions[] = {
    {"when.reach_final", [](const State& s) { return on_level<4>(s) && wins<3>(s); }},
    {"when.glass_close"},
};
constexpr Condition kEnding10Conditions[] = {
    {"when.reach_final", [](const State& s) { return on_level<4>(s) && wins<3>(s); }},
    {"when.glass_toast"},
};
constexpr Condition kChallengeConditions[] = {
    {"when.ending10", ending<10>},
    {"when.start_challenge"},
};
constexpr Condition kEnding11Conditions[] = {
    {"when.challenge", on_level<5>},
    {"when.wins99", wins<99>, level_wins, 99},
};
constexpr Condition kLossConditions[] = {{"when.lose_round"}};
constexpr Condition kEnding1Conditions[] = {
    {"when.last_life", [](const State& s) { return s.lives <= 0; }},
    {"when.lose_again"},
};
constexpr Condition kEnding5Conditions[] = {
    {"when.bust10"},
    {"when.in_restroom", toilet},
    {"when.stairs"},
};
constexpr Condition kCursedConditions[] = {
    {"when.in_restroom", toilet},
    {"when.coins10", [](const State& s) { return s.coins >= 10; }, coins, 10},
    {"when.drink_cursed", cursed, cursed_souls, 3},
};
constexpr Condition kEnding6Conditions[] = {
    {"when.limit_zero",
     [](const State& s) { return s.battle.active && s.battle.player.alcohol_max <= 0; }},
    {"when.glass_step"},
};
constexpr Condition kFamRoomConditions[] = {
    {"when.level3_up", level_reached<3>},
    {"when.overkill"},
    {"when.stay_up"},
};
constexpr Condition kNightConditions[] = {
    {"when.femme_away", fam_room_open},
    {"when.enter_room"},
};
constexpr Condition kEnding2Conditions[] = {
    {"when.two_nights", [](const State& s) { return s.nights >= 2; }, nights, 2},
    {"when.femme_away", fam_room_open},
    {"when.no_ending2", ending_free<2>},
    {"when.enter_third"},
};
constexpr Condition kKissConditions[] = {
    {"when.knows_lust", knows_lust},
    {"when.coins50", [](const State& s) { return s.coins >= 50; }, coins, 50},
    {"when.drink_lust"},
};
constexpr Condition kFragmentConditions[] = {
    {"when.has_asmoretto", has_kiss},
    {"when.drink_asmoretto"},
    {"when.win_with_kiss"},
};
constexpr Condition kBackConditions[] = {{"when.call_back"}};
constexpr Condition kPainting1Conditions[] = {
    {"when.inside_room", inside_fam_room},
    {"when.see_painting1"},
};
constexpr Condition kPainting2Conditions[] = {
    {"when.seen_painting1", knows_first_painting},
    {"when.in_restroom", toilet},
    {"when.see_painting2"},
};
constexpr Condition kEnding7Conditions[] = {
    {"when.seen_painting1", knows_first_painting},
    {"when.seen_painting2", knows_second_painting},
    {"when.no_ending7", [](const State& s) { return !s.has_ending(7); }},
    {"when.see_painting3"},
};

constexpr Node kNodes[] = {
    {"level1", "node.level1", kLevel, 0, 3, "node.level1.about", "node.level.how", {},
     level_reached<1>, "CS_EVENT_000", {.kind = Spot::kBattle, .level = 1}},
    {"silver", "node.silver", kEvent, 1, 3, "node.silver.about", "node.silver.how",
     kSilverConditions, [](const State& s) { return s.ever_had_key(kSilver) || s.level >= 2; }, "CS_Search_GetKey_Silver",
     {.kind = Spot::kSearchAfterWin, .level = 1, .wins = 3, .without_souls = kSilverSoul,
      .then = "then.bar_mirror"}, 0, 1},
    {"level2", "node.level2", kLevel, 2, 3, "node.level2.about", "node.level.how", kLevel2Conditions, level_reached<2>,
     "CS_EVENT_040", {.kind = Spot::kBattle, .level = 2, .keys = kSilverOnly}},
    {"gold", "node.gold", kEvent, 3, 3, "node.gold.about", "node.gold.how", kGoldConditions,
     [](const State& s) { return s.ever_had_key(kGold) || s.level >= 3; }, "CS_Search_GetKey_Gold",
     {.kind = Spot::kSearchAfterWin, .level = 2, .wins = 3, .keys = kSilverOnly, .without_souls = kGoldSoul,
      .then = "then.bar_mirror"}, 0, 2},
    {"level3", "node.level3", kLevel, 4, 3, "node.level3.about", "node.level3.how", kLevel3Conditions,
     level_reached<3>, "CS_EVENT_070", {.kind = Spot::kBattle, .level = 3}},
    {"keys", "node.keys", kEvent, 5, 3, "node.keys.about", "node.keys.how", kKeysBackConditions,
     [](const State& s) { return s.level >= 4 || (s.level == 3 && has_both_keys(s)); }, "CS_EVENT_110",
     {.kind = Spot::kSearchAfterWin, .level = 3, .wins = 3, .keys = kBothKeys}, 0, 3},
    {"fork", "node.fork", kFork, 8, 3, "node.fork.about", "node.fork.how",
     kForkConditions,
     [](const State& s) { return s.level >= 4 || s.has_ending(3) || s.has_ending(4) || s.has_ending(8); },
     "CS_EVENT_120",
     {.kind = Spot::kSearchAfterWin, .level = 3, .wins = 3, .keys = kBothKeys,
      .script = "CS_Serach_ConfirmFinishSearch"}, 0, 3},
    {"ending3", "node.ending3", kTrueEnding, 9, 1, "node.ending3.about", "node.ending3.how",
     kEnding3Conditions, ending<3>, "CS_EVENT_END02",
     {.kind = Spot::kSearchAfterWin, .level = 3, .wins = 3, .keys = kBothKeys, .without_souls = kLastCursedSoul,
      .script = "CS_EVENT_END02_00"}, 3, 3},
    {"ending4", "node.ending4", kBadEnding, 9, 2, "node.ending4.about", "node.ending4.how", kEnding4Conditions,
     ending<4>, "CS_EVENT_END03",
     {.kind = Spot::kSearchAfterWin, .level = 3, .wins = 3, .keys = kBothKeys, .souls = kCursedSouls,
      .script = "CS_EVENT_END02_00"}, 4, 3},
    {"recall", "node.recall", kFork, 10, 3, "node.recall.about", "node.recall.how", kRecallConditions,
     [](const State& s) { return s.level >= 4 || s.has_ending(8); }, "CS_EVENT_200",
     {.kind = Spot::kSearchAfterWin, .level = 3, .wins = 3, .keys = kAllKeys, .script = "CS_EVENT_200_00"}, 0, 3},
    {"ending8", "node.ending8", kBadEnding, 11, 3, "node.ending8.about", "node.ending8.how", kEnding8Conditions, ending<8>,
     "CS_EVENT_END08",
     {.kind = Spot::kSearchAfterWin, .level = 3, .wins = 3, .keys = kBothKeys, .script = "CS_EVENT_END08_00"}, 8, 3},
    {"level4", "node.level4", kLevel, 11, 4, "node.level4.about", "node.level4.how", kLevel4Conditions,
     level_reached<4>, "CS_EVENT_220", {.kind = Spot::kBattle, .level = 4, .keys = kAllKeys}},
    {"final", "node.final", kFork, 12, 4, "node.final.about", "node.final.how", kFinalChoiceConditions,
     [](const State& s) { return s.has_ending(9) || s.has_ending(10); }, "CS_EVENT_230",
     {.kind = Spot::kSearchAfterWin, .level = 4, .wins = 3, .keys = kAllKeys, .script = "CS_EVENT_230_00"}, 0, 4},
    {"ending9", "node.ending9", kTrueEnding, 13, 3, "node.ending9.about", "node.ending9.how",
     kEnding9Conditions, ending<9>, "CS_EVENT_END09",
     {.kind = Spot::kSearchAfterWin, .level = 4, .wins = 3, .keys = kAllKeys, .script = "CS_EVENT_END09_00"}, 9, 4},
    {"ending10", "node.ending10", kGoodEnding, 13, 4, "node.ending10.about", "node.ending10.how", kEnding10Conditions, ending<10>, "CS_EVENT_END10",
     {.kind = Spot::kSearchAfterWin, .level = 4, .wins = 3, .keys = kAllKeys, .script = "CS_EVENT_END10_00"}, 10, 4},
    {"challenge", "node.challenge", kLevel, 14, 4, "node.challenge.about", "node.challenge.how", kChallengeConditions, on_level<5>,
     "CS_EVENT_CHALLENGE_000", {}},
    {"ending11", "node.ending11", kGoodEnding, 15, 4, "node.ending11.about", "node.ending11.how", kEnding11Conditions, ending<11>, "CS_EVENT_CHALLENGE_100",
     {}, 11},

    {"loss", "node.loss", kEvent, 1, 1, "node.loss.about", "node.loss.how",
     kLossConditions, [](const State& s) { return toilet(s) || s.cursed_souls() > 0; }, "CS_Battle_Lose",
     {.kind = Spot::kSearchAfterLoss}},
    {"ending1", "node.ending1", kBadEnding, 2, 0, "node.ending1.about", "node.ending1.how",
     kEnding1Conditions, ending<1>, "CS_Battle_GameOver", {}, 1},
    {"ending5", "node.ending5", kBadEnding, 2, 1, "node.ending5.about", "node.ending5.how", kEnding5Conditions,
     ending<5>, "CS_EVENT_END05", {.kind = Spot::kSearchAfterLoss, .script = "CS_EVENT_END05_00"}, 5},
    {"cursed", "node.cursed", kEvent, 2, 2, "node.cursed.about", "node.cursed.how", kCursedConditions,
     cursed, "", {.kind = Spot::kSearchAfterLoss, .without_souls = kLastCursedSoul, .then = "then.restroom_mirror"}},
    {"ending6", "node.ending6", kBadEnding, 1, 5, "node.ending6.about", "node.ending6.how",
     kEnding6Conditions, ending<6>, "CS_EVENT_END06", {.kind = Spot::kSearchAfterWin, .script = "CS_EVENT_END06_00"}, 6},

    {"famroom", "node.famroom", kFork, 5, 4, "node.famroom.about", "node.famroom.how", kFamRoomConditions,
     [](const State& s) { return s.fam_in_room || s.nights > 0 || knows_lust(s); }, "CS_EVENT_080",
     {.kind = Spot::kSearchAfterWin, .level = 3, .fam_in_room = true, .then = "then.back_door"}},
    {"night", "node.night", kEvent, 6, 5, "node.night.about", "node.night.how", kNightConditions,
     [](const State& s) { return s.nights > 0 || knows_lust(s); }, "CS_EVENT_090_00",
     {.kind = Spot::kSearchAfterWin, .level = 3, .fam_in_room = true, .script = "CS_EVENT_090_00"}},
    {"back", "node.back", kEvent, 7, 4, "node.back.about", "node.back.how", kBackConditions,
     [](const State& s) { return s.nights > 0 || knows_lust(s); }, "CS_EVENT_090_01",
     {.kind = Spot::kSearchAfterWin, .level = 3}},
    {"ending2", "node.ending2", kBadEnding, 7, 6, "node.ending2.about", "node.ending2.how",
     kEnding2Conditions, ending<2>, "CS_EVENT_100",
     {.kind = Spot::kSearchAfterWin, .level = 3, .nights = 2, .fam_in_room = true, .script = "CS_EVENT_090_00"}, 2},
    {"kiss", "node.kiss", kEvent, 7, 5, "node.kiss.about", "node.kiss.how", kKissConditions, has_kiss, "",
     {.kind = Spot::kSearchAfterWin, .level = 3, .souls = kLustSoul}},
    {"fragment", "node.fragment", kEvent, 9, 5, "node.fragment.about", "node.fragment.how",
     kFragmentConditions, [](const State& s) { return s.ever_had_key(kFragment); }, "CS_EVENT_GoddessFragment",
     {.kind = Spot::kSearchAfterWin, .level = 3, .keys = kAllKeys}},
    {"painting1", "node.painting1", kEvent, 7, 7, "node.painting1.about", "node.painting1.how", kPainting1Conditions,
     knows_first_painting, "CS_Search_Painting_FamRoom",
     {.kind = Spot::kSearchAfterWin, .level = 3, .fam_in_room = true, .then = "then.room_painting"}},
    {"painting2", "node.painting2", kEvent, 8, 7, "node.painting2.about", "node.painting2.how", kPainting2Conditions, knows_second_painting,
     "CS_Search_Painting_Toilet",
     {.kind = Spot::kSearchAfterLoss, .paintings = kFirstPainting, .then = "then.restroom_painting"}},
    {"ending7", "node.ending7", kBadEnding, 9, 7, "node.ending7.about", "node.ending7.how", kEnding7Conditions, ending<7>, "CS_EVENT_END07",
     {.kind = Spot::kSearchAfterWin, .paintings = kTwoPaintings, .script = "CS_EVENT_END07_01"}, 7},
};

constexpr Edge kEdges[] = {
    {"level1", "silver", "way.wins3"},
    {"silver", "level2", "way.silver_key"},
    {"level2", "gold", "way.wins3"},
    {"gold", "level3", "way.gold_key"},
    {"level3", "keys", "way.wins3"},
    {"keys", "fork", "way.stool"},
    {"back", "fork", "way.stool", true},
    {"fork", "ending3", "way.door_clean"},
    {"fork", "ending4", "way.door_cursed"},
    {"cursed", "ending4", "way.needs_cursed"},
    {"fork", "recall", "way.close_hell"},
    {"recall", "ending8", "way.no_fragment"},
    {"recall", "level4", "way.swallow"},
    {"fragment", "level4", "way.needs_fragment"},
    {"level4", "final", "way.wins3"},
    {"final", "ending9", "way.close_hell"},
    {"final", "ending10", "way.toast"},
    {"ending10", "challenge", "way.unlocks"},
    {"challenge", "ending11", "way.wins99"},
    {"level1", "loss", "way.loss"},
    {"loss", "ending1", "way.no_lives"},
    {"loss", "ending5", "way.bust10"},
    {"loss", "cursed", "way.mirror"},
    {"level1", "ending6", "way.limit_zero"},
    {"level3", "famroom", "way.overkill"},
    {"famroom", "night", "way.enter"},
    {"famroom", "back", "way.ready"},
    {"night", "back", "way.leave", true},
    {"night", "ending2", "way.third_night"},
    {"night", "kiss", "way.coins50"},
    {"kiss", "fragment", "way.kiss_win"},
    {"night", "painting1", "way.look"},
    {"painting1", "painting2", "way.appears"},
    {"painting2", "ending7", "way.third_painting"},
};

std::size_t index_of(const Node& node) { return static_cast<std::size_t>(&node - std::data(kNodes)); }

// The door of the back room opens once per retreat: every night needs a new one, and so does calling Femme back.
bool needs_fam_room(const Node& node) { return node.id == "night" || node.id == "ending2" || node.id == "back"; }

bool is_night(const Node& node) { return node.id == "night" || node.id == "ending2"; }

// Femme or the player is in the back room: the stool at the bar does not work, so neither battles nor the fork do.
bool stool_is_closed(const State& s) { return s.fam_in_room || s.player_in_fam_room; }

// What does not take the stool. Everything else waits until Femme is back at the bar.
bool works_without_stool(const Node& node) {
  constexpr std::string_view kFree[] = {"night", "ending2", "painting1", "back", "kiss", "ending7", "challenge"};
  return std::ranges::find(kFree, node.id) != std::end(kFree);
}

// While the room is taken, the way starts at its door: first the night if it is needed anyway, otherwise Femme has to
// be called back before the first step that takes the stool. After a night she comes back by herself.
void start_at_the_room(std::vector<const Node*>& route, const State& state) {
  if (state.fam_in_room) {
    const auto rest = std::ranges::stable_partition(route, [](const Node* node) { return is_night(*node); });
    if (rest.begin() != route.begin()) return;
  }
  const auto blocked = std::ranges::find_if_not(route, [](const Node* node) { return works_without_stool(*node); });
  if (blocked != route.end() && std::ranges::find(route, "back", &Node::id) == route.end()) {
    route.insert(blocked, find_node("back"));
  }
}

// The fork is taken right before what it leads to, even if the graph shows it earlier.
int route_order(const Node& node, const std::vector<bool>& wanted) {
  if (node.id != "fork") return node.column * 2;
  int order = std::numeric_limits<int>::max();
  for (const Edge& edge : kEdges) {
    if (edge.from != node.id) continue;
    const Node& next = *find_node(edge.to);
    if (wanted[index_of(next)]) order = std::min(order, next.column * 2 - 1);
  }
  return order == std::numeric_limits<int>::max() ? node.column * 2 : order;
}

}  // namespace

std::span<const Node> nodes() { return kNodes; }
std::span<const Edge> edges() { return kEdges; }

const Node* find_node(std::string_view id) {
  const auto found = std::ranges::find(kNodes, id, &Node::id);
  return found == std::end(kNodes) ? nullptr : found;
}

bool is_met(const Condition& condition, const game::State& state) {
  return condition.met != nullptr && condition.met(state);
}

bool is_ready(const Node& node, const game::State& state) {
  return std::ranges::all_of(node.conditions,
                             [&](const Condition& c) { return c.met == nullptr || c.met(state); });
}

bool is_passed(const Node& node, const game::State& state) {
  if (node.ending != 0) return state.has_ending_this_run(node.ending);
  if (node.id == "silver") return has_silver(state) || state.level >= 2;
  if (node.id == "gold") return has_gold(state) || state.level >= 3;
  if (node.id == "fork" || node.id == "recall") return state.level >= 4;
  if (node.id == "final") return false;
  if (node.id == "fragment") return has_fragment(state);
  if (node.id == "loss") return toilet(state);  // every visit to the restroom takes a new loss
  if (node.id == "back") return node.done(state) && !stool_is_closed(state);
  return node.done(state);
}

const Node* current_node(const game::State& state) {
  if (!state.loaded) return nullptr;
  for (const std::string& running : state.running_scripts) {
    const auto node = std::ranges::find_if(
        kNodes, [&](const Node& n) { return !n.script.empty() && running.starts_with(n.script); });
    if (node == std::end(kNodes)) continue;
    // Both door endings start with the same script; the Cursed Souls decide which one it is.
    return node->ending == 3 && state.has_all_cursed_souls() ? find_node("ending4") : node;
  }
  if (state.place == game::Place::kSearchAfterLoss) return find_node("loss");
  if (state.player_in_fam_room) return find_node("night");
  if (state.fam_in_room) return find_node("famroom");
  switch (state.level) {
    case 1: return find_node("level1");
    case 2: return find_node("level2");
    case 3: return find_node(has_both_keys(state) ? "keys" : "level3");
    case 4: return find_node("level4");
    case 5: return find_node("challenge");
    default: return nullptr;
  }
}

std::vector<const Node*> remaining_route(const Node& target, const game::State& state) {
  std::vector<bool> wanted(std::size(kNodes), false);
  std::vector<const Node*> stack{&target};
  // bound: every node is expanded once and adds at most its incoming edges + 1
  while (!stack.empty()) {
    const Node* node = stack.back();
    stack.pop_back();
    if (wanted[index_of(*node)]) continue;
    wanted[index_of(*node)] = true;
    for (const Edge& edge : kEdges) {
      if (edge.to != node->id || edge.optional) continue;
      const Node* parent = find_node(edge.from);
      if (parent != nullptr && !is_passed(*parent, state)) stack.push_back(parent);
    }
    const bool room_open = state.fam_in_room || (state.player_in_fam_room && !is_night(*node));
    if (needs_fam_room(*node) && !room_open) stack.push_back(find_node("famroom"));
    if (node->id == "painting1" && !state.player_in_fam_room) stack.push_back(find_node("night"));
  }
  std::vector<const Node*> route;
  for (const Node& node : kNodes) {
    if (wanted[index_of(node)] && &node != &target) route.push_back(&node);
  }
  std::ranges::stable_sort(route, {}, [&](const Node* node) { return route_order(*node, wanted); });
  route.push_back(&target);
  if (stool_is_closed(state)) start_at_the_room(route, state);
  return route;
}

std::vector<Prospect> prospects(const game::State& state) {
  std::vector<Prospect> result;
  for (const Node& node : kNodes) {
    if (node.ending == 0 || node.done(state)) continue;
    result.push_back({&node, static_cast<int>(remaining_route(node, state).size())});
  }
  std::ranges::stable_sort(result, {}, &Prospect::steps_left);
  return result;
}

}  // namespace pukey::story
