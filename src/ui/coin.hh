#pragma once
#include <optional>

namespace pukey::ui {

enum class CoinSide { kSkull, kFam };

// A coin with two sides: lies with the wanted one up; a tossed one lands on a random side and stays so for a while.
class Coin {
 public:
  Coin();
  void rest_on(CoinSide side) { wanted_ = side; }
  void toss(CoinSide result);
  void spin();  // a turn on the spot, the side stays the same
  void step(float seconds);

  [[nodiscard]] int frame() const;     // frame of the toss in the game: 0 is the skull, half a turn is Fam
  [[nodiscard]] float height() const;  // how high it has flown, 0 to 1
  [[nodiscard]] CoinSide side() const;
  [[nodiscard]] bool shows_result() const { return !flying_ && hold_ > 0; }
  // The side that came up, once per toss.
  [[nodiscard]] std::optional<CoinSide> take_result();

 private:
  void turn(int frames, float seconds);
  [[nodiscard]] float progress() const;

  int from_;
  int to_;
  float age_ = 1;
  float length_ = 1;
  float hold_ = 0;  // seconds while the side that came up is shown
  bool flying_ = false;
  CoinSide wanted_ = CoinSide::kFam;
  std::optional<CoinSide> result_;
};

}  // namespace pukey::ui
