#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

// Parses Blueprint bytecode just enough to replace the reading of one flag.
namespace pukey::game {

using FlagRead = std::array<std::uint8_t, 9>;

// Reading a field of an object: the opcode and the address of the field description.
[[nodiscard]] FlagRead flag_read(std::uint64_t property);
// The constant "true" of the same length: the rest is filled with empty instructions.
[[nodiscard]] FlagRead always_true();
// The places where the flag is read as a jump condition or stored in a local variable.
// The same bytes that happen to occur inside other data are not listed.
[[nodiscard]] std::vector<std::size_t> find_reads(std::span<const std::uint8_t> script, const FlagRead& read);

}  // namespace pukey::game
