#include "check.hh"

int main() {
  test_story();
  test_advisor();
  test_util();
  test_slots();
  test_navigator();
  test_world_moment();
  test_preferences();
  test_bytecode();
  test_theme();
  test_stage();
  test_scenes();
  test_coin();
  test_shy();
  test_game_cursor();
  test_map_layout();
  test_locales();
  std::printf(g_failures == 0 ? "all tests passed\n" : "failures: %d\n", g_failures);
  return g_failures == 0 ? 0 : 1;
}
