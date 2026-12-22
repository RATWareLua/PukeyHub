#include "game/cheats_engine.hh"

#include <algorithm>
#include <format>

#include "engine/call.hh"
#include "engine/record.hh"
#include "platform/log.hh"

namespace pukey::game {
namespace {

using engine::Address;
using engine::Call;
using engine::Record;
using i18n::Problem;

constexpr int kFullPurse = 999;
constexpr int kOverkillMargin = 10;
constexpr int kBottomless = 999;  // a limit no single glass can reach
constexpr std::string_view kWonStep = "GA_MainGameState_BustBartender_C";
constexpr std::string_view kLostStep = "GA_MainGameState_BustPlayer_C";
// In these states the battle waits for the player, and a switch does not cut anything short.
constexpr std::string_view kWaitingSteps[] = {"GA_MainGameState_SelectTrickCard_C", "GA_MainGameState_SelectGlassPlayer_C"};

void set_alcohol(Address status, int value) {
  Call(status, "SetCurrentAlcohol").with("Value", value).with("bShowChange", false).run();
}

}  // namespace

Address CheatsEngine::drinker(const char* who) {
  const Record main = Record::of(reader_.subsystem("BCS_MainGameSubsystem"));
  return Record::of(main.object(who)).object("DrinkerStatus");
}

std::vector<Address> CheatsEngine::glasses() {
  const Record main = Record::of(reader_.subsystem("BCS_MainGameSubsystem"));
  auto found = Record::of(main.object("GlassPlacementHandler")).objects("GlassesOnBoard");
  std::erase(found, Address{0});
  return found;
}

// The game plays the end of the round itself: the scene, the coins, the wins and the way to the bar or the restroom.
Problem CheatsEngine::finish_round(std::string_view next_step) {
  const Address step = reader_.active_battle_step();
  const Address next = engine::find_class(next_step);
  if (step == 0 || next == 0) return {"problem.no_battle"};
  if (!contains(kWaitingSteps, engine::class_name(step))) return {"problem.not_your_turn"};
  if (!Record::of(step).set_class("NextStateAbilityClass", next)) return {"problem.battle_changed"};
  if (!Call(step, "TransitionToNextState").run()) return {"problem.battle_changed"};
  return {};
}

Problem CheatsEngine::act(CheatAction action, const State& state) {
  const Address progress = reader_.subsystem("BCS_PlayerProgressSubsystem");
  if (!state.loaded || progress == 0) return {"problem.not_started"};
  switch (action) {
    case CheatAction::kAddCoins:
      if (!Call(progress, "AddCoin").with("DeltaCoin", 100).run()) return {"problem.coins"};
      return {};
    case CheatAction::kRefillLives:
      if (!Call(progress, "ResetLP").run()) return {"problem.lives"};
      return {};
    case CheatAction::kLoseRound: return finish_round(kLostStep);
    case CheatAction::kWinRound: return finish_round(kWonStep);
    case CheatAction::kWinOverkill: {
      const Address fam = drinker("Bartender");
      const int before = state.battle.fam.alcohol;
      if (fam != 0) set_alcohol(fam, state.battle.fam.alcohol_max + kOverkillMargin);
      Problem problem = finish_round(kWonStep);
      if (problem && fam != 0) set_alcohol(fam, before);
      return problem;
    }
  }
  return {};
}

// The game decides a loss at the very moment of a gulp, so setting zero is not enough: the limit is raised for the
// battle too. It belongs to the battle and never gets into the save.
void CheatsEngine::keep_sober(const State& state) {
  const Address player = drinker("Player");
  if (player == 0) return;
  if (state.battle.player.alcohol > 0) set_alcohol(player, 0);
  const int limit = state.battle.player.alcohol_max;
  const bool raised = sobered_.object == player && engine::is_alive(sobered_) && limit > raised_limit_;
  if (raised || limit >= kBottomless) return;
  sobered_ = engine::handle_of(player);
  raised_limit_ = kBottomless - limit;
  Call(player, "SetAlcoholMax").with("Value", kBottomless).run();
}

// The game may have changed the limit during the battle, so the difference is taken back, not the old number.
void CheatsEngine::restore_limit() {
  if (raised_limit_ > 0 && engine::is_alive(sobered_)) {
    const int limit = Record::of(sobered_.object).integer("AlcoholMax") - raised_limit_;
    if (limit > 0) Call(sobered_.object, "SetAlcoholMax").with("Value", limit).run();
  }
  sobered_ = {};
  raised_limit_ = 0;
}

// One spare life above the maximum: a loss takes it instead of the last one.
void CheatsEngine::keep_lives(const State& state) {
  if (state.lives > state.max_lives) return;
  (void)Record::of(reader_.subsystem("BCS_PlayerProgressSubsystem")).set_integer("CurrentLP", state.max_lives + 1);
}

void CheatsEngine::keep_search(const State& state) {
  if (state.place != Place::kSearchAfterWin && state.place != Place::kSearchAfterLoss) return;
  const Address search = reader_.subsystem("BCS_SearchModeSubsystem");
  Call skipping(search, "IsSkippingNextSearchCostReduction");
  if (skipping.run() && !skipping.result<bool>()) Call(search, "SkipNextSearchCostReduction").run();
}

void CheatsEngine::keep_speed(float speed) {
  Call current = Call::on_library("GameplayStatics", "GetGlobalTimeDilation");
  if (!current.with("WorldContextObject", reader_.world()).run() || current.result<float>() == speed) return;
  Call::on_library("GameplayStatics", "SetGlobalTimeDilation")
      .with("WorldContextObject", reader_.world())
      .with("TimeDilation", speed)
      .run();
}

void CheatsEngine::keep_winning(const State& state) {
  if (!state.battle.active) round_won_ = false;
  if (!state.battle.active || round_won_) return;
  round_won_ = !finish_round(kWonStep);
}

void CheatsEngine::keep_tricks_open() {
  const Address main = reader_.subsystem("BCS_MainGameSubsystem");
  Call(main, "ClearAllSkillItemSeals").run();
  Call(main, "ClearAllSkillItemFaceDown").run();
}

void CheatsEngine::step(const State& state) {
  const CheatSettings now = state.loaded ? wanted_ : CheatSettings{};
  const bool speed_changed = active_.speed != now.speed;
  if (active_.open_glasses && !now.open_glasses) glass_patch_.undo(glasses());
  if (active_.sober && !now.sober) restore_limit();
  if (active_.endless_lives && !now.endless_lives) {
    Call(reader_.subsystem("BCS_PlayerProgressSubsystem"), "SetLP").with("NewLP", std::min(state.lives, state.max_lives)).run();
  }
  active_ = now;
  if (now.speed != 1 || speed_changed) keep_speed(now.speed);
  if (!state.loaded) return;
  if (now.endless_coins && state.coins < kFullPurse) {
    Call(reader_.subsystem("BCS_PlayerProgressSubsystem"), "SetCoin").with("NewCoin", kFullPurse).run();
  }
  if (now.endless_lives) keep_lives(state);
  if (now.endless_searches) keep_search(state);
  if (!state.battle.active) {
    round_won_ = false;
    return;
  }
  if (now.sober) keep_sober(state);
  if (now.open_glasses) glass_patch_.keep(glasses());
  if (now.calm_fam && state.battle.fam_rule_gauge > 0) Call(reader_.subsystem("BCS_MainGameSubsystem"), "ResetFamRuleGauge").run();
  if (now.no_seals) keep_tricks_open();
  if (now.auto_win) keep_winning(state);
}

void CheatsEngine::undo() {
  wanted_ = {};
  step(reader_.read());
}

}  // namespace pukey::game
