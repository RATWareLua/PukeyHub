#pragma once
#include <imgui.h>

#include "story/mood.hh"

namespace pukey::ui {

// Pattern of the background, one per level, after the way the game changes the look of its levels. The shader knows the numbers (style).
enum class Pattern { kNone, kSmoke, kInk, kBlotches };

[[nodiscard]] Pattern pattern_for(story::Mood mood, int level);

// What hangs from the top or spreads over the panel. The decor shader knows the numbers.
enum class Trim { kNone, kDrips, kIcicles, kCracks };

// Replaces one thing with another without a jump: the old one fades out, then the new one comes through.
template <typename T>
class Crossfade {
 public:
  void step(const T& wanted, float seconds) {
    constexpr float kFadeTime = 0.35F;
    const bool same = current_ == wanted;
    shown_ += (same ? seconds : -seconds) / kFadeTime;
    if (!same && shown_ <= 0) current_ = wanted;
    shown_ = shown_ < 0 ? 0 : (shown_ > 1 ? 1 : shown_);
  }
  [[nodiscard]] const T& current() const { return current_; }
  [[nodiscard]] float shown() const { return shown_; }

 private:
  T current_{};
  float shown_ = 0;
};

}  // namespace pukey::ui
