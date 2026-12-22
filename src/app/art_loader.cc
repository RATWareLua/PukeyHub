#include "app/art_loader.hh"

#include <algorithm>
#include <format>
#include <iterator>
#include <utility>

#include "engine/asset.hh"
#include "engine/texture.hh"
#include "platform/log.hh"

namespace pukey::app {
namespace {

constexpr auto kStepBudget = std::chrono::milliseconds(6);  // the game stands still meanwhile
constexpr auto kSlow = std::chrono::milliseconds(200);
constexpr auto kEnough = std::chrono::seconds(3);  // then whatever quality is there will do
constexpr auto kGiveUp = std::chrono::seconds(8);
constexpr auto kMissing = std::chrono::seconds(1);  // no such asset: the menu must not wait for one picture

engine::Address load(const std::string& asset) {
  return asset.ends_with(".png") ? engine::load_picture_file(asset) : engine::load_asset(asset);
}

}  // namespace

ArtLoader::Progress ArtLoader::advance(Item& item, Clock::time_point now) {
  if (item.started == Clock::time_point{}) item.started = now;
  if (!engine::is_alive(item.texture)) {
    const engine::Address texture = load(item.asset);
    if (texture == 0 || !engine::is_a(texture, "Texture2D")) {
      return now - item.started < kMissing ? Progress::kWaiting : Progress::kFailed;
    }
    item.texture = engine::handle_of(texture);
    engine::keep_resident(texture);
  }
  const auto waited = now - item.started;
  const engine::TextureResource resource = engine::resource_of(item.texture.object);
  for (const engine::Address candidate : resource.candidates) {
    auto native = platform::NativeTexture::retain(candidate);
    if (!native || (native.width() < resource.width && waited < kEnough)) continue;
    item.ready = {item.asset, std::move(native)};
    return Progress::kReady;
  }
  return waited < kGiveUp ? Progress::kWaiting : Progress::kFailed;
}

void ArtLoader::step(const Deliver& deliver) {
  const auto start = Clock::now();
  std::vector<Item> again;
  std::size_t done = 0;
  for (auto now = start; done < waiting_.size() && now - start < kStepBudget; ++done) {
    Item& item = waiting_[done];
    const Progress progress = item.ready.texture ? Progress::kReady : advance(item, now);
    const auto finished = Clock::now();
    if (const auto spent = finished - std::exchange(now, finished); spent > kSlow) {
      platform::log(std::format("a picture held up the game for {} ms: {}",
                                std::chrono::duration_cast<std::chrono::milliseconds>(spent).count(), item.asset));
    }
    if (progress == Progress::kFailed) item.ready = {item.asset, {}};
    if (progress != Progress::kWaiting && deliver(item.ready)) {
      if (progress == Progress::kFailed) platform::log(std::format("a picture did not load: {}", item.asset));
      continue;
    }
    again.push_back(std::move(item));
  }
  waiting_.erase(waiting_.begin(), waiting_.begin() + static_cast<std::ptrdiff_t>(done));
  std::ranges::move(again, std::back_inserter(waiting_));
}

}  // namespace pukey::app
