#pragma once
#include <functional>

#include "util/spsc_queue.hh"

struct ImGuiIO;

namespace pukey::platform {

struct InputEvent {
  enum class Kind { kMove, kButton, kWheel, kKey, kCharacter };
  Kind kind = Kind::kMove;
  float x = 0;
  float y = 0;
  int code = 0;  // mouse button, virtual key or a UTF-16 character
  bool down = false;
};
using InputQueue = util::SpscQueue<InputEvent, 512>;

// Game thread: window message to event. Replaces the Win32 backend of ImGui, which needs
// SetCapture and polls the focus and the window size every frame.
void push_input(InputQueue& queue, unsigned message, unsigned long long w, long long l);
// Render thread: events to ImGui. on_key gets the virtual key of every key pressed.
void feed_input(InputQueue& queue, ImGuiIO& io, const std::function<void(int)>& on_key);

}  // namespace pukey::platform
