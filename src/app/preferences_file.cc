#include "app/preferences_file.hh"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>

#include "story/graph.hh"

namespace pukey::app {
namespace {

namespace fs = std::filesystem;

template <class Settings>
struct Flag {
  std::string_view name;
  bool Settings::* field;
};
constexpr Flag<ui::Preferences> kMenu[] = {
    {"goal_hud", &ui::Preferences::goal_hud}, {"battle_hud", &ui::Preferences::battle_hud},
    {"mood", &ui::Preferences::mood},         {"drunk", &ui::Preferences::drunk},
    {"motion", &ui::Preferences::motion},     {"reveal_all", &ui::Preferences::reveal_all},
    {"details", &ui::Preferences::details},   {"freeze", &ui::Preferences::freeze},
    {"travel_slot", &ui::Preferences::travel_slot},
};
constexpr Flag<game::CheatSettings> kCheats[] = {
    {"sober", &game::CheatSettings::sober},
    {"auto_win", &game::CheatSettings::auto_win},
    {"open_glasses", &game::CheatSettings::open_glasses},
    {"calm_fam", &game::CheatSettings::calm_fam},
    {"no_seals", &game::CheatSettings::no_seals},
    {"endless_coins", &game::CheatSettings::endless_coins},
    {"endless_lives", &game::CheatSettings::endless_lives},
    {"endless_searches", &game::CheatSettings::endless_searches},
};

template <class Settings, std::size_t Count>
void read_flag(const Flag<Settings> (&flags)[Count], Settings& settings, std::string_view name, std::string_view value) {
  for (const Flag<Settings>& flag : flags) {
    if (flag.name == name && (value == "0" || value == "1")) settings.*flag.field = value == "1";
  }
}

template <class Settings, std::size_t Count>
void add_flags(std::string& text, const Flag<Settings> (&flags)[Count], const Settings& settings) {
  for (const Flag<Settings>& flag : flags) text += std::format("{}={}\n", flag.name, settings.*flag.field ? 1 : 0);
}

void read_number(float& number, std::string_view value, float lowest, float highest) {
  float read = 0;
  const auto result = std::from_chars(value.data(), value.data() + value.size(), read);
  if (result.ec == std::errc{} && !std::isnan(read)) number = std::clamp(read, lowest, highest);
}

void apply(ui::Preferences& preferences, std::string_view name, std::string_view value) {
  read_flag(kMenu, preferences, name, value);
  read_flag(kCheats, preferences.cheats, name, value);
  if (name == "target" && story::find_node(value) != nullptr) preferences.target = value;
  if (name == "language") preferences.language = i18n::language_with(value).value_or(preferences.language);
  if (const ui::MenuKey* key = ui::find_menu_key(value); name == "menu_key" && key != nullptr) preferences.menu_key = key->code;
  if (name == "scale") read_number(preferences.scale, value, ui::kMinScale, ui::kMaxScale);
  if (name == "speed") read_number(preferences.cheats.speed, value, game::kMinSpeed, game::kMaxSpeed);
}

}  // namespace

ui::Preferences load_preferences(const fs::path& file, const ui::Preferences& defaults) {
  constexpr int kMaxLines = 64;
  ui::Preferences preferences = defaults;
  std::ifstream input(file);
  std::string line;
  for (int i = 0; i < kMaxLines && std::getline(input, line); ++i) {
    const std::string_view view(line);
    if (const auto split = view.find('='); split != std::string_view::npos) {
      apply(preferences, view.substr(0, split), view.substr(split + 1));
    }
  }
  return preferences;
}

// Goes through a temporary file: a failure halfway does not spoil the previous settings.
bool save_preferences(const fs::path& file, const ui::Preferences& preferences) {
  std::string text = std::format("language={}\nmenu_key={}\ntarget={}\n", i18n::code_of(preferences.language),
                                 ui::menu_key_name(preferences.menu_key), preferences.target);
  add_flags(text, kMenu, preferences);
  text += std::format("scale={:.2f}\n", preferences.scale);
  add_flags(text, kCheats, preferences.cheats);
  text += std::format("speed={:.2f}\n", preferences.cheats.speed);

  fs::path temporary = file;
  temporary += ".tmp";
  std::ofstream output(temporary, std::ios::trunc);
  output << text;
  output.close();
  if (!output) return false;
  std::error_code error;
  fs::rename(temporary, file, error);
  return !error;
}

}  // namespace pukey::app
