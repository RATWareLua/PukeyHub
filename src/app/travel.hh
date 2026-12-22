#pragma once
#include <chrono>
#include <optional>

#include "game/commander.hh"
#include "game/state.hh"
#include "game/world_moment.hh"
#include "story/graph.hh"

namespace pukey::app {

// Moves the game to a node of the graph. Takes many ticks: a level does not open at once.
class Travel {
 public:
  using Clock = std::chrono::steady_clock;
  struct Outcome {
    const story::Node* node = nullptr;
    i18n::Problem problem;  // empty: the game is there
  };

  explicit Travel(game::Commander& commander) : commander_(commander) {}

  [[nodiscard]] bool active() const noexcept { return target_ != nullptr; }
  [[nodiscard]] i18n::Problem start(const story::Node& target, game::WorldMoment moment);
  // Call every tick while active(). A value means that the travel is over.
  [[nodiscard]] std::optional<Outcome> step(const game::State& state, game::WorldMoment moment);

 private:
  [[nodiscard]] Outcome arrive();

  game::Commander& commander_;
  const story::Node* target_ = nullptr;
  game::WorldMoment last_;
  bool left_ = false;  // the world the trip started in is gone
  Clock::time_point deadline_;
  std::optional<Clock::time_point> settled_since_;
};

// The game is in the right place and no scene is playing.
[[nodiscard]] bool has_arrived(const game::Checkpoint& checkpoint, const game::State& state);

}  // namespace pukey::app
