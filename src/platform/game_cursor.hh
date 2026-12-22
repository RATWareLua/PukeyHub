#pragma once
#include <atomic>

struct HICON__;  // HCURSOR without <windows.h>

namespace pukey::platform {

// The system cursor of the game. The GPU puts it above everything, the menu with its own cursor included.
// So it is hidden while the menu is open, and what the game asked for is remembered until the menu closes.
class GameCursor {
 public:
  using Handle = HICON__*;
  using Set = Handle(__stdcall*)(Handle);

  // The real SetCursor. Only the window thread can hide the cursor and bring it back.
  void use(Set set) { set_ = set; }
  Handle request(Handle wanted);  // in place of the SetCursor the game calls
  void hide();
  void show();
  [[nodiscard]] bool hidden() const { return hidden_; }

 private:
  std::atomic<Set> set_ = nullptr;
  std::atomic<Handle> wanted_ = nullptr;
  std::atomic<bool> hidden_ = false;
};

}  // namespace pukey::platform
