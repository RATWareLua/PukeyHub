#include "game/checkpoint.hh"

#include <format>

namespace pukey::game {

std::string script_path(std::string_view script) {
  constexpr std::string_view kRoot = "/Game/Bacchus/EventScript";
  constexpr std::string_view kPrefix = "CS_";
  if (!script.starts_with("CS_EVENT_")) return std::format("{0}/Search/{1}.{1}", kRoot, script);
  const std::string_view folder = script.substr(kPrefix.size(), script.rfind('_') - kPrefix.size());
  return std::format("{0}/Event/{1}/{2}.{2}", kRoot, folder, script);
}

}  // namespace pukey::game
