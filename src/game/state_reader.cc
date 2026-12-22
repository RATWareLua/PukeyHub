#include "game/state_reader.hh"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <numbers>

#include "engine/call.hh"
#include "engine/record.hh"
#include "platform/process_memory.hh"

namespace pukey::game {
namespace {

using engine::Address;
using engine::Call;
using engine::Record;
using platform::read_or;

constexpr std::size_t kMaxGlasses = 32;
constexpr int kFinalSentence = 14;  // SkillItemID of the trick "Final Sentence"

// A call of a game function with one parameter, an array of data, and an integer result.
int preview_gain(Address status, Address drink, Address effect) {
  struct Parameters {
    engine::ArrayView drinks;
    engine::ArrayView effects;
    std::int32_t result = 0;
    std::int32_t padding = 0;
  } parameters{};
  static Address function = 0;
  if (function == 0) function = engine::find_function(engine::class_of(status), "PreviewAlcoholDelta");
  if (function == 0) return 0;
  parameters.drinks = {reinterpret_cast<Address>(&drink), 1, 1};
  parameters.effects = {effect, 1, 1};
  engine::process_event(status, function, &parameters);
  return parameters.result;
}

// «GA_MainGameState_SelectGlassPlayer_C» → «SelectGlassPlayer»
std::string step_name(Address step) {
  constexpr std::string_view kPrefix = "GA_MainGameState_";
  constexpr std::string_view kSuffix = "_C";
  std::string name = step == 0 ? std::string{} : engine::class_name(step);
  if (!name.starts_with(kPrefix)) return {};
  name.erase(0, kPrefix.size());
  if (name.ends_with(kSuffix)) name.resize(name.size() - kSuffix.size());
  return name;
}

Drinker read_drinker(const Record& status) {
  return {status.integer("AlcoholCurrent"), status.integer("AlcoholMax"), status.boolean("bBusted")};
}

// Nested scripts are not separate objects: the RunScript command holds the commands of the nested one inside itself.
// We climb from the current command to its owners, so the innermost script comes first.
void append_nested_scripts(Address command, Address instance, std::vector<std::string>& scripts) {
  constexpr int kMaxDepth = 32;
  for (int depth = 0; depth < kMaxDepth && command != 0 && command != instance; ++depth) {
    if (engine::class_name(command) == "CBS_Command_RunScript") {
      scripts.push_back(Record::of(command).instanced("Script").soft_name("Path"));
    }
    command = engine::outer_of(command);
  }
}

double age_of(Address world) {
  if (world == 0) return 0;
  Call clock = Call::on_library("GameplayStatics", "GetTimeSeconds");
  return clock.with("WorldContextObject", world).run() ? clock.result<double>() : 0;
}

// SetPlayerInFamRoom writes a field the engine has no name for. Its place is known between two named ones; if either of
// them has moved, the field may have moved too, and we would rather not know than guess.
bool is_player_in_fam_room(const Record& search) {
  constexpr Address kFromKeySlots = 0xC8;
  constexpr Address kToPaintings = 0xD0;
  const Address before = search.address_of("KeyItemFadeSlots");
  const Address after = search.address_of("PaintingBlankedMeshes");
  if (before == 0 || after != before + kFromKeySlots + kToPaintings) return false;
  return read_or<std::uint8_t>(before + kFromKeySlots, 0) == 1;
}

}  // namespace

// The game stores the glasses in order of appearance and swaps them on the counter without touching the list.
std::vector<Address> StateReader::left_to_right(std::vector<Address> glasses) const {
  struct Vector { double x, y, z; };
  struct Rotator { double pitch, yaw, roll; };
  constexpr double kRadians = std::numbers::pi / 180;
  Call camera(Record::of(controller_).object("PlayerCameraManager"), "GetCameraRotation");
  if (!camera.run()) return glasses;
  const double yaw = camera.result<Rotator>().yaw * kRadians;
  std::map<Address, double> across;
  for (const Address glass : glasses) {
    Call location(glass, "K2_GetActorLocation");
    if (!location.run()) return glasses;
    const auto at = location.result<Vector>();
    across[glass] = at.y * std::cos(yaw) - at.x * std::sin(yaw);
  }
  std::ranges::stable_sort(glasses, {}, [&](Address glass) { return across[glass]; });
  return glasses;
}

void StateReader::refresh_world() {
  if (!engine::is_alive(game_instance_)) {
    const Address progress = engine::find_first("BCS_PlayerProgressSubsystem");
    game_instance_ = progress == 0 ? engine::Handle{} : engine::handle_of(engine::outer_of(progress));
    subsystems_.clear();
  }
  const auto players = Record::of(game_instance_.object).objects("LocalPlayers");
  controller_ = players.empty() ? 0 : Record::of(players.front()).object("PlayerController");
  const Address viewport = players.empty() ? 0 : Record::of(players.front()).object("ViewportClient");
  const Address world = Record::of(viewport).object("World");
  const WorldMoment now{world, age_of(world)};
  if (is_another_world(moment_, now)) forget_world();
  moment_ = now;
}

// Everything found in the old world is gone, even if something new lies at the same address.
void StateReader::forget_world() {
  subsystems_.clear();
  battle_steps_.clear();
  steps_age_ = 0;
  script_names_.clear();
}

Address StateReader::subsystem(std::string_view class_name) {
  if (const auto found = subsystems_.find(class_name); found != subsystems_.end() && engine::is_alive(found->second)) {
    return found->second.object;
  }
  struct Parameters {
    Address context;
    Address type;
    Address result;
  };
  static const Address library = engine::find_class("SubsystemBlueprintLibrary");
  const Address type = engine::find_class(class_name);
  if (moment_.world == 0 || type == 0) return 0;
  for (const std::string_view getter : {"GetWorldSubsystem", "GetGameInstanceSubsystem"}) {
    const Address base = engine::find_class(getter == "GetWorldSubsystem" ? "WorldSubsystem" : "GameInstanceSubsystem");
    if (!engine::inherits_from(type, base)) continue;
    Parameters parameters{moment_.world, type, 0};
    engine::process_event(engine::default_object(library), engine::find_function(library, getter), &parameters);
    if (parameters.result == 0) return 0;
    subsystems_.insert_or_assign(std::string(class_name), engine::handle_of(parameters.result));
    return parameters.result;
  }
  return 0;
}

const std::string& StateReader::cached_text(Address object, std::string_view field) {
  std::string key = engine::object_name(object);
  key.append("|").append(field);
  auto found = texts_.find(key);
  if (found == texts_.end()) found = texts_.emplace(std::move(key), Record::of(object).text(field)).first;
  return found->second;
}

// The Challenge plays on a save of its own, but what is collected for good (endings, notes, paintings, the memory of
// keys) the game keeps in the ordinary one: in the Challenge these lists are empty.
Record StateReader::collection() {
  const Record progress = Record::of(subsystem("BCS_PlayerProgressSubsystem"));
  const Address active = progress.object("SaveData");
  const Address ordinary = progress.object("NormalSaveData");
  const bool in_challenge = active != 0 && active == progress.object("ChallengeSaveData");
  return Record::of(in_challenge && ordinary != 0 ? ordinary : active);
}

void StateReader::read_progress(State& state) {
  const Record progress = Record::of(subsystem("BCS_PlayerProgressSubsystem"));
  const Record save = Record::of(progress.object("SaveData"));
  if (!progress.valid() || !save.valid()) return;
  state.loaded = true;
  state.level = progress.integer("CurrentGameLevel");
  state.level_wins = progress.integer("CurrentLevelWinCount");
  state.coins = progress.integer("CurrentCoins");
  state.alcohol_max = progress.integer("CurrentAlcoholMax");
  state.lives = progress.integer("CurrentLP");
  state.max_lives = progress.integer("CurrentMaxLP");
  state.player_level = progress.integer("CurrentPlayerLevel");
  state.skill_ranks = progress.integer_map("SkillItemRanks");
  for (const Address drink : progress.objects("UnlockedDrinks")) {
    state.unlocked_drinks.push_back(Record::of(drink).integer("DrinkID"));
  }
  for (const Address item : progress.objects("CurrentSkillItems")) {
    state.hand.push_back(Record::of(item).integer("SkillItemID"));
  }
  state.nights = save.integer("OneNightCount");
  state.fam_in_room = save.boolean("bFamInRoom");
  state.won_against_fam = save.boolean("bHasWonAgainstFam");
  state.endings_this_run = save.integers("EndingIDsReachedThisRun");
  const Record collected = collection();
  state.endings = collected.integers("AchievedEndingIDs");
  state.tips = collected.names("AcquiredTipIDs");
  state.paintings = collected.names("SeenPaintingIDs");
}

void StateReader::read_souls(State& state) {
  const Record souls = Record::of(subsystem("BCS_SoulSubsystem"));
  state.keys = souls.names("OwnedKeyItemIDs");
  state.keys_ever = souls.names("EverAcquiredKeyItemIDs");
  for (std::string& key : collection().names("EverAcquiredKeyItemIDs")) {
    if (!contains(state.keys_ever, key)) state.keys_ever.push_back(std::move(key));
  }
  state.souls = souls.name_map("AcquiredSoulCounts");
}

void StateReader::read_scripts(State& state) {
  const Record scripts = Record::of(subsystem("CBS_ScriptSubsystem"));
  const auto running = scripts.objects("RunningInstances");
  std::erase_if(script_names_, [&](const auto& known) { return !contains(running, known.first); });
  for (const Address instance : running) {
    append_nested_scripts(Record::of(instance).object("CurrentCommand"), instance, state.running_scripts);
    const Address asset = Record::of(instance).weak_object("SourceAsset");
    if (asset != 0) script_names_[instance] = engine::object_name(asset);
    if (const auto known = script_names_.find(instance); known != script_names_.end()) {
      state.running_scripts.push_back(known->second);
    }
  }
}

void StateReader::read_place(State& state) {
  const Record search = Record::of(subsystem("BCS_SearchModeSubsystem"));
  if (search.boolean("bIsGamePhase")) {
    state.place = search.boolean("bIsWon") ? Place::kSearchAfterWin : Place::kSearchAfterLoss;
    state.searches_left = search.integer("CurrentCanSearchCount");
    state.player_in_fam_room = state.place == Place::kSearchAfterWin && is_player_in_fam_room(search);
  } else if (state.battle.active) {
    state.place = Place::kBattle;
  }
}

// The states of a battle live as long as the battle, so a full search over the objects is rarely needed.
Address StateReader::active_battle_step() {
  constexpr int kSearchPeriod = 10;
  const auto find_active = [&]() -> Address {
    for (const engine::Handle step : battle_steps_) {
      if (engine::is_alive(step) && Record::of(step.object).boolean("bIsActive")) return step.object;
    }
    return 0;
  };
  if (const Address known = find_active(); known != 0) return known;
  if (--steps_age_ > 0) return 0;
  steps_age_ = kSearchPeriod;
  battle_steps_.clear();
  for (const Address step : engine::find_objects(engine::find_class("BCS_MainGameStateAbility"))) {
    battle_steps_.push_back(engine::handle_of(step));
  }
  return find_active();
}

void StateReader::read_battle(State& state) {
  const Record main = Record::of(subsystem("BCS_MainGameSubsystem"));
  const Record player = Record::of(Record::of(main.object("Player")).object("DrinkerStatus"));
  const Record fam = Record::of(Record::of(main.object("Bartender")).object("DrinkerStatus"));
  if (!player.valid() || !fam.valid()) return;
  Battle& battle = state.battle;
  battle.active = main.boolean("bIsGamePhase");
  battle.turn = std::max(main.integer("CurrentTurn"), 1);  // the game still has 0 here while the hand is being drawn
  battle.fam_rule_gauge = main.integer("FamRuleGauge");
  if (battle.active) battle.step = step_name(active_battle_step());
  battle.player = read_drinker(player);
  battle.fam = read_drinker(fam);

  auto tricks = main.objects("CurrentFamSkills");
  if (const Address single = main.object("CurrentFamSkill"); tricks.empty() && single != 0) tricks.push_back(single);
  for (const Address trick : tricks) {
    if (trick == 0) continue;
    battle.fam_tricks.push_back({cached_text(trick, "ItemName"), {}});
    battle.fam_overkill_only |= Record::of(trick).integer("SkillItemID") == kFinalSentence;
  }

  const auto glasses = left_to_right(Record::of(main.object("GlassPlacementHandler")).objects("GlassesOnBoard"));
  for (std::size_t i = 0; i < std::min(glasses.size(), kMaxGlasses); ++i) {
    const Record glass = Record::of(glasses[i]);
    const Address drink = glass.object("DrinkData");
    if (drink == 0) continue;
    const Record data = Record::of(drink);
    const Address effect = glass.address_of("EffectToDrink");
    battle.glasses.push_back({.drink = cached_text(drink, "DrinkName"),
                              .drink_id = data.integer("DrinkID"),
                              .alcohol = data.integer("Alcohol"),
                              .player_gain = preview_gain(player.address(), drink, effect),
                              .fam_gain = preview_gain(fam.address(), drink, effect),
                              .taken = glass.object("SelectedBy") != 0});
  }
}

State StateReader::read() {
  State state;
  refresh_world();
  if (moment_.world == 0) return state;
  read_progress(state);
  if (!state.loaded) return state;
  read_souls(state);
  read_scripts(state);
  read_battle(state);
  read_place(state);
  return state;
}

}  // namespace pukey::game
