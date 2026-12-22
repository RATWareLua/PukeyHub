#include "check.hh"
#include "ui/art.hh"
#include "ui/coin.hh"

using pukey::ui::Coin;
using pukey::ui::CoinSide;

namespace {

void wait(Coin& coin, float seconds) {
  constexpr float kStep = 0.02F;
  for (float passed = 0; passed < seconds; passed += kStep) coin.step(kStep);  // bound: seconds / kStep
}

void lands_on_the_result_and_returns() {
  for (const CoinSide result : {CoinSide::kSkull, CoinSide::kFam}) {
    Coin coin;
    coin.rest_on(CoinSide::kFam);
    coin.toss(result);
    wait(coin, 0.5F);
    CHECK(coin.height() > 0);
    CHECK(!coin.take_result());
    wait(coin, 1.5F);
    CHECK(coin.height() == 0);
    CHECK(coin.shows_result());
    CHECK(coin.side() == result);
    CHECK(coin.frame() == (result == CoinSide::kSkull ? 0 : pukey::ui::art::kCoinFrames / 2));
    CHECK(coin.take_result() == result);
    CHECK(!coin.take_result());
    wait(coin, 7);
    CHECK(coin.side() == CoinSide::kFam);
  }
}

void turns_over_when_the_turn_passes() {
  Coin coin;
  CHECK(coin.side() == CoinSide::kFam);
  coin.rest_on(CoinSide::kSkull);
  wait(coin, 1);
  CHECK(coin.side() == CoinSide::kSkull);
  coin.spin();
  wait(coin, 2);
  CHECK(coin.side() == CoinSide::kSkull);
  CHECK(!coin.take_result());
}

}  // namespace

void test_coin() {
  lands_on_the_result_and_returns();
  turns_over_when_the_turn_passes();
}
