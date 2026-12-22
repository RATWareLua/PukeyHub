// Turns locales/*.txt into C++ tables at build time and stops the build if a translation is broken.
// make_locales <keys.hh> <tables.cc> <reference.txt> [other.txt ...]
// The order of the files is the order of pukey::i18n::Language.
#include <cstdio>
#include <format>
#include <fstream>
#include <iterator>
#include <span>
#include <string>

#include "locale_table.hh"

namespace {

using pukey::locales::Entry;
using pukey::locales::Table;

std::string read(const std::string& file) {
  std::ifstream input(file, std::ios::binary);
  return {std::istreambuf_iterator<char>(input), {}};
}

// An untouched file keeps its time, and nothing that depends on it is rebuilt.
bool write_if_changed(const std::string& file, const std::string& content) {
  if (read(file) == content) return true;
  std::ofstream output(file, std::ios::binary | std::ios::trunc);
  output << content;
  return output.good();
}

std::string literal(std::string_view text) {
  std::string result = "\"";
  for (const char c : text) {
    if (c == '\n') {
      result += "\\n";
    } else {
      if (c == '"' || c == '\\') result += '\\';
      result += c;
    }
  }
  return result + '"';
}

constexpr std::string_view kNotice = "// Made by tools/make_locales.cc from locales/*.txt. Do not edit.\n";

// The first entry is empty: it is the text of a default Text.
std::string keys_header(const Table& reference) {
  std::string out = std::format(
      "{}#pragma once\n#include <string_view>\n\nnamespace pukey::i18n {{\n\nstruct Key {{\n  std::string_view name;\n"
      "  std::string_view values;\n}};\n\ninline constexpr Key kKeys[] = {{\n    {{\"\", \"\"}},\n",
      kNotice);
  for (const Entry& entry : reference.entries) {
    out += std::format("    {{{}, {}}},\n", literal(entry.key), literal(entry.values));
  }
  return out + "};\n\n}  // namespace pukey::i18n\n";
}

std::string tables_source(std::span<const Table> tables) {
  std::string out = std::format("{}#include \"i18n/tables.hh\"\n\nnamespace pukey::i18n {{\n\n"
                                "const std::string_view kTexts[kLanguages][kTextCount] = {{\n",
                                kNotice);
  for (const Table& table : tables) {
    out += "    {\n        \"\",\n";
    for (const Entry& entry : table.entries) out += std::format("        {},\n", literal(entry.text));
    out += "    },\n";
  }
  return out + "};\n\n}  // namespace pukey::i18n\n";
}

}  // namespace

int main(int count, char** values) {
  const std::span<char*> arguments(values, static_cast<std::size_t>(count));
  if (arguments.size() < 4) {
    std::fputs("make_locales <keys.hh> <tables.cc> <reference.txt> [other.txt ...]\n", stderr);
    return 2;
  }
  std::vector<Table> tables;
  pukey::locales::Problems problems;
  for (const std::string file : arguments.subspan(3)) tables.push_back(pukey::locales::parse(file, read(file), problems));
  if (tables.front().entries.empty()) problems.push_back(std::format("{}:1: error: no texts", tables.front().file));
  for (const Table& table : std::span(tables).subspan(1)) compare(tables.front(), table, problems);
  for (const std::string& problem : problems) std::fprintf(stderr, "%s\n", problem.c_str());
  if (!problems.empty()) return 1;
  const bool written = write_if_changed(arguments[1], keys_header(tables.front())) &&
                       write_if_changed(arguments[2], tables_source(tables));
  if (!written) std::fputs("make_locales: cannot write the tables\n", stderr);
  return written ? 0 : 1;
}
