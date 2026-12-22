#include "platform/native_texture.hh"

#include <windows.h>

#include <d3d11.h>

#include "platform/process_memory.hh"

namespace pukey::platform {
namespace {

// A method is called only on an object whose function table lies inside d3d11.dll.
bool is_d3d11_object(std::uintptr_t object) noexcept {
  const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(L"d3d11.dll"));
  if (base == 0) return false;
  const auto dos = read_or<IMAGE_DOS_HEADER>(base, {});
  const auto headers = read_or<IMAGE_NT_HEADERS>(base + static_cast<std::uintptr_t>(dos.e_lfanew), {});
  const auto table = read_or<std::uintptr_t>(object, 0);
  return table >= base && table < base + headers.OptionalHeader.SizeOfImage;
}

}  // namespace

NativeTexture NativeTexture::retain(std::uintptr_t resource) noexcept {
  NativeTexture result;
  if (!is_d3d11_object(resource)) return result;
  ID3D11Texture2D* texture = nullptr;
  if (FAILED(reinterpret_cast<IUnknown*>(resource)->QueryInterface(IID_PPV_ARGS(&texture)))) return result;
  result.texture_ = {texture, [](void* held) { static_cast<ID3D11Texture2D*>(held)->Release(); }};
  D3D11_TEXTURE2D_DESC desc{};
  texture->GetDesc(&desc);
  result.width_ = static_cast<int>(desc.Width);
  return result;
}

}  // namespace pukey::platform
