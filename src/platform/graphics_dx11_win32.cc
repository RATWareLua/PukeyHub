#include "platform/graphics_dx11.hh"

#include <windows.h>

#include <backends/imgui_impl_dx11.h>

#include <algorithm>
#include <cstring>
#include <random>
#include <utility>
#include <vector>

#include "shaders/backdrop.hh"
#include "shaders/blur.hh"
#include "shaders/brush.hh"
#include "shaders/copy.hh"
#include "shaders/layer.hh"
#include "shaders/liquid.hh"
#include "shaders/screen.hh"
#include "shaders/glass.hh"
#include "shaders/sway.hh"
#include "shaders/veil.hh"
#include "shaders/flame.hh"
#include "shaders/logo.hh"
#include "shaders/decor.hh"
#include "shaders/fields.hh"

namespace pukey::platform {
namespace {

constexpr UINT kBlurScale = 4;
constexpr int kBlurRounds = 2;
constexpr UINT kFieldScale = 3;

// Textures of the game often have no exact format. We take the one without sRGB: ImGui draws colours as they are.
DXGI_FORMAT readable_format(DXGI_FORMAT format) {
  switch (format) {
    case DXGI_FORMAT_BC1_TYPELESS:
    case DXGI_FORMAT_BC1_UNORM_SRGB: return DXGI_FORMAT_BC1_UNORM;
    case DXGI_FORMAT_BC2_TYPELESS:
    case DXGI_FORMAT_BC2_UNORM_SRGB: return DXGI_FORMAT_BC2_UNORM;
    case DXGI_FORMAT_BC3_TYPELESS:
    case DXGI_FORMAT_BC3_UNORM_SRGB: return DXGI_FORMAT_BC3_UNORM;
    case DXGI_FORMAT_R8_TYPELESS: return DXGI_FORMAT_R8_UNORM;
    case DXGI_FORMAT_BC4_TYPELESS: return DXGI_FORMAT_BC4_UNORM;
    case DXGI_FORMAT_BC5_TYPELESS: return DXGI_FORMAT_BC5_UNORM;
    case DXGI_FORMAT_BC7_TYPELESS:
    case DXGI_FORMAT_BC7_UNORM_SRGB: return DXGI_FORMAT_BC7_UNORM;
    case DXGI_FORMAT_B8G8R8A8_TYPELESS:
    case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: return DXGI_FORMAT_B8G8R8A8_UNORM;
    case DXGI_FORMAT_R8G8B8A8_TYPELESS:
    case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM;
    default: return format;
  }
}

}  // namespace

std::unique_ptr<GraphicsDx11> GraphicsDx11::create(ID3D11Device* device, ID3D11DeviceContext* context, Wanted wanted) {
  std::unique_ptr<GraphicsDx11> graphics(new GraphicsDx11(device, context, std::move(wanted)));
  return graphics->create_pipeline() ? std::move(graphics) : nullptr;
}

bool GraphicsDx11::create_pipeline() {
  ComPtr<ID3D11Device1> device1;
  if (FAILED(device_.As(&device1)) || FAILED(context_.As(&context1_))) return false;
  const D3D_FEATURE_LEVEL level = device_->GetFeatureLevel();
  const UINT flags = (device_->GetCreationFlags() & D3D11_CREATE_DEVICE_SINGLETHREADED) != 0
                         ? D3D11_1_CREATE_DEVICE_CONTEXT_STATE_SINGLETHREADED
                         : 0;
  if (FAILED(device1->CreateDeviceContextState(flags, &level, 1, D3D11_SDK_VERSION, __uuidof(ID3D11Device), nullptr,
                                               &own_state_))) {
    return false;
  }
  const auto pixel_shader = [&](const auto& code, ComPtr<ID3D11PixelShader>& shader) {
    return SUCCEEDED(device_->CreatePixelShader(code, sizeof(code), nullptr, &shader));
  };
  if (!pixel_shader(g_backdrop, effects_[0]) || !pixel_shader(g_liquid, effects_[1]) ||
      !pixel_shader(g_brush, effects_[2]) || !pixel_shader(g_sway, effects_[3]) ||
      !pixel_shader(g_glass, effects_[4]) || !pixel_shader(g_veil, effects_[5]) ||
      !pixel_shader(g_flame, effects_[6]) || !pixel_shader(g_logo, effects_[7]) ||
      !pixel_shader(g_decor, effects_[8]) ||
      !pixel_shader(g_fields, fields_shader_) || !pixel_shader(g_blur, blur_shader_) || !pixel_shader(g_layer, layer_shader_) ||
      !pixel_shader(g_copy, copy_shader_) ||
      FAILED(device_->CreateVertexShader(g_screen, sizeof(g_screen), nullptr, &screen_shader_))) {
    return false;
  }
  const D3D11_BUFFER_DESC buffer{sizeof(ui::EffectSettings), D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER,
                                 D3D11_CPU_ACCESS_WRITE, 0, 0};
  D3D11_SAMPLER_DESC sampler{};
  sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
  sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
  sampler.MaxLOD = D3D11_FLOAT32_MAX;
  sampler.MipLODBias = -0.5F;  // a bit sharper than due: the drawings of the game are line art
  if (FAILED(device_->CreateSamplerState(&sampler, &sampler_))) return false;
  sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
  if (FAILED(device_->CreateSamplerState(&sampler, &tiled_sampler_))) return false;
  D3D11_BLEND_DESC blend{};
  auto& target = blend.RenderTarget[0];
  target = {FALSE, D3D11_BLEND_ONE, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE,
            D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD, D3D11_COLOR_WRITE_ENABLE_ALL};
  const bool replaced = SUCCEEDED(device_->CreateBlendState(&blend, &replace_));
  target.BlendEnable = TRUE;
  D3D11_RASTERIZER_DESC raster{};
  raster.FillMode = D3D11_FILL_SOLID;
  raster.CullMode = D3D11_CULL_NONE;
  return replaced && SUCCEEDED(device_->CreateBlendState(&blend, &premultiplied_)) &&
         SUCCEEDED(device_->CreateRasterizerState(&raster, &rasterizer_)) &&
         SUCCEEDED(device_->CreateBuffer(&buffer, nullptr, &settings_)) && create_noise();
}

// Random points for the swirls and the smoke. Reading them is cheaper than computing them in every pixel.
bool GraphicsDx11::create_noise() {
  constexpr UINT kSide = 256;  // the same number is in value_noise of the shaders
  std::minstd_rand random(1);
  std::vector<std::uint8_t> points(std::size_t{kSide} * kSide);
  for (std::uint8_t& point : points) point = static_cast<std::uint8_t>(random() >> 16);
  const D3D11_TEXTURE2D_DESC desc{kSide, kSide, 1, 1, DXGI_FORMAT_R8_UNORM, {1, 0}, D3D11_USAGE_IMMUTABLE,
                                  D3D11_BIND_SHADER_RESOURCE, 0, 0};
  const D3D11_SUBRESOURCE_DATA data{points.data(), kSide, 0};
  ComPtr<ID3D11Texture2D> texture;
  return SUCCEEDED(device_->CreateTexture2D(&desc, &data, &texture)) &&
         SUCCEEDED(device_->CreateShaderResourceView(texture.Get(), nullptr, &noise_));
}

void GraphicsDx11::bind_common() {
  ID3D11SamplerState* const samplers[] = {sampler_.Get(), tiled_sampler_.Get()};
  context_->PSSetSamplers(0, 2, samplers);
  context_->PSSetShaderResources(2, 1, noise_.GetAddressOf());
}

bool GraphicsDx11::create_surface(Surface& surface, UINT width, UINT height, DXGI_FORMAT format) {
  surface = {};
  const D3D11_TEXTURE2D_DESC desc{width, height, 1, 1, format, {1, 0}, D3D11_USAGE_DEFAULT,
                                  D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0};
  surface.size = {static_cast<float>(width), static_cast<float>(height)};
  return SUCCEEDED(device_->CreateTexture2D(&desc, nullptr, &surface.texture)) &&
         SUCCEEDED(device_->CreateRenderTargetView(surface.texture.Get(), nullptr, &surface.target)) &&
         SUCCEEDED(device_->CreateShaderResourceView(surface.texture.Get(), nullptr, &surface.view));
}

bool GraphicsDx11::create_surfaces(const D3D11_TEXTURE2D_DESC& frame) {
  constexpr DXGI_FORMAT kFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
  constexpr DXGI_FORMAT kExact = DXGI_FORMAT_R16G16B16A16_UNORM;  // thin lines are drawn from these fields
  const UINT field_width = std::max(frame.Width / kFieldScale, 1U);
  const UINT field_height = std::max(frame.Height / kFieldScale, 1U);
  const UINT width = std::max(frame.Width / kBlurScale, 1U);
  const UINT height = std::max(frame.Height / kBlurScale, 1U);
  if (!create_surface(frame_copy_, frame.Width, frame.Height, frame.Format) ||
      !create_surface(layer_, frame.Width, frame.Height, kFormat) ||
      !create_surface(fields_[0], field_width, field_height, kExact) ||
      !create_surface(fields_[1], field_width, field_height, kExact)) {
    return false;
  }
  // The frozen frame survives a resize: there is nowhere to get a new one, the game does not draw the scene.
  if (!scene_held_ || !scene_taken_) {
    scene_taken_ = false;
    if (!create_surface(blurred_[0], width, height, kFormat) || !create_surface(blurred_[1], width, height, kFormat)) return false;
  }
  frame_desc_ = frame;
  return true;
}

void GraphicsDx11::enter_own_state() { context1_->SwapDeviceContextState(own_state_.Get(), &game_state_); }

void GraphicsDx11::leave_own_state() {
  context_->ClearState();
  context1_->SwapDeviceContextState(game_state_.Get(), nullptr);
  game_state_.Reset();
}

GraphicsDx11::Artwork GraphicsDx11::shrink(ID3D11ShaderResourceView* source, UINT width, UINT height,
                                           UINT largest_side) {
  D3D11_TEXTURE2D_DESC desc{width, height, 0, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_DEFAULT,
                            D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, D3D11_RESOURCE_MISC_GENERATE_MIPS};
  ComPtr<ID3D11Texture2D> full;
  ComPtr<ID3D11Texture2D> kept;
  ComPtr<ID3D11RenderTargetView> target;
  Artwork result{.size = {static_cast<float>(width), static_cast<float>(height)}, .answered = true};
  ComPtr<ID3D11ShaderResourceView> full_view;
  if (FAILED(device_->CreateTexture2D(&desc, nullptr, &full)) ||
      FAILED(device_->CreateRenderTargetView(full.Get(), nullptr, &target)) ||
      FAILED(device_->CreateShaderResourceView(full.Get(), nullptr, &full_view))) {
    return result;
  }
  context_->OMSetBlendState(replace_.Get(), nullptr, 0xFFFFFFFF);
  draw_screen(copy_shader_.Get(), target.Get(), result.size, source, {});
  context_->OMSetRenderTargets(0, nullptr, nullptr);
  context_->GenerateMips(full_view.Get());
  full->GetDesc(&desc);
  UINT skipped = 0;
  while (std::max(desc.Width, desc.Height) > largest_side && desc.MipLevels > 1) {  // bound: number of levels
    desc.Width = std::max(desc.Width / 2, 1U);
    desc.Height = std::max(desc.Height / 2, 1U);
    --desc.MipLevels;
    ++skipped;
  }
  desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
  desc.MiscFlags = 0;
  if (FAILED(device_->CreateTexture2D(&desc, nullptr, &kept))) return result;
  for (UINT level = 0; level < desc.MipLevels; ++level) {
    context_->CopySubresourceRegion(kept.Get(), level, 0, 0, 0, full.Get(), level + skipped, nullptr);
  }
  (void)device_->CreateShaderResourceView(kept.Get(), nullptr, &result.view);  // no view: the picture stays empty
  return result;
}

void GraphicsDx11::refuse_picture(const std::string& asset) { artworks_[asset].answered = true; }

bool GraphicsDx11::is_waiting(std::string_view asset) const {
  const auto found = artworks_.find(asset);
  return found == artworks_.end() || !found->second.answered;
}

void GraphicsDx11::add_picture(const std::string& asset, ID3D11Texture2D* texture, int largest_side) {
  D3D11_TEXTURE2D_DESC desc{};
  texture->GetDesc(&desc);
  D3D11_SHADER_RESOURCE_VIEW_DESC view{};
  view.Format = readable_format(desc.Format);
  view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
  view.Texture2D.MipLevels = desc.MipLevels;
  refuse_picture(asset);  // if the copy fails, there is nothing more to wait for
  ComPtr<ID3D11ShaderResourceView> source;
  if (FAILED(device_->CreateShaderResourceView(texture, &view, &source))) return;
  enter_own_state();
  artworks_.insert_or_assign(asset, shrink(source.Get(), desc.Width, desc.Height, static_cast<UINT>(largest_side)));
  leave_own_state();
}

ui::Picture GraphicsDx11::picture(std::string_view asset) {
  const auto found = artworks_.find(asset);
  if (found == artworks_.end()) {
    artworks_.emplace(asset, Artwork{});
    wanted_(std::string(asset));
    return {};
  }
  if (found->second.view == nullptr) return {};
  return {static_cast<ImTextureID>(reinterpret_cast<std::uintptr_t>(found->second.view.Get())), found->second.size};
}

void GraphicsDx11::load_settings(const ui::EffectSettings& settings) {
  D3D11_MAPPED_SUBRESOURCE mapped{};
  if (FAILED(context_->Map(settings_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) return;
  std::memcpy(mapped.pData, &settings, sizeof(settings));
  context_->Unmap(settings_.Get(), 0);
  context_->PSSetConstantBuffers(0, 1, settings_.GetAddressOf());
}

void GraphicsDx11::draw_screen(ID3D11PixelShader* shader, ID3D11RenderTargetView* target, ImVec2 size,
                               ID3D11ShaderResourceView* source, const ui::EffectSettings& settings,
                               ID3D11RenderTargetView* second_target) {
  ID3D11ShaderResourceView* const none = nullptr;
  context_->PSSetShaderResources(0, 1, &none);  // the source may have been the target of the previous pass
  ID3D11RenderTargetView* const targets[] = {target, second_target};
  context_->OMSetRenderTargets(second_target == nullptr ? 1 : 2, targets, nullptr);
  const D3D11_VIEWPORT viewport{0, 0, size.x, size.y, 0, 1};
  context_->RSSetViewports(1, &viewport);
  context_->RSSetState(rasterizer_.Get());
  context_->IASetInputLayout(nullptr);
  context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  context_->VSSetShader(screen_shader_.Get(), nullptr, 0);
  context_->PSSetShader(shader, nullptr, 0);
  context_->PSSetShaderResources(0, 1, &source);
  bind_common();
  load_settings(settings);
  context_->Draw(3, 0);
}

void GraphicsDx11::blur_scene(ID3D11Texture2D* frame) {
  context_->CopyResource(frame_copy_.texture.Get(), frame);
  context_->OMSetBlendState(replace_.Get(), nullptr, 0xFFFFFFFF);
  const Surface* source = &frame_copy_;
  for (int round = 0; round < kBlurRounds; ++round) {
    const float step = 1.0F + static_cast<float>(round);
    ui::EffectSettings across{.size = {step / blurred_[0].size.x, 0}};
    draw_screen(blur_shader_.Get(), blurred_[1].target.Get(), blurred_[1].size, source->view.Get(), across);
    ui::EffectSettings down{.size = {0, step / blurred_[0].size.y}};
    draw_screen(blur_shader_.Get(), blurred_[0].target.Get(), blurred_[0].size, blurred_[1].view.Get(), down);
    source = &blurred_[0];
  }
}

void GraphicsDx11::draw_fields() {
  ID3D11ShaderResourceView* const none[2] = {};
  context_->PSSetShaderResources(3, 2, none);  // they were read in the previous frame
  context_->OMSetBlendState(replace_.Get(), nullptr, 0xFFFFFFFF);
  draw_screen(fields_shader_.Get(), fields_[0].target.Get(), fields_[0].size, nullptr, backdrop_look_, fields_[1].target.Get());
}

bool GraphicsDx11::begin_frame(ID3D11Texture2D* frame) {
  D3D11_TEXTURE2D_DESC desc{};
  frame->GetDesc(&desc);
  const bool same = desc.Width == frame_desc_.Width && desc.Height == frame_desc_.Height && desc.Format == frame_desc_.Format;
  if (!same && !create_surfaces(desc)) return false;
  enter_own_state();
  if (std::exchange(scene_wanted_, false)) {
    if (!scene_held_ || !scene_taken_) blur_scene(frame);
    scene_taken_ = true;
    draw_fields();
  }
  return true;
}

void GraphicsDx11::end_frame(ID3D11RenderTargetView* target, ImDrawData* menu) {
  if (menu->TotalVtxCount > 0) {
    constexpr float kClear[4] = {};
    ID3D11ShaderResourceView* const none[2] = {};
    context_->PSSetShaderResources(0, 2, none);
    context_->OMSetRenderTargets(1, layer_.target.GetAddressOf(), nullptr);
    context_->ClearRenderTargetView(layer_.target.Get(), kClear);
    ImGui_ImplDX11_RenderDrawData(menu);
    context_->OMSetBlendState(premultiplied_.Get(), nullptr, 0xFFFFFFFF);
    layer_look_.size = layer_.size;
    draw_screen(layer_shader_.Get(), target, layer_.size, layer_.view.Get(), layer_look_);
  }
  leave_own_state();
}

void GraphicsDx11::apply_effect(const ImDrawList*, const ImDrawCmd* command) {
  const EffectCall& call = *static_cast<const EffectCall*>(command->UserCallbackData);
  GraphicsDx11& self = *call.self;
  self.context_->PSSetShader(self.effects_[static_cast<std::size_t>(call.effect)].Get(), nullptr, 0);
  self.context_->PSSetShaderResources(1, 1, self.blurred_[0].view.GetAddressOf());
  ID3D11ShaderResourceView* const fields[] = {self.fields_[0].view.Get(), self.fields_[1].view.Get()};
  self.context_->PSSetShaderResources(3, 2, fields);
  self.bind_common();
  self.load_settings(call.settings);
}

void GraphicsDx11::begin_effect(ImDrawList& draw, ui::Effect effect, const ui::EffectSettings& settings) {
  if (effect == ui::Effect::kBackdrop) {
    scene_wanted_ = true;
    backdrop_look_ = settings;
  }
  EffectCall call{this, effect, settings};
  draw.AddCallback(apply_effect, &call, sizeof(call));
}

void GraphicsDx11::end_effect(ImDrawList& draw) {
  draw.AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
  draw.AddCallback(use_smooth_sampler, this);
}

// The filter of ImGui sees only the largest level of a picture, and a reduced picture shimmers.
void GraphicsDx11::use_smooth_sampler(const ImDrawList*, const ImDrawCmd* command) {
  const auto& graphics = *static_cast<const GraphicsDx11*>(command->UserCallbackData);
  graphics.context_->PSSetSamplers(0, 1, graphics.sampler_.GetAddressOf());
}

void GraphicsDx11::set_layer(const ui::EffectSettings& settings) {
  layer_look_ = settings;
  ImGui::GetBackgroundDrawList()->AddCallback(use_smooth_sampler, this);  // this list is drawn first
}

}  // namespace pukey::platform
