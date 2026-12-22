#include "check.hh"
#include "ui/theme.hh"

using namespace pukey;

// Text on coloured strokes has to be readable in every mood of the menu.
void test_theme() {
  constexpr float kReadable = 3.5F;
  constexpr int kLevels = 5;
  constexpr int kMoods = static_cast<int>(story::Mood::kEnding) + 1;
  for (int i = 0; i < kMoods * kLevels; ++i) {
    const ImVec4 accent = ui::palette_for(static_cast<story::Mood>(i / kLevels), i % kLevels + 1).accent;
    CHECK(ui::contrast(accent, ui::text_on(accent)) >= kReadable);
  }
  CHECK(ui::contrast({0, 0, 0, 1}, {1, 1, 1, 1}) > 20);
}
