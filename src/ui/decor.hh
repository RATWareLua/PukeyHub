#pragma once
#include <imgui.h>

#include <array>
#include <vector>

#include "story/stage.hh"
#include "ui/scenes.hh"
#include "ui/shy.hh"
#include "ui/skin.hh"
#include "ui/view.hh"

namespace pukey::ui {

// Live little things around the menu. They answer the game: candles on the logo are lives, wet rings are drunk glasses.
class Decor {
 public:
  void step(const Scene& scene, const View& view, const Skin& skin, float seconds);

  // Between the background and the panel: particles, souls, eyes, ice.
  void behind(ImDrawList& draw, const Skin& skin, ImVec2 screen) const;
  // On the panel itself, under the page: rings of glasses and cracks.
  void on_panel(ImDrawList& draw, const Skin& skin, ImVec2 from, ImVec2 to) const;
  void candles(ImDrawList& draw, const Skin& skin, ImVec2 logo, ImVec2 logo_size) const;

 private:
  static constexpr int kCandles = 3;
  struct Candle {
    float strength = 1;
    float smoke = 0;  // seconds of smoke after it went out
  };
  struct Stain {
    int seed = 0;
    float shown = 0;
    bool drying = false;
  };

  void step_candles(const game::State& state, float seconds);
  void step_stains(const View& view, float seconds);
  void step_cursor(const Skin& skin, float seconds);

  Crossfade<const Scene*> scene_;
  std::array<Candle, kCandles> candles_;
  std::vector<Stain> stains_;
  std::array<Shy, kSouls> souls_;
  ImVec2 gaze_{0, 0};  // where the eyes look: catches up with the cursor
  story::EventReader reader_;
  story::Stage stage_ = story::Stage::kTitle;
  float triumph_ = 0;  // the candles flare up after a win, 1 to 0
};

}  // namespace pukey::ui
