#pragma once
#include "ui/context.hh"

namespace pukey::ui {

class CollectionTab {
 public:
  void draw(const Context& ui);

 private:
  enum class Page { kEndings, kFinds, kTricks, kSouls };
  Page page_ = Page::kEndings;
};

}  // namespace pukey::ui
