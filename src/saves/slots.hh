#pragma once
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "i18n/problem.hh"

// Copies of GameData.sav. Only restore() changes the file of the game, and it makes a copy first.
namespace pukey::saves {

struct Slot {
  std::string name;  // the name of the folder is the caption too
  std::string saved_at;
};

class SlotStore {
 public:
  SlotStore(std::filesystem::path game_directory, std::filesystem::path store_directory);

  [[nodiscard]] std::vector<Slot> list() const;
  [[nodiscard]] i18n::Problem save(std::string_view name) const;
  // Saves to a new slot "<title> 1", "<title> 2" and so on, leaves the earlier ones alone.
  [[nodiscard]] i18n::Problem save_numbered(std::string_view title) const;
  // The current save goes to the slot named backup first, so a rollback can be undone.
  [[nodiscard]] i18n::Problem restore(std::string_view name, std::string_view backup) const;
  [[nodiscard]] i18n::Problem remove(std::string_view name) const;

 private:
  std::filesystem::path game_;
  std::filesystem::path store_;
};

// A name fit for a folder: no separators or reserved characters, 60 characters at most.
[[nodiscard]] std::string clean_name(std::string_view text);

}  // namespace pukey::saves
