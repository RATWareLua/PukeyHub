#pragma once
#include <imgui.h>

#include <array>

#include "story/stage.hh"
#include "ui/coin.hh"
#include "ui/context.hh"

namespace pukey::ui {

// The header of the menu: where the player is, the numbers of the run and what the battle is up to.
class Header {
 public:
  void step(const View& view, float seconds);
  void draw(const Context& ui, ImVec2 from);
  // What to say about the side the coin has shown; empty: nobody tossed it.
  [[nodiscard]] i18n::Text take_saying(const View& view);

 private:
  // The number rolls to its new value instead of jumping.
  struct Counter {
    float shown = 0;
    float glow = 0;  // highlight after a change, from 1 to 0
    int value = 0;
    void step(int now, bool known, float seconds);
  };
  void draw_stats(const Context& ui, ImVec2 at);
  void draw_coin(const Context& ui, ImVec2 at);
  void draw_stage(const Skin& skin, const View& view, ImVec2 center) const;

  Counter level_, wins_, lives_, limit_, coins_;
  bool known_ = false;       // the numbers have been shown: before that there is nothing to roll from
  Coin coin_;                // the skull is your turn, Femme is hers; a click tosses it
  int gain_ = 0;             // "+8" next to the coin
  float gain_age_ = 1000;
  story::EventReader reader_;
  Crossfade<story::Stage> stage_;
};

}  // namespace pukey::ui
