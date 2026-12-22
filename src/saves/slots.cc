#include "saves/slots.hh"

#include <algorithm>
#include <ctime>
#include <format>
#include <system_error>

#include "platform/unicode.hh"

namespace pukey::saves {
namespace {

namespace fs = std::filesystem;
using i18n::Problem;

constexpr std::string_view kFile = "GameData.sav";

fs::path from_utf8(std::string_view text) { return platform::to_wide(text); }
std::string to_utf8(const fs::path& path) { return platform::to_utf8(path.wstring()); }

std::string code_of(const std::error_code& error) { return std::format("{}", error.value()); }

// Copies through a temporary file: a failure halfway does not spoil the previous one.
Problem copy_whole(const fs::path& from, const fs::path& to) {
  std::error_code error;
  fs::path temporary = to;
  temporary += ".tmp";
  fs::copy_file(from, temporary, fs::copy_options::overwrite_existing, error);
  if (!error) fs::rename(temporary, to, error);
  if (error) return {"problem.copy_save", code_of(error)};
  return {};
}

std::string local_time(fs::file_time_type time) {
  constexpr long long kTicksPerSecond = 10'000'000;      // file_clock of MSVC ticks every 100 ns
  constexpr long long kEpochDifference = 11'644'473'600;  // seconds from 1601 to 1970
  const std::time_t seconds = time.time_since_epoch().count() / kTicksPerSecond - kEpochDifference;
  std::tm parts{};
  if (localtime_s(&parts, &seconds) != 0) return {};
  return std::format("{:02}.{:02} {:02}:{:02}", parts.tm_mday, parts.tm_mon + 1, parts.tm_hour, parts.tm_min);
}

}  // namespace

std::string clean_name(std::string_view text) {
  constexpr std::size_t kMaxLength = 60;
  std::wstring wide = platform::to_wide(text);
  constexpr std::wstring_view kForbidden = L"<>:\"/\\|?*";
  std::erase_if(wide, [&](wchar_t c) { return c < 32 || kForbidden.find(c) != std::wstring_view::npos; });
  if (wide.size() > kMaxLength) wide.resize(kMaxLength);
  while (!wide.empty() && (wide.back() == L' ' || wide.back() == L'.')) wide.pop_back();
  while (!wide.empty() && wide.front() == L' ') wide.erase(wide.begin());
  return platform::to_utf8(wide);
}

SlotStore::SlotStore(fs::path game_directory, fs::path store_directory)
    : game_(std::move(game_directory)), store_(std::move(store_directory)) {}

std::vector<Slot> SlotStore::list() const {
  struct Entry {
    Slot slot;
    fs::file_time_type time;
  };
  std::vector<Entry> entries;
  std::error_code error;
  for (fs::directory_iterator it(store_, error), end; !error && it != end; it.increment(error)) {
    std::error_code missing;
    const auto time = fs::last_write_time(it->path() / kFile, missing);
    if (!missing) entries.push_back({{to_utf8(it->path().filename()), local_time(time)}, time});
  }
  std::ranges::sort(entries, std::ranges::greater{}, &Entry::time);
  std::vector<Slot> slots;
  for (Entry& entry : entries) slots.push_back(std::move(entry.slot));
  return slots;
}

Problem SlotStore::save(std::string_view name) const {
  const std::string clean = clean_name(name);
  if (clean.empty()) return {"problem.slot_name"};
  const fs::path folder = store_ / from_utf8(clean);
  std::error_code error;
  fs::create_directories(folder, error);
  if (error) return {"problem.slot_folder", code_of(error)};
  if (Problem problem = copy_whole(game_ / kFile, folder / kFile)) return problem;
  fs::last_write_time(folder / kFile, fs::file_time_type::clock::now(), error);
  return {};
}

Problem SlotStore::save_numbered(std::string_view title) const {
  constexpr int kMaxCopies = 999;
  for (int number = 1; number <= kMaxCopies; ++number) {
    const std::string name = std::format("{} {}", title, number);
    std::error_code error;
    if (!fs::exists(store_ / from_utf8(clean_name(name)), error) && !error) return save(name);
  }
  return {"problem.slot_many"};
}

Problem SlotStore::restore(std::string_view name, std::string_view backup) const {
  const std::string clean = clean_name(name);
  const fs::path source = store_ / from_utf8(clean) / kFile;
  std::error_code error;
  if (!fs::is_regular_file(source, error)) return {"problem.slot_missing"};
  if (clean != clean_name(backup)) {
    if (Problem problem = save(backup)) return problem;
  }
  return copy_whole(source, game_ / kFile);
}

Problem SlotStore::remove(std::string_view name) const {
  const std::string clean = clean_name(name);
  if (clean.empty()) return {"problem.slot_name"};
  const fs::path folder = store_ / from_utf8(clean);
  std::error_code error;
  // Only what the hub made itself is deleted: the file and the empty folder.
  fs::remove(folder / kFile, error);
  if (!error) fs::remove(folder, error);
  if (error) return {"problem.slot_delete", code_of(error)};
  return {};
}

}  // namespace pukey::saves
