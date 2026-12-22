#pragma once
#include <cstdint>
#include <memory>

namespace pukey::platform {

// A Direct3D 11 texture taken from the game. Holds the resource itself, so the game may unload its asset.
class NativeTexture {
 public:
  NativeTexture() = default;
  // Empty if the address does not hold a D3D11 texture. The reference count is atomic: any thread may call this.
  [[nodiscard]] static NativeTexture retain(std::uintptr_t resource) noexcept;

  explicit operator bool() const noexcept { return texture_ != nullptr; }
  [[nodiscard]] int width() const noexcept { return width_; }
  [[nodiscard]] void* get() const noexcept { return texture_.get(); }  // ID3D11Texture2D*

 private:
  std::shared_ptr<void> texture_;
  int width_ = 0;
};

}  // namespace pukey::platform
