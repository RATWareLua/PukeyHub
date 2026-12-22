#pragma once
#include <string>
#include <string_view>

namespace pukey::platform {

[[nodiscard]] std::string to_utf8(std::wstring_view wide);
[[nodiscard]] std::wstring to_wide(std::string_view utf8);

}  // namespace pukey::platform
