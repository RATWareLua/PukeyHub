#pragma once
#include <map>
#include <string>
#include <vector>

#include "i18n/translator.hh"
#include "ui/skin.hh"
#include "ui/view.hh"

namespace pukey::ui {

// Takes every picture from the game before the menu shows up, so that it does not assemble in plain sight.
class Loading {
 public:
  void step(Graphics& graphics, const View& view, float seconds);
  [[nodiscard]] bool done() const noexcept { return done_; }
  void draw(const Skin& skin, const i18n::Translator& tr) const;

 private:
  std::vector<std::string> wanted_;
  std::map<int, int> ranks_;  // the trick ranks the list was made for
  float share_ = 0;           // the share of the pictures that have arrived
  float poured_ = 0;          // the same, but growing smoothly
  float age_ = 0;
  bool done_ = false;
};

}  // namespace pukey::ui
