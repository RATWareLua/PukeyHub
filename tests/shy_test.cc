#include <algorithm>
#include <cmath>

#include "check.hh"
#include "ui/shy.hh"

using pukey::ui::Shy;

namespace {

constexpr float kReach = 170;
constexpr ImVec2 kHome{300, 500};
constexpr ImVec2 kFar{1500, 100};

struct Ride {
  float farthest = 0;       // the largest deviation
  float fastest = 0;        // pixels per second
  float sharpest = 0;       // the sharpest change of speed in a frame
};

// path(second) leads the cursor; there are seconds * rate frames.
template <typename Path>
Ride ride(Shy& light, float rate, float seconds, Path path) {
  Ride result;
  ImVec2 last = light.offset();
  ImVec2 last_speed{0, 0};
  const int frames = static_cast<int>(seconds * rate);
  for (int i = 0; i < frames; ++i) {
    light.step(kHome, path(static_cast<float>(i) / rate), kReach, 1 / rate);
    const ImVec2 now = light.offset();
    const ImVec2 speed{(now.x - last.x) * rate, (now.y - last.y) * rate};
    result.farthest = std::max(result.farthest, std::hypot(now.x, now.y));
    result.fastest = std::max(result.fastest, std::hypot(speed.x, speed.y));
    result.sharpest = std::max(result.sharpest, std::hypot(speed.x - last_speed.x, speed.y - last_speed.y));
    last = now;
    last_speed = speed;
  }
  return result;
}

void does_not_jump_when_the_cursor_does() {
  Shy light;
  const Ride scared = ride(light, 60, 2, [](float) { return ImVec2{kHome.x - 20, kHome.y + 10}; });
  CHECK(scared.farthest > 40);   // visibly scared
  CHECK(scared.farthest < kReach);
  CHECK(scared.fastest < 260);   // it used to fly a hundred pixels away in one frame
  CHECK(scared.sharpest < 40);
  const Ride calm = ride(light, 60, 3, [](float) { return kFar; });
  CHECK(calm.fastest < 260);
  CHECK(std::hypot(light.offset().x, light.offset().y) < 2);
}

void stays_smooth_when_the_cursor_goes_through() {
  Shy light;
  const Ride pass = ride(light, 60, 2, [](float second) { return ImVec2{kHome.x - 400 + 800 * second, kHome.y + 3}; });
  CHECK(pass.fastest < 260);
  CHECK(pass.sharpest < 50);
}

void moves_the_same_at_any_frame_rate() {
  const auto still = [](float) { return ImVec2{kHome.x - 40, kHome.y}; };
  Shy slow;
  Shy fast;
  (void)ride(slow, 60, 0.5F, still);
  (void)ride(fast, 144, 0.5F, still);
  CHECK(std::abs(slow.offset().x - fast.offset().x) < 4);
}

}  // namespace

void test_shy() {
  does_not_jump_when_the_cursor_does();
  stays_smooth_when_the_cursor_goes_through();
  moves_the_same_at_any_frame_rate();
}
