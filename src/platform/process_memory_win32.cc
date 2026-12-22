#include "platform/process_memory.hh"

#include <windows.h>

#include <cstring>

namespace pukey::platform {

ModuleInfo main_module() noexcept {
  const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
  const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
  const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + static_cast<std::uint32_t>(dos->e_lfanew));
  return {base, nt->OptionalHeader.SizeOfImage, nt->FileHeader.TimeDateStamp};
}

bool read_bytes(std::uintptr_t address, void* out, std::size_t size) noexcept {
  constexpr std::uintptr_t kLowest = 0x10000;
  constexpr std::uintptr_t kHighest = 0x7FFF'FFFE'FFFF;
  if (address < kLowest || address > kHighest - size) return false;
  std::memcpy(out, reinterpret_cast<const void*>(address), size);
  return true;
}

}  // namespace pukey::platform
