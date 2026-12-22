#pragma once
#include <functional>

namespace pukey::platform {

// Replaces the window procedure of the game. The message loop runs in the game thread between frames,
// so on_game_tick may safely call functions of the engine.
class GameWindow {
 public:
  using Tick = std::function<void()>;
  using Input = std::function<bool(unsigned message, unsigned long long w, long long l)>;

  GameWindow() = default;
  ~GameWindow() { detach(); }
  GameWindow(const GameWindow&) = delete;
  GameWindow& operator=(const GameWindow&) = delete;

  // Whether the game has opened its window.
  [[nodiscard]] static bool exists() noexcept;
  // on_input returns true if the message must not reach the game.
  [[nodiscard]] bool attach(Tick on_game_tick, Input on_input);
  void detach();
  void request_tick() noexcept;
  [[nodiscard]] void* handle() const noexcept { return window_; }

 private:
  void* window_ = nullptr;
};

}  // namespace pukey::platform
