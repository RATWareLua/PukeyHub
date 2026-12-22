#include "ui/scenery.hh"

namespace pukey::ui {
Pattern pattern_for(story::Mood mood, int level) {
  if (mood == story::Mood::kTitle) return Pattern::kNone;
  switch (level) {
    case 2:
    case 5: return Pattern::kSmoke;
    case 3: return Pattern::kInk;
    case 4: return Pattern::kBlotches;
    default: return Pattern::kNone;
  }
}

}  // namespace pukey::ui
