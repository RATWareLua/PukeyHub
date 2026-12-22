#pragma once

namespace pukey::platform {

// A function of a system DLL found at run time. A manual mapper does not have to load libraries from the
// import table, so it lists only kernel32 and user32: a process with a window always has them.
// Returns nullptr if there is no such library or function. The DLL stays loaded until the process ends.
[[nodiscard]] void* find_system_function(const wchar_t* library, const char* name) noexcept;

template <typename Function>
[[nodiscard]] Function system_function(const wchar_t* library, const char* name) noexcept {
  return reinterpret_cast<Function>(find_system_function(library, name));
}

}  // namespace pukey::platform
