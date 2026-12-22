#pragma once

// What the cheats can do: plain data shared by the interface and the game thread.
namespace pukey::game {

inline constexpr float kMinSpeed = 0.5F;
inline constexpr float kMaxSpeed = 5;

struct CheatSettings {
  bool sober = false;             // the player's drunkenness is held at zero
  bool auto_win = false;          // every round ends with a win
  bool open_glasses = false;      // the strength is visible on every glass
  bool calm_fam = false;          // Fam's trick gauge does not grow
  bool no_seals = false;          // take the seals off the tricks
  bool endless_coins = false;
  bool endless_lives = false;
  bool endless_searches = false;
  float speed = 1;

  friend bool operator==(const CheatSettings&, const CheatSettings&) = default;
  [[nodiscard]] bool any() const { return *this != CheatSettings{}; }
};

enum class CheatAction { kWinRound, kWinOverkill, kLoseRound, kAddCoins, kRefillLives };

}  // namespace pukey::game
