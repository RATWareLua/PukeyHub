#include "ui/coin.hh"

#include <algorithm>
#include <cmath>
#include <utility>

#include "ui/art.hh"

namespace pukey::ui {
namespace {

constexpr int kTurn = art::kCoinFrames;
constexpr int kHalfTurn = kTurn / 2;

}  // namespace

Coin::Coin() : from_(kHalfTurn), to_(kHalfTurn) {}

float Coin::progress() const { return std::clamp(age_ / length_, 0.0F, 1.0F); }

CoinSide Coin::side() const { return to_ % kTurn == 0 ? CoinSide::kSkull : CoinSide::kFam; }

void Coin::turn(int frames, float seconds) {
  from_ = to_ % kTurn;
  to_ = from_ + frames;
  age_ = 0;
  length_ = seconds;
}

void Coin::toss(CoinSide result) {
  constexpr int kTurns = 4;
  constexpr float kFlight = 1.35F;
  if (flying_) return;
  turn(kTurns * kTurn + (result == side() ? 0 : kHalfTurn), kFlight);
  flying_ = true;
}

void Coin::spin() {
  constexpr float kSpinTime = 1.2F;
  if (!flying_ && progress() >= 1) turn(2 * kTurn, kSpinTime);
}

void Coin::step(float seconds) {
  constexpr float kHold = 5;
  constexpr float kFlipTime = 0.5F;
  age_ += seconds;
  if (progress() < 1) return;
  if (std::exchange(flying_, false)) {
    hold_ = kHold;
    result_ = side();
    return;
  }
  hold_ = std::max(hold_ - seconds, 0.0F);
  if (hold_ == 0 && side() != wanted_) turn(kHalfTurn, kFlipTime);
}

int Coin::frame() const {
  const float left = 1 - progress();
  return static_cast<int>(std::lround(static_cast<float>(from_) + static_cast<float>(to_ - from_) * (1 - left * left))) % kTurn;
}

float Coin::height() const {
  const float p = progress();
  return flying_ ? 4 * p * (1 - p) : 0;
}

std::optional<CoinSide> Coin::take_result() { return std::exchange(result_, std::nullopt); }

}  // namespace pukey::ui
