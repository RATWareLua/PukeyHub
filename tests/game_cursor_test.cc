#include "platform/game_cursor.hh"

#include "check.hh"

using pukey::platform::GameCursor;

namespace {

// In place of Windows: remembers what is on the screen now.
GameCursor::Handle g_on_screen = nullptr;
GameCursor::Handle __stdcall put_on_screen(GameCursor::Handle cursor) {
  const GameCursor::Handle before = g_on_screen;
  g_on_screen = cursor;
  return before;
}

GameCursor::Handle fake(int number) { return reinterpret_cast<GameCursor::Handle>(static_cast<long long>(number)); }

void game_cannot_show_its_cursor_over_the_menu() {
  GameCursor cursor;
  cursor.hide();  // no function yet: the hook is not installed
  CHECK(!cursor.hidden());
  cursor.use(put_on_screen);
  cursor.request(fake(1));
  CHECK(g_on_screen == fake(1));
  cursor.hide();
  CHECK(g_on_screen == nullptr);
  CHECK(cursor.request(fake(2)) == fake(1));  // a scene with a choice turns the arrow on
  CHECK(g_on_screen == nullptr);
  cursor.hide();  // the mouse has moved
  CHECK(g_on_screen == nullptr);
  cursor.show();
  CHECK(g_on_screen == fake(2));
}

void hidden_cursor_stays_hidden_after_the_menu() {
  GameCursor cursor;
  cursor.use(put_on_screen);
  cursor.request(fake(1));
  cursor.hide();
  cursor.request(nullptr);  // the game hid the cursor itself while the menu was open
  cursor.show();
  CHECK(g_on_screen == nullptr);
  cursor.request(fake(3));
  CHECK(g_on_screen == fake(3));
}

}  // namespace

void test_game_cursor() {
  game_cannot_show_its_cursor_over_the_menu();
  hidden_cursor_stays_hidden_after_the_menu();
}
