#include "game/bytecode.hh"

#include <algorithm>

namespace pukey::game {
namespace {

constexpr std::uint8_t kLocalVariable = 0x00;
constexpr std::uint8_t kInstanceVariable = 0x01;
constexpr std::uint8_t kJumpIfNot = 0x07;
constexpr std::uint8_t kNothing = 0x0B;
constexpr std::uint8_t kLetBool = 0x14;
constexpr std::uint8_t kTrue = 0x27;

constexpr std::size_t kJumpHeader = 5;   // opcode and jump address
constexpr std::size_t kLetHeader = 10;   // opcode and local variable

}  // namespace

FlagRead flag_read(std::uint64_t property) {
  FlagRead result{kInstanceVariable};
  for (std::size_t i = 1; i < result.size(); ++i) result[i] = static_cast<std::uint8_t>(property >> (8 * (i - 1)));
  return result;
}

FlagRead always_true() {
  FlagRead result;
  result.fill(kNothing);
  result[0] = kTrue;
  return result;
}

std::vector<std::size_t> find_reads(std::span<const std::uint8_t> script, const FlagRead& read) {
  std::vector<std::size_t> found;
  for (std::size_t at = kLetHeader; at + read.size() <= script.size(); ++at) {
    const bool jump = script[at - kJumpHeader] == kJumpIfNot;
    const bool assignment = script[at - kLetHeader] == kLetBool && script[at - kLetHeader + 1] == kLocalVariable;
    if ((jump || assignment) && std::ranges::equal(script.subspan(at, read.size()), read)) found.push_back(at);
  }
  return found;
}

}  // namespace pukey::game
