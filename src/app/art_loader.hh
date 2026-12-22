#pragma once
#include <chrono>
#include <functional>
#include <string>
#include <vector>

#include "engine/object.hh"
#include "platform/native_texture.hh"

namespace pukey::app {

struct LoadedArt {
  std::string asset;
  platform::NativeTexture texture;  // empty: the game will not give this picture
};

// Takes the pictures of the menu from the running game. Game thread only.
class ArtLoader {
 public:
  // false: the receiver is not ready, the picture has to be offered again later.
  using Deliver = std::function<bool(LoadedArt art)>;

  void request(std::string asset) { waiting_.push_back({.asset = std::move(asset)}); }
  [[nodiscard]] bool idle() const noexcept { return waiting_.empty(); }
  // Moves the loading on bit by bit, so that the game does not stutter.
  void step(const Deliver& deliver);

 private:
  using Clock = std::chrono::steady_clock;
  struct Item {
    std::string asset;
    engine::Handle texture;     // the loaded asset, while the GPU receives all of it
    Clock::time_point started;  // when it was begun; zero: not yet
    LoadedArt ready;            // ready, but the receiver was busy
  };
  enum class Progress { kReady, kWaiting, kFailed };
  [[nodiscard]] static Progress advance(Item& item, Clock::time_point now);

  std::vector<Item> waiting_;
};

}  // namespace pukey::app
