#pragma once
#include <imgui.h>

#include <string_view>

// What the interface expects from the renderer. The implementation is in the platform layer.
namespace pukey::ui {

struct Picture {
  ImTextureID texture = ImTextureID_Invalid;
  ImVec2 size{};
  explicit operator bool() const { return texture != ImTextureID_Invalid; }
};

enum class Effect { kBackdrop, kLiquid, kBrush, kSway, kGlass, kVeil, kFlame, kLogo, kDecor };
inline constexpr int kEffects = 9;

// Repeats cbuffer Settings from shaders/common.hlsli.
struct EffectSettings {
  ImVec4 accent{1, 1, 1, 1};
  ImVec4 shade{0, 0, 0, 1};
  ImVec2 size{1, 1};
  float time = 0;
  float drunk = 0;
  float amount = 0;
  float heat = 0;
  float frost = 0;
  float mono = 0;
  float haze = 0;
  float style = 0;
  float pattern = 0;
  float flash = 0;
  float wave = 0;
  float sorrow = 0;
  float unit = 1;  // scale of the menu
  float spare = 0;
};
static_assert(sizeof(EffectSettings) == 96);

class Graphics {
 public:
  Graphics() = default;
  virtual ~Graphics() = default;
  Graphics(const Graphics&) = delete;
  Graphics& operator=(const Graphics&) = delete;

  // A picture of the game by asset path. The first call asks the game for it; until the answer the picture is empty.
  [[nodiscard]] virtual Picture picture(std::string_view asset) = 0;
  // The picture has not been asked for or the game has not answered yet. A refusal is an answer too.
  [[nodiscard]] virtual bool is_waiting(std::string_view asset) const = 0;
  // Everything drawn into the list after begin_effect and before end_effect goes through the shader.
  virtual void begin_effect(ImDrawList& draw, Effect effect, const EffectSettings& settings) = 0;
  virtual void end_effect(ImDrawList& draw) = 0;
  // How to show the whole layer of the menu in this frame: opening, swaying, colour of the burning edge.
  virtual void set_layer(const EffectSettings& settings) = 0;
  // The last captured frame of the game stays as the background of the menu, no new ones are taken.
  virtual void hold_scene(bool held) = 0;
};

}  // namespace pukey::ui
