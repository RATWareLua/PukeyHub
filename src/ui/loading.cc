#include "ui/loading.hh"

#include <algorithm>
#include <cmath>

#include "ui/art.hh"
#include "ui/widgets.hh"

namespace pukey::ui {

void Loading::step(Graphics& graphics, const View& view, float seconds) {
  constexpr float kLongest = 20;  // the game does not answer: the menu matters more than the pictures
  constexpr float kPourSpeed = 5;
  if (wanted_.empty() || ranks_ != view.state.skill_ranks) {
    ranks_ = view.state.skill_ranks;
    wanted_ = art::needed(ranks_);
    for (const std::string& asset : wanted_) (void)graphics.picture(asset);  // the first call is the request itself
  }
  if (done_) return;
  age_ += seconds;
  const auto left = std::ranges::count_if(wanted_, [&](const std::string& asset) { return graphics.is_waiting(asset); });
  share_ = 1 - static_cast<float>(left) / static_cast<float>(wanted_.size());
  poured_ += (share_ - poured_) * (1 - std::exp(-seconds * kPourSpeed));
  done_ = (left == 0 && poured_ > 0.97F) || age_ > kLongest;
}

void Loading::draw(const Skin& skin, const i18n::Translator& tr) const {
  constexpr float kGlassHeight = 170;
  constexpr float kAspect = 0.713F;
  const ImVec2 screen = ImGui::GetIO().DisplaySize;
  ImDrawList& draw = *ImGui::GetForegroundDrawList();
  draw.AddRectFilled({0, 0}, screen, IM_COL32(8, 4, 8, 150));
  const float height = skin.px(kGlassHeight);
  const ImVec2 center{screen.x / 2, screen.y / 2 - skin.px(20)};
  skin.glass(draw, {center.x - height * kAspect / 2, center.y - height / 2}, height, poured_, poured_ < 0.95F ? 1.0F : 0.0F);
  const std::string line = tr("menu.loading", poured_ * 100);
  const ImVec2 box = skin.measure(Face::kHeading, skin.px(26), line);
  skin.label(draw, Face::kHeading, skin.px(26), {center.x - box.x / 2, center.y + height / 2 + skin.px(24)}, color::kText, line);
}

}  // namespace pukey::ui
