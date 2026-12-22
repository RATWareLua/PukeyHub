#pragma once
#include <functional>
#include <optional>
#include <string>
#include <utility>

#include "platform/native_texture.hh"
#include "ui/graphics.hh"

namespace pukey::platform {

// Draws ImGui over the frame of the game (DirectX 11).
class Overlay {
 public:
  struct Callbacks {
    std::function<void()> on_setup;  // once after the ImGui context is created: fonts, style
    std::function<void()> on_frame;  // every frame, before drawing
    std::function<void(ui::Graphics&)> on_draw;  // inside an ImGui frame
    std::function<void(int key)> on_key;         // a key was pressed in the open menu; before on_draw
    std::function<void(std::string asset)> on_picture_wanted;
    std::function<std::optional<std::pair<std::string, NativeTexture>>()> next_picture;  // an empty one: the game refused
  };

  Overlay() = default;
  ~Overlay() { stop(); }
  Overlay(const Overlay&) = delete;
  Overlay& operator=(const Overlay&) = delete;

  // An empty string is success, otherwise the reason of the failure.
  [[nodiscard]] std::string start(void* window, Callbacks callbacks);
  void stop();
  // Returns true if the menu has taken the input.
  bool handle_input(unsigned message, unsigned long long w, long long l);
  [[nodiscard]] static bool is_menu_open() noexcept;
  // The virtual key that opens and closes the menu; 0: none. For on_draw.
  static void set_menu_key(int key) noexcept;
  // Before unloading: closes the menu and gives the game its cursor back. Game thread only.
  void return_mouse();

 private:
  bool running_ = false;
};

}  // namespace pukey::platform
