#include "platform/unicode.hh"

#include <windows.h>

namespace pukey::platform {

std::string to_utf8(std::wstring_view wide) {
  const int source = static_cast<int>(wide.size());
  const int size = WideCharToMultiByte(CP_UTF8, 0, wide.data(), source, nullptr, 0, nullptr, nullptr);
  std::string result(static_cast<std::size_t>(size), '\0');
  WideCharToMultiByte(CP_UTF8, 0, wide.data(), source, result.data(), size, nullptr, nullptr);
  return result;
}

std::wstring to_wide(std::string_view utf8) {
  const int source = static_cast<int>(utf8.size());
  const int size = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), source, nullptr, 0);
  std::wstring result(static_cast<std::size_t>(size), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, utf8.data(), source, result.data(), size);
  return result;
}

}  // namespace pukey::platform
