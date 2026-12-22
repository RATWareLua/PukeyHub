#include "engine/texture.hh"

#include "engine/call.hh"
#include "engine/layout.hh"
#include "platform/process_memory.hh"

namespace pukey::engine {

using platform::read_or;

void keep_resident(Address texture) {
  constexpr float kSeconds = 30;
  Call(texture, "SetForceMipLevelsToBeResident").with("Seconds", kSeconds).run();
}

TextureResource resource_of(Address texture) {
  TextureResource result;
  Call width(texture, "Blueprint_GetSizeX");
  if (width.run()) result.width = width.result<int>();
  const Address resource = read_or<Address>(texture + layout::kTextureResource, 0);
  const Address rhi = read_or<Address>(resource + layout::kResourceRhi, 0);
  if (resource == 0 || rhi == 0) return result;
  result.candidates[0] = read_or<Address>(rhi + layout::kRhiNative, 0);
  result.candidates[1] = read_or<Address>(rhi + layout::kRhiNativeSecond, 0);
  return result;
}

}  // namespace pukey::engine
