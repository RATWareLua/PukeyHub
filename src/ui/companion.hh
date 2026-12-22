#pragma once
#include <imgui.h>

#include "i18n/translator.hh"
#include "story/stage.hh"
#include "ui/scenes.hh"
#include "ui/skin.hh"
#include "ui/view.hh"

namespace pukey::ui {

// The thing in the corner of the menu, its own for every place. Hops at the events of the game and sometimes says
// something.
class Companion {
 public:
  void step(const Scene& scene, const View& view, bool talks, float seconds);
  // A click brings the next line. room is the free space above the corner; with too little of it nothing is drawn.
  void draw(const Skin& skin, const i18n::Translator& tr, ImVec2 bottom_left, float room);

  // Answers a coin toss.
  void answer(i18n::Text line) {
    hop(2.2F);
    say(line);
  }

 private:
  void react(const story::Event& event);
  void hop(float strength) { speed_ -= strength; }
  void say(i18n::Text line);
  void say_next();
  void draw_typed(const Skin& skin, std::string_view line, ImVec2 at, float size, float room) const;
  void draw_bubble(const Skin& skin, std::string_view line, ImVec2 bottom_left) const;

  const Scene* scene_ = nullptr;  // the scene whose lines are in use
  bool in_battle_ = false;
  Crossfade<std::string> shown_item_;
  Mascot mascot_;
  story::EventReader reader_;
  i18n::Text line_;
  float line_age_ = 1000;
  float silence_ = 0;  // seconds since the last line
  int next_line_ = 0;
  float height_ = 0;   // the hop: a spring, in heights of the thing
  float speed_ = 0;
  bool talks_ = true;
};

}  // namespace pukey::ui
