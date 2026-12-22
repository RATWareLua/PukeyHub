#pragma once
#include <algorithm>
#include <array>
#include <string_view>

namespace pukey::ui {

// A key that can open and close the menu.
struct MenuKey {
  int code = 0;           // the virtual key of Windows
  std::string_view name;  // as on the key itself, the same in every language; the settings file keeps it too
  bool types = false;     // a text field needs this key: while the player types, it does not close the menu
};

inline constexpr int kInsertKey = 0x2D;

inline constexpr auto kMenuKeys = [] {
  constexpr MenuKey kNamed[] = {
      {kInsertKey, "Insert"}, {0x2E, "Delete", true},  {0x24, "Home", true},   {0x23, "End", true},
      {0x21, "Page Up"},      {0x22, "Page Down"},     {0x13, "Pause"},        {0x91, "Scroll Lock"},
      {0x09, "Tab"},          {0x70, "F1"},            {0x71, "F2"},           {0x72, "F3"},
      {0x73, "F4"},           {0x74, "F5"},            {0x75, "F6"},           {0x76, "F7"},
      {0x77, "F8"},           {0x78, "F9"},            {0x79, "F10"},          {0x7A, "F11"},
      {0x7B, "F12"},          {0x60, "Num 0", true},   {0x61, "Num 1", true},  {0x62, "Num 2", true},
      {0x63, "Num 3", true},  {0x64, "Num 4", true},   {0x65, "Num 5", true},  {0x66, "Num 6", true},
      {0x67, "Num 7", true},  {0x68, "Num 8", true},   {0x69, "Num 9", true},  {0x6A, "Num *", true},
      {0x6B, "Num +", true},  {0x6D, "Num -", true},   {0x6E, "Num .", true},  {0x6F, "Num /", true},
  };
  // The code of a letter or a digit is the character itself, whatever the keyboard layout is.
  constexpr std::string_view kCharacters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
  std::array<MenuKey, std::size(kNamed) + kCharacters.size()> keys{};
  auto next = std::ranges::copy(kNamed, keys.begin()).out;
  for (std::size_t i = 0; i < kCharacters.size(); ++i) *next++ = {kCharacters[i], kCharacters.substr(i, 1), true};
  return keys;
}();

// nullptr: the menu cannot be opened with this key.
[[nodiscard]] constexpr const MenuKey* find_menu_key(int code) {
  const auto found = std::ranges::find(kMenuKeys, code, &MenuKey::code);
  return found == kMenuKeys.end() ? nullptr : &*found;
}
[[nodiscard]] constexpr const MenuKey* find_menu_key(std::string_view name) {
  const auto found = std::ranges::find(kMenuKeys, name, &MenuKey::name);
  return found == kMenuKeys.end() ? nullptr : &*found;
}
[[nodiscard]] constexpr std::string_view menu_key_name(int code) {
  const MenuKey* key = find_menu_key(code);
  return key == nullptr ? std::string_view{} : key->name;
}

}  // namespace pukey::ui
