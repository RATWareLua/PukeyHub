#include "platform/log.hh"

#include <windows.h>

#include <shlobj.h>

#include <atomic>
#include <format>
#include <string>

#include "platform/system_library.hh"

namespace pukey::platform {
namespace {

std::filesystem::path known_folder(const KNOWNFOLDERID& id) {
  const auto find_folder = system_function<decltype(&SHGetKnownFolderPath)>(L"shell32.dll", "SHGetKnownFolderPath");
  const auto free_memory = system_function<decltype(&CoTaskMemFree)>(L"ole32.dll", "CoTaskMemFree");
  if (find_folder == nullptr || free_memory == nullptr) return {};
  PWSTR raw = nullptr;
  std::filesystem::path result;
  if (SUCCEEDED(find_folder(id, 0, nullptr, &raw))) result = raw;
  free_memory(raw);
  return result;
}

// Creates the folder of the hub. false: it cannot be written to.
bool prepare_folder(const std::filesystem::path& folder) {
  std::error_code error;
  std::filesystem::create_directories(folder, error);
  if (error) return false;
  const HANDLE probe = CreateFileW((folder / "hub.log").c_str(), FILE_APPEND_DATA,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL, nullptr);
  if (probe == INVALID_HANDLE_VALUE) return false;
  CloseHandle(probe);
  return true;
}

// All threads of the hub write, and the file is opened before they appear.
std::atomic<HANDLE> g_file = nullptr;

}  // namespace

const std::filesystem::path& data_directory() {
  static const std::filesystem::path directory = [] {
    const std::filesystem::path documents = known_folder(FOLDERID_Documents);
    if (!documents.empty() && prepare_folder(documents / "PukeyHub")) return documents / "PukeyHub";
    std::filesystem::path spare = known_folder(FOLDERID_LocalAppData) / "PukeyHub";
    (void)prepare_folder(spare);  // a failure will show at the first write
    return spare;
  }();
  return directory;
}

std::filesystem::path game_save_directory() {
  return known_folder(FOLDERID_LocalAppDataLow) / "AllianceArts" / "PUKEY_GODDESS_SHOT_TRICK";
}

void open_log() {
  const HANDLE file = CreateFileW((data_directory() / "hub.log").c_str(), FILE_APPEND_DATA,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
  g_file = file == INVALID_HANDLE_VALUE ? nullptr : file;
}

void log(std::string_view line) {
  const HANDLE file = g_file;
  if (file == nullptr) return;
  SYSTEMTIME now{};
  GetLocalTime(&now);
  const std::string text = std::format("{:04}-{:02}-{:02} {:02}:{:02}:{:02}.{:03} {}\n", now.wYear, now.wMonth, now.wDay,
                                       now.wHour, now.wMinute, now.wSecond, now.wMilliseconds, line);
  // Appending with one WriteFile is atomic: lines of different threads do not mix even without a lock.
  DWORD written = 0;
  WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
}

void close_log() {
  if (const HANDLE file = g_file.exchange(nullptr); file != nullptr) CloseHandle(file);
}

}  // namespace pukey::platform
