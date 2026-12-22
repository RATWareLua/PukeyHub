#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "check.hh"
#include "saves/slots.hh"

namespace fs = std::filesystem;
using pukey::saves::clean_name;
using pukey::saves::SlotStore;

namespace {

void write(const fs::path& file, const std::string& text) { std::ofstream(file, std::ios::binary) << text; }
std::string read(const fs::path& file) {
  std::ifstream in(file, std::ios::binary);
  return {std::istreambuf_iterator<char>(in), {}};
}

}  // namespace

void test_slots() {
  std::error_code error;
  const fs::path root = fs::temp_directory_path(error) / "pukeyhub_slots_test";
  fs::remove_all(root, error);
  fs::create_directories(root / "game", error);
  const fs::path game_file = root / "game" / "GameData.sav";
  const SlotStore store(root / "game", root / "slots");

  constexpr std::string_view kBackup = "перед відкатом";  // a name outside of ASCII has to survive the disk
  CHECK(store.list().empty());
  CHECK(store.save("empty").text == pukey::i18n::Text("problem.copy_save"));  // there is no save yet
  write(game_file, "first");
  CHECK(!store.save("before the fork"));
  write(game_file, "second");

  CHECK(store.restore("no such slot", kBackup).text == pukey::i18n::Text("problem.slot_missing"));
  CHECK(read(game_file) == "second");
  CHECK(!store.restore("before the fork", kBackup));
  CHECK(read(game_file) == "first");
  CHECK(!store.restore(kBackup, kBackup));  // the rollback is undone
  CHECK(read(game_file) == "second");
  CHECK(store.list().size() == 2);

  CHECK(!store.remove("before the fork"));
  CHECK(store.list().size() == 1);
  CHECK(store.list().front().name == kBackup);
  CHECK(store.remove("..").text == pukey::i18n::Text("problem.slot_name"));
  CHECK(fs::exists(game_file, error));

  CHECK(!store.save_numbered("before travel"));
  CHECK(!store.save_numbered("before travel"));
  CHECK(store.list().size() == 3);  // the second copy has not overwritten the first one

  CHECK(clean_name("a/b\\c:*") == "abc");
  CHECK(clean_name("  слот. ") == "слот");
  CHECK(clean_name("../..").find('/') == std::string::npos);
  fs::remove_all(root, error);
}
