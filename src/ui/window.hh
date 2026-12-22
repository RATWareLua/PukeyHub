#pragma once
#include <array>
#include <functional>
#include <string>

#include "ui/collection_tab.hh"
#include "ui/companion.hh"
#include "ui/decor.hh"
#include "ui/header.hh"
#include "ui/loading.hh"
#include "ui/navigator_tab.hh"
#include "ui/skin.hh"
#include "ui/spoilers.hh"
#include "ui/story_tab.hh"
#include "ui/view.hh"

namespace pukey::ui {

class Window {
 public:
  enum class Page { kCheats, kBattle, kNavigator, kMap, kCollection, kSaves, kSettings };

  Window(Send send, std::function<void()> unload, Preferences preferences)
      : send_(std::move(send)), unload_(std::move(unload)), preferences_(std::move(preferences)) {}

  static void setup();
  void open(Page page) { page_ = page; }
  void draw(Graphics& graphics, const View& view, bool menu_open);
  // A key was pressed in the open menu.
  void press(int key);
  // The key that opens and closes the menu; 0 while the menu needs all keys itself.
  [[nodiscard]] int menu_key() const;
  // The menu covers the whole screen with the last frame frozen under it: the game need not draw new ones.
  [[nodiscard]] bool covers_game() const noexcept { return covers_game_; }

 private:
  void prepare(Graphics& graphics, const View& view, bool menu_open);
  void watch(const View& view, float seconds);
  void watch_route(const story::Plan& plan);
  [[nodiscard]] bool& news(Page page) { return news_[static_cast<std::size_t>(page)]; }
  void draw_menu(const Context& ui);
  void draw_sidebar(const Context& ui);
  void draw_page(const Context& ui, ImVec2 from, ImVec2 to);
  void draw_status(const Context& ui);

  Send send_;
  std::function<void()> unload_;
  Preferences preferences_;
  Skin skin_;
  Spoilers spoilers_;
  Page page_ = Page::kCheats;
  Loading loading_;
  Header header_;
  Companion companion_;
  Decor decor_;
  story::EventReader events_;
  std::array<bool, 7> news_{};      // which pages have a flame lit
  std::string_view next_step_;      // the node the navigator led to last time
  NavigatorTab navigator_;
  StoryTab story_;
  CollectionTab collection_;
  std::string slot_name_;
  bool choosing_key_ = false;  // the settings wait for a new key of the menu
  bool covers_game_ = false;
  bool scene_held_ = false;    // the backdrop is a frozen frame; released when the menu has hidden
  float thaw_ = 0;             // seconds before closing starts: the game needs time to draw the scene
  float shown_ = 0;            // how open the menu is: 0 hidden, 1 fully visible
  int status_number_ = 0;      // the last message shown
  float status_age_ = 1000;    // seconds since it appeared
};

}  // namespace pukey::ui
