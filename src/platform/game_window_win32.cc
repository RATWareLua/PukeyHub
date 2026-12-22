#include "platform/game_window.hh"

#include <windows.h>

#include <array>
#include <atomic>
#include <string_view>
#include <utility>

namespace pukey::platform {
namespace {

constexpr UINT kTickMessage = WM_APP + 0x2A1;
constexpr UINT kDetachMessage = WM_APP + 0x2A2;

// A window procedure is a plain function without a context, so its state lives at file level.
struct Hooked {
  WNDPROC original = nullptr;
  GameWindow::Tick tick;
  GameWindow::Input input;
  std::atomic<bool> tick_pending = false;
};
Hooked g_hooked;

LRESULT CALLBACK window_procedure(HWND window, UINT message, WPARAM w, LPARAM l) {
  const WNDPROC original = g_hooked.original;
  if (message == kTickMessage) {
    g_hooked.tick();
    g_hooked.tick_pending = false;
    return 0;
  }
  if (message == kDetachMessage) {
    SetWindowLongPtrW(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(original));
    return 1;
  }
  if (g_hooked.input(message, w, l)) return message == WM_INPUT ? DefWindowProcW(window, message, w, l) : 1;
  return CallWindowProcW(original, window, message, w, l);
}

HWND find_game_window() noexcept {
  constexpr int kMaxWindows = 4096;
  HWND window = nullptr;
  for (int i = 0; i < kMaxWindows; ++i) {
    window = FindWindowExW(nullptr, window, L"UnrealWindow", nullptr);
    if (window == nullptr) return nullptr;
    DWORD process = 0;
    GetWindowThreadProcessId(window, &process);
    if (process == GetCurrentProcessId() && IsWindowVisible(window) != 0) return window;
  }
  return nullptr;
}

}  // namespace

bool GameWindow::exists() noexcept { return find_game_window() != nullptr; }

bool GameWindow::attach(Tick on_game_tick, Input on_input) {
  const HWND window = find_game_window();
  if (window == nullptr) return false;
  g_hooked.tick = std::move(on_game_tick);
  g_hooked.input = std::move(on_input);
  g_hooked.tick_pending = false;
  g_hooked.original = reinterpret_cast<WNDPROC>(GetWindowLongPtrW(window, GWLP_WNDPROC));
  SetWindowLongPtrW(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&window_procedure));
  window_ = window;
  return true;
}

void GameWindow::detach() {
  if (window_ == nullptr) return;
  // The game thread itself puts the procedure back: once it has answered, it is surely out of our code.
  DWORD_PTR ignored = 0;
  constexpr UINT kTimeoutMs = 5000;
  SendMessageTimeoutW(static_cast<HWND>(window_), kDetachMessage, 0, 0, SMTO_NORMAL, kTimeoutMs, &ignored);
  window_ = nullptr;
}

void GameWindow::request_tick() noexcept {
  if (window_ == nullptr || g_hooked.tick_pending.exchange(true)) return;
  if (PostMessageW(static_cast<HWND>(window_), kTickMessage, 0, 0) == 0) g_hooked.tick_pending = false;
}

}  // namespace pukey::platform
