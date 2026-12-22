#include <cstdint>
#include <vector>

#include "check.hh"
#include "game/bytecode.hh"

using namespace pukey::game;

namespace {

constexpr std::uint64_t kFlag = 0x7FEB12345678;

void append(std::vector<std::uint8_t>& script, std::span<const std::uint8_t> bytes) {
  script.insert(script.end(), bytes.begin(), bytes.end());
}

std::vector<std::uint8_t> sample() {
  std::vector<std::uint8_t> script(12, 0x0B);
  append(script, std::vector<std::uint8_t>{0x07, 1, 2, 3, 4});
  append(script, flag_read(kFlag));                                           // a jump condition: place 17
  append(script, std::vector<std::uint8_t>{0x14, 0x00, 1, 2, 3, 4, 5, 6, 7, 8});
  append(script, flag_read(kFlag));                                           // an assignment: place 36
  append(script, std::vector<std::uint8_t>(12, 0x0B));
  append(script, flag_read(kFlag));                                           // just similar bytes
  return script;
}

void finds_only_statements() {
  const auto script = sample();
  CHECK((find_reads(script, flag_read(kFlag)) == std::vector<std::size_t>{17, 36}));
  CHECK(find_reads(script, flag_read(kFlag + 1)).empty());
  CHECK(find_reads(script, always_true()).empty());
}

void replacement_is_found_in_the_same_places() {
  auto script = sample();
  const auto places = find_reads(script, flag_read(kFlag));
  for (const std::size_t at : places) std::ranges::copy(always_true(), script.begin() + static_cast<std::ptrdiff_t>(at));
  CHECK(find_reads(script, always_true()) == places);
  CHECK(find_reads(script, flag_read(kFlag)).empty());
}

void short_scripts_are_safe() {
  CHECK(find_reads({}, always_true()).empty());
  const std::vector<std::uint8_t> tiny(11, 0x07);
  CHECK(find_reads(tiny, always_true()).empty());
}

}  // namespace

void test_bytecode() {
  finds_only_statements();
  replacement_is_found_in_the_same_places();
  short_scripts_are_safe();
}
