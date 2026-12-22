#include "ui/shy.hh"

#include <algorithm>
#include <cmath>

namespace pukey::ui {

void Shy::step(ImVec2 home, ImVec2 cursor, float reach, float seconds) {
  constexpr float kPull = 9;      // pulls back to its own path
  constexpr float kDrag = 6.5F;   // more than 2·√kPull, so it returns without swinging
  constexpr float kFear = 9;      // in fractions of reach: how hard the cursor pushes away
  constexpr float kLongestStep = 0.03F;
  const float step = std::min(seconds, kLongestStep);
  // Pushes away from where the flame is seen now: a cursor passing through will not throw it over with a jerk.
  const ImVec2 away{home.x + offset_.x - cursor.x, home.y + offset_.y - cursor.y};
  const float distance = std::hypot(away.x, away.y);
  ImVec2 push{0, 0};
  if (distance < reach) {
    const float near = 1 - distance / reach;
    const float fear = kFear * reach * near * near * (3 - 2 * near) / (distance + reach * 0.12F);
    push = {away.x * fear, away.y * fear};
  }
  speed_.x += (push.x - offset_.x * kPull - speed_.x * kDrag) * step;
  speed_.y += (push.y - offset_.y * kPull - speed_.y * kDrag) * step;
  offset_.x += speed_.x * step;
  offset_.y += speed_.y * step;
}

}  // namespace pukey::ui
