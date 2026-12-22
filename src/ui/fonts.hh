#pragma once
#include <cstdint>
#include <span>

namespace pukey::ui {

// The typefaces the game itself uses for Cyrillic: Oswald for text, Noto Serif Black for headings.
[[nodiscard]] std::span<const std::uint32_t> body_font();
[[nodiscard]] std::span<const std::uint32_t> heading_font();

}  // namespace pukey::ui
