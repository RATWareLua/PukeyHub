#include "platform/game_cursor.hh"

namespace pukey::platform {

GameCursor::Handle GameCursor::request(Handle wanted) {
  return hidden_ ? wanted_.exchange(wanted) : set_.load()(wanted);
}

void GameCursor::hide() {
  const Set set = set_;
  if (set == nullptr) return;
  const Handle before = set(nullptr);
  if (!hidden_.exchange(true)) wanted_ = before;
}

void GameCursor::show() {
  if (hidden_.exchange(false)) set_.load()(wanted_);
}

}  // namespace pukey::platform
