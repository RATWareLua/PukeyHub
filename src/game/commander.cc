#include "game/commander.hh"

#include <algorithm>
#include <string>
#include <vector>

#include "engine/asset.hh"
#include "engine/call.hh"
#include "engine/record.hh"

namespace pukey::game {
namespace {

using engine::Address;
using engine::Call;
using engine::make_name;
using engine::Record;
using i18n::Problem;

constexpr std::string_view kSlot = "GameData";
constexpr std::string_view kMap = "/Game/Bacchus/Maps/Sandbox/MainGame/LV_Sandbox_MainGame";
constexpr std::string_view kContinue = "From=Continue";  // the Continue button passes the same option
constexpr std::string_view kLevelKeys[] = {"KEY_SILVER", "KEY_GOLD"};
constexpr int kRoundsPerLevel = 3;
constexpr int kLastLevel = 4;
constexpr int kSearchesPerVisit = 3;

Address load_from_disk() {
  Call load = Call::on_library("GameplayStatics", "LoadGameFromSlot");
  load.with_text("SlotName", kSlot).with("UserIndex", 0);
  return load.run() ? load.result<Address>() : 0;
}

int count_soul(Address souls, std::string_view soul) {
  Call count(souls, "GetSoulAcquiredCount");
  count.with("SoulID", make_name(soul)).run();
  return count.result<int>();
}

bool set_soul_count(Address souls, std::string_view soul, int count) {
  return Call(souls, "DebugSetSoulAcquiredCount").with("SoulID", make_name(soul)).with("Count", count).run();
}

// An array of names in the save cannot be extended in place: its memory must belong to the game. So we take an array
// the game has just allocated for an answer and give it to the save in place of the old one. An element of the array
// in the save may hold several names.
bool replace_names(Address array, Address souls, std::span<const engine::Name> names, int per_element = 1) {
  static_assert(sizeof(engine::Name) == sizeof(Address));
  Call donor(souls, "GetAllSouls");
  if (array == 0 || !donor.run()) return false;
  auto buffer = donor.result<engine::ArrayView>();
  if (buffer.data == 0 || buffer.capacity < static_cast<int>(names.size())) return false;
  std::ranges::copy(names, reinterpret_cast<engine::Name*>(buffer.data));
  buffer.count = static_cast<int>(names.size()) / per_element;
  buffer.capacity /= per_element;
  *reinterpret_cast<engine::ArrayView*>(array) = buffer;
  return true;
}

bool write_level(const Record& save, const Checkpoint& checkpoint) {
  if (checkpoint.level == 0) return true;
  const bool keep_extra_wins =
      checkpoint.kind != Checkpoint::Kind::kBattle && save.integer("GameLevel") == checkpoint.level;
  const int wins = keep_extra_wins ? std::max(save.integer("LevelWinCount"), checkpoint.wins) : checkpoint.wins;
  return save.set_integer("GameLevel", checkpoint.level) && save.set_integer("LevelWinCount", wins) &&
         save.set_integer("ClearRoundIndex", (checkpoint.level - 1) * kRoundsPerLevel + wins);
}

bool write_place(const Record& save, const Checkpoint& checkpoint) {
  using Kind = Checkpoint::Kind;
  const Record search = save.structure("SearchState");
  if (!search.set_boolean("bInProgress", checkpoint.kind != Kind::kBattle)) return false;
  if (checkpoint.kind == Kind::kBattle) return true;
  return search.set_boolean("bWin", checkpoint.kind == Kind::kSearchAfterWin) &&
         search.set_integer("RemainingSearchCount", kSearchesPerVisit) &&
         search.set_integer("MaxSearchCount", kSearchesPerVisit) &&
         search.set_boolean("bFamRoomDocumentsRead", false) && search.set_boolean("bBarDrinkUsed", false);
}

bool write_progress(const Record& save, const Checkpoint& checkpoint) {
  return save.set_boolean("bFamInRoom", checkpoint.fam_in_room) &&
         save.set_integer("OneNightCount", std::max(save.integer("OneNightCount"), checkpoint.nights)) &&
         save.set_integer("LP", std::max(save.integer("LP"), 1));
}

bool write_checkpoint(const Record& save, const Checkpoint& checkpoint) {
  return write_level(save, checkpoint) && write_place(save, checkpoint) && write_progress(save, checkpoint);
}

// After endings 6, 9 and 10 Continue goes back to a snapshot the game takes at the start of every battle. The hub has
// skipped the battle, so it leaves the snapshot itself. Without it the game would start a battle with three wins and
// jump from the last level into the Challenge.
bool write_snapshot(const Record& save, const Checkpoint& checkpoint) {
  if (!write_checkpoint(save, checkpoint)) return false;
  if (save.integer("GameLevel") != kLastLevel) return true;
  const int wins = std::min(save.integer("LevelWinCount"), kRoundsPerLevel - 1);
  return save.set_integer("LevelWinCount", wins) &&
         save.set_integer("ClearRoundIndex", (kLastLevel - 1) * kRoundsPerLevel + wins);
}

}  // namespace

// Makes the save current: the game drops the run in memory and fills it anew.
//
// The game has no function that re-reads a save, but switching between the normal game and the Challenge applies one
// in full. So for the time of the call the Challenge is marked as the active slot. The number of the slot lies right
// after ChallengeSaveData; IsChallengeSlotActive confirms that it is the one.
Problem Commander::activate(Address save) {
  constexpr std::uint8_t kNormalSlot = 0;
  constexpr std::uint8_t kChallengeSlot = 1;
  const Address object = reader_.subsystem("BCS_PlayerProgressSubsystem");
  const Record progress = Record::of(object);
  const Address challenge_field = progress.address_of("ChallengeSaveData");
  if (challenge_field == 0) return {"problem.progress_changed"};
  const auto is_challenge = [&] {
    Call query(object, "IsChallengeSlotActive");
    return query.run() && query.result<bool>();
  };

  const Address challenge_save = progress.object("ChallengeSaveData");
  const Address normal_save = progress.object("NormalSaveData");
  const bool in_challenge = is_challenge();
  auto& slot = *reinterpret_cast<std::uint8_t*>(challenge_field + sizeof(Address));
  if (!in_challenge) {
    if (slot != kNormalSlot) return {"problem.progress_changed"};
    slot = kChallengeSlot;
    if (!is_challenge()) {
      slot = kNormalSlot;
      return {"problem.progress_changed"};
    }
  }

  const bool linked = progress.set_object("NormalSaveData", save);
  Call prepare(object, "PrepareNormalContinueFromTitle");
  const bool applied = linked && prepare.run() && prepare.result<bool>() && progress.object("SaveData") == save;
  if (!applied) {
    slot = in_challenge ? kChallengeSlot : kNormalSlot;
    (void)progress.set_object("NormalSaveData", normal_save);
  }
  // The switch has written the normal save into the cell of the Challenge, put it back as it was.
  if (!in_challenge) (void)progress.set_object("ChallengeSaveData", challenge_save);
  if (!applied) return {"problem.save_busy"};
  return {};
}

Problem Commander::continue_game() {
  Call open = Call::on_library("GameplayStatics", "OpenLevel");
  open.with("WorldContextObject", reader_.world())
      .with("LevelName", make_name(kMap))
      .with("bAbsolute", true)
      .with_text("Options", kContinue);
  if (!open.run()) return {"problem.level"};
  return {};
}

Problem Commander::reload_save() {
  const Address save = load_from_disk();
  if (save == 0) return {"problem.save_unreadable"};
  if (Problem problem = activate(save)) return problem;
  return continue_game();
}

Problem Commander::grant_items(Address save, const Checkpoint& checkpoint) {
  const Address souls = reader_.subsystem("BCS_SoulSubsystem");
  if (souls == 0) return {"problem.souls_missing"};
  for (const std::string_view key : kLevelKeys) {
    if (checkpoint.level == 0 || contains(checkpoint.keys, key)) continue;
    Call(souls, "RemoveKeyItem").with("KeyItemID", make_name(key)).run();
  }
  for (const std::string_view key : checkpoint.keys) {
    Call(souls, "GrantKeyItem").with("KeyItemID", make_name(key)).run();
  }
  for (const std::string_view soul : checkpoint.without_souls) set_soul_count(souls, soul, 0);
  for (const std::string_view soul : checkpoint.souls) {
    if (count_soul(souls, soul) > 0) continue;
    Call(souls, "AcquireSoul").with("SoulID", make_name(soul)).run();
    if (count_soul(souls, soul) == 0 && !set_soul_count(souls, soul, 1)) {
      return {"problem.soul_refused", std::string(soul)};
    }
  }
  const Record record = Record::of(save);
  const auto seen = record.names("SeenPaintingIDs");
  std::vector<engine::Name> paintings;
  for (const std::string& painting : seen) paintings.push_back(make_name(painting));
  for (const std::string_view painting : checkpoint.paintings) {
    if (!contains(seen, painting)) paintings.push_back(make_name(painting));
  }
  if (paintings.size() == seen.size()) return {};
  if (!replace_names(record.address_of("SeenPaintingIDs"), souls, paintings)) return {"problem.paintings_unsaved"};
  return {};
}

// A visit continued from a save takes its souls from the places written there and lays out nothing by itself. The places
// in the save belong to some earlier visit, so without this the mirrors would be empty after a trip. The game lays the
// souls out for the new visit right here, and the places go into the save the way the game writes them.
Problem Commander::place_souls(Address save, bool after_win) {
  constexpr int kNamesPerPlace = 2;
  const Address souls = reader_.subsystem("BCS_SoulSubsystem");
  if (!Call(souls, "HandleSearchStarted").with("bWin", after_win).run()) return {"problem.souls_unplaced"};
  std::vector<engine::Name> places;
  for (const auto& [spot, soul] : Record::of(souls).enum_map("SearchAssignments")) {
    places.push_back(make_name(spot));
    places.push_back(soul);
  }
  const Address array = Record::of(save).structure("SearchState").name_pairs("SoulAssignments", "SpotName", "SoulID");
  if (!replace_names(array, souls, places, kNamesPerPlace)) return {"problem.souls_unplaced"};
  return {};
}

// Everything that can fail on its own is read and written before the first change of the running game: a refused trip
// must not leave new souls or keys behind.
Problem Commander::open(const Checkpoint& checkpoint) {
  const bool to_battle = checkpoint.kind == Checkpoint::Kind::kBattle;
  const Address save = load_from_disk();
  const Address snapshot = to_battle ? 0 : load_from_disk();
  if (save == 0 || (snapshot == 0 && !to_battle)) return {"problem.save_unreadable"};
  if (!write_checkpoint(Record::of(save), checkpoint)) return {"problem.save_changed"};
  if (!to_battle && !write_snapshot(Record::of(snapshot), checkpoint)) return {"problem.save_changed"};

  if (Problem problem = activate(save)) return problem;
  if (Problem problem = grant_items(save, checkpoint)) return problem;
  if (!to_battle) {
    if (Problem problem = place_souls(save, checkpoint.kind == Checkpoint::Kind::kSearchAfterWin)) return problem;
    if (Problem problem = remember_last_battle(snapshot)) return problem;
  }
  if (!Call(reader_.subsystem("BCS_SoulSubsystem"), "WriteToSaveData").with("SaveData", save).run()) {
    return {"problem.souls_unsaved"};
  }
  return continue_game();
}

Problem Commander::remember_last_battle(Address snapshot) {
  if (!Call(reader_.subsystem("BCS_SoulSubsystem"), "WriteToSaveData").with("SaveData", snapshot).run()) {
    return {"problem.souls_unsaved"};
  }
  const Record progress = Record::of(reader_.subsystem("BCS_PlayerProgressSubsystem"));
  if (!progress.set_object("LastBattleSnapshot", snapshot)) return {"problem.progress_changed"};
  return {};
}

Problem Commander::run_script(std::string_view script) {
  const Address asset = engine::load_asset(script_path(script));
  if (asset == 0) return {"problem.scene_missing", std::string(script)};
  Call run = Call::on_library("CBS_ScriptLibrary", "RunScript");
  run.with("WorldContextObject", reader_.world()).with("Asset", asset);
  if (!run.run() || run.result<Address>() == 0) return {"problem.scene_refused", std::string(script)};
  return {};
}

}  // namespace pukey::game
