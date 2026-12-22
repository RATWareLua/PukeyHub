#pragma once
#include <algorithm>
#include <iterator>
#include <map>
#include <string>
#include <string_view>
#include <vector>

// A snapshot of the game: plain data without references to the engine. The game thread builds it, the renderer only reads.
namespace pukey::game {

template <typename Items, typename Item>
[[nodiscard]] bool contains(const Items& items, const Item& wanted) {
  return std::ranges::find(items, wanted) != std::ranges::end(items);
}

inline constexpr std::string_view kCursedSouls[] = {"SOULS_UNIQUE_ICE01", "SOULS_UNIQUE_ICE02", "SOULS_UNIQUE_ICE03"};

struct Glass {
  std::string drink;
  int drink_id = 0;
  int alcohol = 0;          // strength on the glass
  int player_gain = 0;      // how much the player's drunkenness will grow with all effects counted
  int fam_gain = 0;
  bool taken = false;
};

struct Drinker {
  int alcohol = 0;
  int alcohol_max = 0;
  bool busted = false;
};

struct FamTrick {
  std::string name;
  std::string description;
};

struct Battle {
  bool active = false;
  int turn = 0;
  std::string step;  // state of the battle as the game calls it: "SelectGlassPlayer"; empty: between two states
  int fam_rule_gauge = 0;
  Drinker player;
  Drinker fam;
  std::vector<Glass> glasses;  // left to right, as the player sees them
  std::vector<FamTrick> fam_tricks;
  bool fam_overkill_only = false;  // "Final Sentence": only an overkill of +10 takes Fam down
};

enum class Place { kUnknown, kBattle, kSearchAfterWin, kSearchAfterLoss };

struct State {
  bool loaded = false;
  Place place = Place::kUnknown;
  std::vector<std::string> running_scripts;  // the innermost comes first

  int level = 0;
  int level_wins = 0;
  int coins = 0;
  int alcohol_max = 0;
  int lives = 0;
  int max_lives = 0;
  int player_level = 0;
  int searches_left = 0;  // how many places can still be searched this time
  int nights = 0;
  bool fam_in_room = false;         // Femme rests in the back room, the stool at the bar does not work
  bool player_in_fam_room = false;  // the player woke up there after a night
  bool won_against_fam = false;

  std::vector<int> endings;
  std::vector<int> endings_this_run;
  std::vector<int> unlocked_drinks;
  std::vector<std::string> tips;
  std::vector<std::string> paintings;
  std::vector<std::string> keys;
  std::vector<std::string> keys_ever;
  std::map<std::string, int> souls;
  std::map<int, int> skill_ranks;
  std::vector<int> hand;

  Battle battle;

  [[nodiscard]] bool has_ending(int id) const { return contains(endings, id); }
  [[nodiscard]] bool has_ending_this_run(int id) const { return contains(endings_this_run, id); }
  [[nodiscard]] bool has_drink(int id) const { return contains(unlocked_drinks, id); }
  [[nodiscard]] bool has_tip(std::string_view id) const { return contains(tips, id); }
  [[nodiscard]] bool has_painting(std::string_view id) const { return contains(paintings, id); }
  [[nodiscard]] bool has_key(std::string_view id) const { return contains(keys, id); }
  [[nodiscard]] bool ever_had_key(std::string_view id) const { return contains(keys_ever, id); }
  [[nodiscard]] int soul_count(std::string_view id) const {
    const auto found = souls.find(std::string(id));
    return found == souls.end() ? 0 : found->second;
  }
  // How many of the three Cursed Souls the player has. The door leads to ending 4 only with all three.
  [[nodiscard]] int cursed_souls() const {
    return static_cast<int>(std::ranges::count_if(kCursedSouls, [&](std::string_view id) { return soul_count(id) > 0; }));
  }
  [[nodiscard]] bool has_all_cursed_souls() const { return cursed_souls() == static_cast<int>(std::size(kCursedSouls)); }
};

}  // namespace pukey::game
