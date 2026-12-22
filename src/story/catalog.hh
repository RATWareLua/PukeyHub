#pragma once
#include <span>
#include <string_view>

#include "i18n/text.hh"

namespace pukey::story {

enum class SoulKind { kSpecial, kUnique, kCommon };
enum class Found { kBar, kBarMirror, kRestroom };

// What a soul gives. Every kind has a text in boon.* of the locale files.
enum class Boon {
  kKey,
  kLimit,           // amount: how much the limit grows
  kLimitAndChange,
  kDrink,           // a drink that brings the trick
  kTrick,           // amount: the new level of the trick
  kBasics,          // the same for the three tricks everyone has
  kOften,           // the drink of the trick turns up more often
  kNextHand,        // these four last for one round
  kNextLimit,
  kNextCoins,
  kNextChange,
};

inline constexpr int kTopTrickLevel = 4;  // the game writes it as MAX

struct Soul {
  SoulKind kind;
  std::string_view id;
  i18n::Text name;
  int rank = 0;  // the Roman numeral after the name; 0: there is none
  Boon boon;
  int amount = 0;
  int trick = 0;
  std::string_view required_soul{};
  Found found = Found::kBar;
  int from_level = 0;
  int only_level = 0;
  i18n::Text condition{};
  int price = 50;
};

struct Trick {
  int id;
  i18n::Text name;
  i18n::Text effect;
  i18n::Text drink{};  // the special drink that brings the trick; empty for the basic ones
};

struct Collectible {
  std::string_view id;
  i18n::Text name;  // empty: a note known by its number
  i18n::Text how;
};

[[nodiscard]] std::span<const Soul> souls();
[[nodiscard]] std::span<const Trick> tricks();
[[nodiscard]] std::span<const Collectible> memos();
[[nodiscard]] std::span<const Collectible> paintings();
[[nodiscard]] std::span<const Collectible> keys();
[[nodiscard]] const Soul* find_soul(std::string_view id);
[[nodiscard]] const Trick* find_trick(int id);

}  // namespace pukey::story
