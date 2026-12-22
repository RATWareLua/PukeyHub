#include "game/glass_patch.hh"

#include <algorithm>
#include <cstdint>
#include <span>

#include "engine/call.hh"
#include "engine/layout.hh"
#include "game/bytecode.hh"
#include "game/state.hh"
#include "platform/log.hh"
#include "platform/process_memory.hh"

namespace pukey::game {
namespace {

using engine::Address;

constexpr std::size_t kExpectedReads = 3;
constexpr std::int32_t kMaxScript = 64 * 1024;

std::span<std::uint8_t> script_of(Address function) {
  const auto view = platform::read_or<engine::ArrayView>(function + engine::layout::kFunctionScript, {});
  if (view.data == 0 || view.count <= 0 || view.count > kMaxScript) return {};
  return {reinterpret_cast<std::uint8_t*>(view.data), static_cast<std::size_t>(view.count)};
}

void redraw(Address glass) { engine::Call(glass, "Update Text").run(); }

FlagRead opened_flag(Address function) {
  const auto property = engine::find_property(engine::outer_of(function), "bIsOpenedToPlayer");
  return flag_read(property ? property->address : 0);
}

}  // namespace

bool GlassPatch::install(Address function) {
  const auto script = script_of(function);
  places_ = find_reads(script, opened_flag(function));
  function_ = engine::handle_of(function);
  if (places_.empty() && find_reads(script, always_true()).size() == kExpectedReads) return true;  // already patched
  if (places_.size() != kExpectedReads) {
    places_.clear();
    platform::log("glasses: the label function has changed, the cheat stays off");
    return false;
  }
  for (const std::size_t at : places_) std::ranges::copy(always_true(), script.begin() + static_cast<std::ptrdiff_t>(at));
  return true;
}

void GlassPatch::keep(const std::vector<Address>& glasses) {
  constexpr int kSettleTicks = 8;  // a glass that has just been put down is still fading in
  if (glasses.empty()) {
    ages_.clear();
    return;
  }
  const Address function = engine::find_function(engine::class_of(glasses.front()), "Update Text V2");
  if (function == 0) return;
  const bool known = function_.object == function && engine::is_alive(function_);
  if (!known && !install(function)) return;
  std::erase_if(ages_, [&](const auto& entry) { return !contains(glasses, entry.first); });
  for (const Address glass : glasses) {
    if (++ages_[glass] >= kSettleTicks) redraw(glass);
  }
}

void GlassPatch::undo(const std::vector<Address>& glasses) {
  if (engine::is_alive(function_)) {
    const auto script = script_of(function_.object);
    const FlagRead original = opened_flag(function_.object);
    for (const std::size_t at : places_) {
      if (at + original.size() <= script.size()) {
        std::ranges::copy(original, script.begin() + static_cast<std::ptrdiff_t>(at));
      }
    }
    for (const Address glass : glasses) redraw(glass);
  }
  function_ = {};
  places_.clear();
  ages_.clear();
}

}  // namespace pukey::game
