#include <filesystem>
#include <fstream>

#include "app/preferences_file.hh"
#include "check.hh"

using pukey::ui::Preferences;

namespace {

const std::filesystem::path kFile = std::filesystem::temp_directory_path() / "pukey_preferences_test.txt";

void survive_a_round_trip() {
  Preferences saved{.language = pukey::i18n::Language::kSwissGerman, .menu_key = 0x79, .target = "ending9", .goal_hud = false, .drunk = false, .details = false, .freeze = false, .travel_slot = false, .reveal_all = true, .scale = 1.15F,
                    .cheats = {.sober = true, .endless_searches = true, .speed = 2.5F}};
  CHECK(pukey::app::save_preferences(kFile, saved));
  CHECK(pukey::app::load_preferences(kFile) == saved);
}

void broken_lines_keep_defaults() {
  std::ofstream(kFile, std::ios::trunc) << "target=nowhere\nlanguage=xx\nmenu_key=Escape\nmood=yes\nscale=99\ngarbage\n=\nbattle_hud=0\n"
                                             "auto_win=on\nsober=1\nspeed=nan\n";
  const Preferences loaded = pukey::app::load_preferences(kFile);
  CHECK(loaded.target.empty());
  CHECK(loaded.language == pukey::i18n::Language::kEnglish);
  CHECK(loaded.mood);
  CHECK(loaded.menu_key == pukey::ui::kInsertKey);
  CHECK(loaded.scale == pukey::ui::kMaxScale);
  CHECK(!loaded.battle_hud);
  CHECK(loaded.cheats == pukey::game::CheatSettings{.sober = true});
}

void missing_file_means_defaults() {
  std::filesystem::remove(kFile);
  CHECK(pukey::app::load_preferences(kFile) == Preferences{});
  const Preferences ukrainian{.language = pukey::i18n::Language::kUkrainian};
  CHECK(pukey::app::load_preferences(kFile, ukrainian) == ukrainian);
}

void menu_keys_are_told_apart() {
  using namespace pukey::ui;
  for (const MenuKey& key : kMenuKeys) {
    CHECK(!key.name.empty());
    CHECK(find_menu_key(key.code) == &key);
    CHECK(find_menu_key(key.name) == &key);
  }
  CHECK(menu_key_name('K') == "K" && find_menu_key('K')->types);
  CHECK(menu_key_name(0x79) == "F10" && !find_menu_key(0x79)->types);
  CHECK(find_menu_key(0x1B) == nullptr);  // Esc cancels the choice
}

}  // namespace

void test_preferences() {
  survive_a_round_trip();
  broken_lines_keep_defaults();
  missing_file_means_defaults();
  menu_keys_are_told_apart();
}
