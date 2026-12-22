#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "engine/object.hh"

namespace pukey::engine {

struct Field {
  std::string path;   // "Commands[3].ThenCommands[0].EndingID"
  std::string value;
};

// Loads an asset synchronously. The path looks like "/Game/Dir/Asset.Asset". 0 if there is no such asset.
[[nodiscard]] Address load_asset(std::string_view path);

// A picture from a file in the Content folder of the game: "Slate/Cursors/MouseCursor_Arrow.png". It may sit in a pak too.
[[nodiscard]] Address load_picture_file(std::string_view path);

// Turns an object into a flat list of fields. Nested objects of the same asset are opened,
// references to other assets are given by name.
[[nodiscard]] std::vector<Field> flatten(Address object);

}  // namespace pukey::engine
