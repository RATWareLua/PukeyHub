#pragma once
#include <filesystem>

#include "ui/preferences.hh"

namespace pukey::app {

// Settings of the hub on the disk: lines "name=value". Unknown and broken lines are skipped, what they were about
// stays as in defaults.
[[nodiscard]] ui::Preferences load_preferences(const std::filesystem::path& file, const ui::Preferences& defaults = {});
[[nodiscard]] bool save_preferences(const std::filesystem::path& file, const ui::Preferences& preferences);

}  // namespace pukey::app
