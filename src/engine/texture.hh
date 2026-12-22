#pragma once
#include "engine/object.hh"

namespace pukey::engine {

// GPU resources of a loaded texture. The engine does not tell which of the two addresses is the texture
// and which is its view: the platform layer finds out.
struct TextureResource {
  Address candidates[2] = {};
  int width = 0;       // the width the artist intended
};

// Asks to keep the whole texture in memory: the engine streams it in parts, the small levels first.
void keep_resident(Address texture);
[[nodiscard]] TextureResource resource_of(Address texture);

}  // namespace pukey::engine
