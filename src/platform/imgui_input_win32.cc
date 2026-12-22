#include "platform/imgui_input.hh"

#include <windows.h>
#include <windowsx.h>

#include <imgui.h>

namespace pukey::platform {
namespace {

ImGuiKey to_key(int code) {
  switch (code) {
    case VK_BACK: return ImGuiKey_Backspace;
    case VK_DELETE: return ImGuiKey_Delete;
    case VK_RETURN: return ImGuiKey_Enter;
    case VK_ESCAPE: return ImGuiKey_Escape;
    case VK_LEFT: return ImGuiKey_LeftArrow;
    case VK_RIGHT: return ImGuiKey_RightArrow;
    case VK_HOME: return ImGuiKey_Home;
    case VK_END: return ImGuiKey_End;
    case VK_CONTROL: return ImGuiMod_Ctrl;
    case VK_SHIFT: return ImGuiMod_Shift;
    case 'A': return ImGuiKey_A;
    default: return ImGuiKey_None;
  }
}

InputEvent button(int index, bool down, long long l) {
  return {InputEvent::Kind::kButton, static_cast<float>(GET_X_LPARAM(l)), static_cast<float>(GET_Y_LPARAM(l)), index,
          down};
}

}  // namespace

void push_input(InputQueue& queue, unsigned message, unsigned long long w, long long l) {
  using Kind = InputEvent::Kind;
  switch (message) {
    case WM_MOUSEMOVE:
      queue.push({Kind::kMove, static_cast<float>(GET_X_LPARAM(l)), static_cast<float>(GET_Y_LPARAM(l))});
      break;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK: queue.push(button(0, true, l)); break;
    case WM_LBUTTONUP: queue.push(button(0, false, l)); break;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK: queue.push(button(1, true, l)); break;
    case WM_RBUTTONUP: queue.push(button(1, false, l)); break;
    case WM_MOUSEWHEEL:
      queue.push({Kind::kWheel, 0, static_cast<float>(GET_WHEEL_DELTA_WPARAM(w)) / static_cast<float>(WHEEL_DELTA)});
      break;
    case WM_KEYDOWN:
    case WM_KEYUP: queue.push({Kind::kKey, 0, 0, static_cast<int>(w), message == WM_KEYDOWN}); break;
    case WM_CHAR: queue.push({Kind::kCharacter, 0, 0, static_cast<int>(w)}); break;
    default: break;
  }
}

void feed_input(InputQueue& queue, ImGuiIO& io, const std::function<void(int)>& on_key) {
  constexpr int kMaxPerFrame = 512;
  for (int i = 0; i < kMaxPerFrame; ++i) {
    const auto event = queue.pop();
    if (!event) return;
    switch (event->kind) {
      case InputEvent::Kind::kMove: io.AddMousePosEvent(event->x, event->y); break;
      case InputEvent::Kind::kButton:
        io.AddMousePosEvent(event->x, event->y);
        io.AddMouseButtonEvent(event->code, event->down);
        break;
      case InputEvent::Kind::kWheel: io.AddMouseWheelEvent(0, event->y); break;
      case InputEvent::Kind::kKey:
        if (const ImGuiKey key = to_key(event->code); key != ImGuiKey_None) io.AddKeyEvent(key, event->down);
        if (event->down) on_key(event->code);
        break;
      case InputEvent::Kind::kCharacter: io.AddInputCharacterUTF16(static_cast<ImWchar16>(event->code)); break;
    }
  }
}

}  // namespace pukey::platform
