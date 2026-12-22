// Checks the built DLL: even a simple manual mapper has to be able to load it.
#include <windows.h>  // ix-lint: allow osapi — only descriptions of PE structures, no system calls

#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>
#include <vector>

#include "check.hh"

namespace {

class Image {
 public:
  explicit Image(const char* path) {
    std::ifstream file(std::filesystem::path(path), std::ios::binary);
    bytes_.assign(std::istreambuf_iterator<char>(file), {});
  }

  [[nodiscard]] bool parse() {
    const auto dos = read<IMAGE_DOS_HEADER>(0);
    if (dos.e_magic != IMAGE_DOS_SIGNATURE) return false;
    const auto offset = static_cast<std::size_t>(dos.e_lfanew);
    headers_ = read<IMAGE_NT_HEADERS64>(offset);
    sections_ = offset + sizeof(IMAGE_NT_HEADERS64);
    return headers_.Signature == IMAGE_NT_SIGNATURE;
  }

  [[nodiscard]] IMAGE_DATA_DIRECTORY directory(std::size_t index) const {
    return headers_.OptionalHeader.DataDirectory[index];
  }

  template <typename T>
  [[nodiscard]] T read(std::size_t offset) const {
    T value{};
    if (offset <= bytes_.size() && bytes_.size() - offset >= sizeof(T)) {
      std::memcpy(&value, bytes_.data() + offset, sizeof(T));
    }
    return value;
  }

  [[nodiscard]] std::string_view text(std::size_t offset) const {
    if (offset >= bytes_.size()) return {};
    const std::string_view rest(bytes_.data() + offset, bytes_.size() - offset);
    return rest.substr(0, rest.find('\0'));
  }

  [[nodiscard]] bool contains(std::string_view part) const {
    return std::string_view(bytes_.data(), bytes_.size()).find(part) != std::string_view::npos;
  }

  [[nodiscard]] std::size_t offset_of(DWORD address) const {
    for (std::size_t i = 0; i < headers_.FileHeader.NumberOfSections; ++i) {
      const auto section = read<IMAGE_SECTION_HEADER>(sections_ + i * sizeof(IMAGE_SECTION_HEADER));
      if (address >= section.VirtualAddress && address - section.VirtualAddress < section.SizeOfRawData) {
        return section.PointerToRawData + (address - section.VirtualAddress);
      }
    }
    return bytes_.size();
  }

 private:
  std::vector<char> bytes_;
  IMAGE_NT_HEADERS64 headers_{};
  std::size_t sections_ = 0;
};

// These two libraries are already loaded in any process with a window.
bool is_always_loaded(std::string_view library) { return library == "KERNEL32.dll" || library == "USER32.dll"; }

void check_imports(const Image& image) {
  constexpr std::size_t kMaxLibraries = 64;
  const std::size_t table = image.offset_of(image.directory(IMAGE_DIRECTORY_ENTRY_IMPORT).VirtualAddress);
  std::size_t count = 0;
  for (; count < kMaxLibraries; ++count) {
    const auto entry = image.read<IMAGE_IMPORT_DESCRIPTOR>(table + count * sizeof(IMAGE_IMPORT_DESCRIPTOR));
    if (entry.Name == 0) break;
    const std::string_view library = image.text(image.offset_of(entry.Name));
    if (!is_always_loaded(library)) std::printf("extra import: %s\n", library.data());
    CHECK(is_always_loaded(library));
  }
  CHECK(count > 0 && count < kMaxLibraries);
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) return 2;
  Image image(argv[1]);
  CHECK(image.parse());
  CHECK(image.directory(IMAGE_DIRECTORY_ENTRY_TLS).Size == 0);
  CHECK(image.directory(IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT).Size == 0);
  CHECK(image.directory(IMAGE_DIRECTORY_ENTRY_BASERELOC).Size != 0);
  check_imports(image);
  CHECK(!image.contains("\\Users\\"));  // the DLL is published: no paths of the computer that built it
  std::printf(g_failures == 0 ? "image ok\n" : "failures: %d\n", g_failures);
  return g_failures == 0 ? 0 : 1;
}
