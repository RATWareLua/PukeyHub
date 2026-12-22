#pragma once
#include <d3d11_1.h>
#include <wrl/client.h>

#include <array>
#include <functional>
#include <map>
#include <memory>
#include <string>

#include "ui/graphics.hh"

namespace pukey::platform {

// Draws the menu into a layer of its own and puts it over the game frame with a shader. Render thread only.
class GraphicsDx11 final : public ui::Graphics {
 public:
  using Wanted = std::function<void(std::string asset)>;

  // nullptr: the device refused to create the shaders or a state.
  [[nodiscard]] static std::unique_ptr<GraphicsDx11> create(ID3D11Device* device, ID3D11DeviceContext* context,
                                                            Wanted wanted);

  // Takes a copy of a game texture, at most largest_side big, with smaller levels: small pictures do not shimmer.
  void add_picture(const std::string& asset, ID3D11Texture2D* texture, int largest_side);
  // The game did not give the picture and never will.
  void refuse_picture(const std::string& asset);
  // ImGui draws between begin_frame and end_frame. false: skip the frame.
  [[nodiscard]] bool begin_frame(ID3D11Texture2D* frame);
  void end_frame(ID3D11RenderTargetView* target, ImDrawData* menu);

  [[nodiscard]] ui::Picture picture(std::string_view asset) override;
  [[nodiscard]] bool is_waiting(std::string_view asset) const override;
  void begin_effect(ImDrawList& draw, ui::Effect effect, const ui::EffectSettings& settings) override;
  void end_effect(ImDrawList& draw) override;
  void set_layer(const ui::EffectSettings& settings) override;
  void hold_scene(bool held) override { scene_held_ = held; }

 private:
  template <typename T>
  using ComPtr = Microsoft::WRL::ComPtr<T>;

  struct Surface {
    ComPtr<ID3D11Texture2D> texture;
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11ShaderResourceView> view;
    ImVec2 size{};
  };
  struct Artwork {
    ComPtr<ID3D11ShaderResourceView> view;
    ImVec2 size{};
    bool answered = false;
  };
  struct EffectCall {
    GraphicsDx11* self;
    ui::Effect effect;
    ui::EffectSettings settings;
  };

  GraphicsDx11(ID3D11Device* device, ID3D11DeviceContext* context, Wanted wanted)
      : device_(device), context_(context), wanted_(std::move(wanted)) {}
  [[nodiscard]] bool create_pipeline();
  [[nodiscard]] bool create_noise();
  [[nodiscard]] bool create_surfaces(const D3D11_TEXTURE2D_DESC& frame);
  [[nodiscard]] bool create_surface(Surface& surface, UINT width, UINT height, DXGI_FORMAT format);
  void blur_scene(ID3D11Texture2D* frame);
  void draw_fields();
  void enter_own_state();
  void leave_own_state();
  [[nodiscard]] Artwork shrink(ID3D11ShaderResourceView* source, UINT width, UINT height, UINT largest_side);
  void bind_common();
  void load_settings(const ui::EffectSettings& settings);
  void draw_screen(ID3D11PixelShader* shader, ID3D11RenderTargetView* target, ImVec2 size,
                   ID3D11ShaderResourceView* source, const ui::EffectSettings& settings,
                   ID3D11RenderTargetView* second_target = nullptr);
  static void use_smooth_sampler(const ImDrawList* list, const ImDrawCmd* command);
  static void apply_effect(const ImDrawList* list, const ImDrawCmd* command);

  ComPtr<ID3D11Device> device_;
  ComPtr<ID3D11DeviceContext> context_;
  ComPtr<ID3D11DeviceContext1> context1_;
  ComPtr<ID3DDeviceContextState> own_state_;   // the game caches its pipeline state and expects no changes from outside
  ComPtr<ID3DDeviceContextState> game_state_;  // what the game had while we draw
  std::array<ComPtr<ID3D11PixelShader>, ui::kEffects> effects_;
  ComPtr<ID3D11VertexShader> screen_shader_;
  ComPtr<ID3D11PixelShader> fields_shader_;
  ComPtr<ID3D11PixelShader> blur_shader_;
  ComPtr<ID3D11PixelShader> layer_shader_;
  ComPtr<ID3D11PixelShader> copy_shader_;
  ComPtr<ID3D11Buffer> settings_;
  ComPtr<ID3D11SamplerState> sampler_;
  ComPtr<ID3D11SamplerState> tiled_sampler_;
  ComPtr<ID3D11ShaderResourceView> noise_;
  ComPtr<ID3D11BlendState> replace_;
  ComPtr<ID3D11BlendState> premultiplied_;
  ComPtr<ID3D11RasterizerState> rasterizer_;

  D3D11_TEXTURE2D_DESC frame_desc_{};
  Surface frame_copy_;
  Surface layer_;
  std::array<Surface, 2> blurred_;
  std::array<Surface, 2> fields_;  // noise for the background and the smoke, see fields.hlsl
  bool scene_wanted_ = false;      // this frame has a background: it needs the blurred game and the noise fields
  bool scene_held_ = false;
  bool scene_taken_ = false;       // the blurred frame of the game has been taken
  ui::EffectSettings backdrop_look_;
  ui::EffectSettings layer_look_;
  std::map<std::string, Artwork, std::less<>> artworks_;
  Wanted wanted_;
};

}  // namespace pukey::platform
