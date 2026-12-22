#include "app/travel.hh"

#include <format>
#include <utility>

#include "platform/log.hh"

namespace pukey::app {
namespace {

using Kind = game::Checkpoint::Kind;

constexpr auto kTimeout = std::chrono::seconds(40);
constexpr auto kSettleTime = std::chrono::milliseconds(1500);  // the fade and the banner of the level after loading

}  // namespace

bool has_arrived(const game::Checkpoint& checkpoint, const game::State& state) {
  if (!state.loaded) return false;
  switch (checkpoint.kind) {
    case Kind::kNone: return false;
    case Kind::kBattle: return state.place == game::Place::kBattle;
    case Kind::kSearchAfterWin: return state.place == game::Place::kSearchAfterWin && state.running_scripts.empty();
    case Kind::kSearchAfterLoss: return state.place == game::Place::kSearchAfterLoss && state.running_scripts.empty();
  }
  return false;
}

i18n::Problem Travel::start(const story::Node& target, game::WorldMoment moment) {
  if (target.checkpoint.kind == Kind::kNone) return {"problem.travel_unsupported"};
  if (i18n::Problem problem = commander_.open(target.checkpoint)) return problem;
  target_ = &target;
  last_ = moment;
  left_ = false;
  deadline_ = Clock::now() + kTimeout;
  settled_since_.reset();
  return {};
}

std::optional<Travel::Outcome> Travel::step(const game::State& state, game::WorldMoment moment) {
  const auto now = Clock::now();
  left_ = left_ || game::is_another_world(last_, moment);
  if (moment.world != 0) last_ = moment;
  if (!left_ || !has_arrived(target_->checkpoint, state)) {
    settled_since_.reset();
    if (now < deadline_) return std::nullopt;
    platform::log(std::format("the trip to {} has not ended: new world {}, place {}, level {}, scene {}", target_->id, left_,
                              static_cast<int>(state.place), state.level,
                              state.running_scripts.empty() ? "none" : state.running_scripts.front()));
    return Outcome{std::exchange(target_, nullptr), {"problem.travel_timeout"}};
  }
  if (!settled_since_) settled_since_ = now;
  if (now - *settled_since_ < kSettleTime) return std::nullopt;
  return arrive();
}

Travel::Outcome Travel::arrive() {
  const story::Node& node = *target_;
  const game::Checkpoint& checkpoint = node.checkpoint;
  target_ = nullptr;
  if (!checkpoint.script.empty()) return {&node, commander_.run_script(checkpoint.script)};
  return {&node, {}};
}

}  // namespace pukey::app
