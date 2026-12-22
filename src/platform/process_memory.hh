#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <type_traits>

namespace pukey::platform {

struct ModuleInfo {
  std::uintptr_t base = 0;
  std::uint32_t image_size = 0;
  std::uint32_t timestamp = 0;
};

[[nodiscard]] ModuleInfo main_module() noexcept;

// Direct reading without system calls. Rejects null and obviously foreign addresses, but not dangling ones:
// call it from the game thread only and only for objects checked with engine::is_alive.
[[nodiscard]] bool read_bytes(std::uintptr_t address, void* out, std::size_t size) noexcept;

template <typename T>
[[nodiscard]] std::optional<T> read(std::uintptr_t address) noexcept {
  static_assert(std::is_trivially_copyable_v<T>);
  T value{};
  if (!read_bytes(address, &value, sizeof(T))) return std::nullopt;
  return value;
}

template <typename T>
[[nodiscard]] T read_or(std::uintptr_t address, T fallback) noexcept {
  return read<T>(address).value_or(fallback);
}

}  // namespace pukey::platform
