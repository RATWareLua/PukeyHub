#pragma once
#include <imgui.h>

namespace pukey::ui {

// A flame that shuns the cursor: speeds up, slows down and returns to its path by itself.
class Shy {
 public:
  // home is where it would be without the cursor, reach is the distance at which it gets scared. All in pixels.
  void step(ImVec2 home, ImVec2 cursor, float reach, float seconds);
  [[nodiscard]] ImVec2 offset() const { return offset_; }

 private:
  ImVec2 offset_{0, 0};
  ImVec2 speed_{0, 0};
};

}  // namespace pukey::ui
