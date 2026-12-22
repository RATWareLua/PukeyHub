#pragma once
#include <filesystem>
#include <string_view>

namespace pukey::platform {

// Documents\PukeyHub: the log, the settings and the save slots.
// Windows may forbid the game to write to Documents, then it is %LOCALAPPDATA%\PukeyHub.
[[nodiscard]] const std::filesystem::path& data_directory();
// The folder where the game keeps GameData.sav.
[[nodiscard]] std::filesystem::path game_save_directory();

// The log, hub.log in the same folder: start, menu commands and errors.
// open_log is called once, before the other threads of the hub exist; close_log right before the DLL unloads.
void open_log();
void log(std::string_view line);
void close_log();

}  // namespace pukey::platform
