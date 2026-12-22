#pragma once
#include <cstdio>

inline int g_failures = 0;
#define CHECK(condition)                                               \
  do {                                                                 \
    if (!(condition)) {                                                \
      ++g_failures;                                                    \
      std::printf("%s:%d: %s\n", __FILE__, __LINE__, #condition);      \
    }                                                                  \
  } while (false)

void test_story();
void test_advisor();
void test_util();
void test_slots();
void test_navigator();
void test_world_moment();
void test_preferences();
void test_bytecode();
void test_theme();
void test_stage();
void test_scenes();
void test_coin();
void test_shy();
void test_game_cursor();
void test_map_layout();
void test_locales();
